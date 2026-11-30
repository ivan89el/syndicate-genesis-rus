/* Mission object drawing (sound.s DrawObjects, util.s draw_*), the sound request helpers (sound.s) and
   util.s helpers (isqrt, Angle, MemClear/MemCopy, tile unpacking).

   The draw routines pass their state the way the original does, in registers: X/Y (d0/d1, screen then
   VDP coordinates), ATTR (d2, tile attribute; each queued piece adds its own tile word), PIECE (a0, the
   sprite piece being read). The queue helpers change them exactly as queue_sprite_* do. */
#include <string.h>
#include "render.h"
#include "draw.h"

extern short grid[];
extern char objects[];
extern short free_effects;
extern unsigned char game_frame;
extern uint8_t onscreen_mask;
extern int16_t onscreen_room;
extern uint16_t onscreen_list[];
extern uint8_t item_sprite_count;
extern uint16_t mission_tiles[4];
extern uint16_t mission_tile_attr;
extern uint8_t marker_on, pad2_marker_on;
extern uint16_t marker_target, pad2_marker_target;
extern uint16_t marker_range, pad2_marker_range;
extern struct obj *focus_obj, *focus_obj2;
extern int8_t sound_req, sound_req_prio;
extern uint16_t saved_track;
extern short cur_track;
extern struct obj *LineOfSight(struct obj *from, struct obj *to, unsigned short range);

static int16_t X, Y, ATTR, H;   /* d0, d1, d2, d3 (piece height) */
static uint32_t PIECE;          /* a0 */
static uint32_t SHAPE;          /* a5: shape byte of the tile being drawn (ROM address) */
static uint16_t *LIST;          /* a4: next _onscreen_list entry */
static uint16_t ID;             /* d6: object being drawn */
static int32_t FLICKER;         /* d7 high bits: effect flicker */
static uint16_t *SLOTS;         /* a2 in draw_agent: the agent record's sprite list */
static uint16_t inside[4];      /* port: the blocks of the agents drawn on interior floor (gfx_agents_inside) */
static int inside_n;

/* A piece list ends with a dx that sets bit 15 of X, which the original tests as X going negative (its X
   is a VDP coordinate, never negative). The larger view has objects up to 0x1000 pixels left of it. */
#define ENDED(x) ((int16_t)((x) + 0x1000) < 0)

static int16_t rd(void)
{
    int16_t v = (int16_t)bus_read16(PIECE);
    PIECE += 2;
    return v;
}

/* Port: the sprite sheets of the mission objects, at the tiles SetupMissionScreen loads them to: the people
   (also effects, items, doors, markers), the mission variant's vehicles and statics (the people's own at
   variant 0), the 4 sets of agent heads. */
static void from_people(void)
{
    sprite_source(host_sheet(0x2BC22), 0x428);
}

static void from_vehicles(void)
{
    uint16_t idx = (uint16_t)cur_mission & 3;
    sprite_source(host_sheet(0x2E086 + (int16_t)ROM16(0x2E086 + idx * 2)), 0x78A);
}

static void from_statics(void)
{
    uint16_t idx = (uint16_t)cur_mission & 3;
    if (idx)
        sprite_source(host_sheet(0x2DC38 + (int16_t)ROM16(0x2DC38 + idx * 2)), 0x531);
    else
        from_people();
}

/* A head: an agent head set's, or a civilian's from the people. */
static void from_heads(uint16_t tile)
{
    int i = 3;
    if ((tile & 0x7FF) < 0x5E1) {
        from_people();
        return;
    }
    while (i && (uint16_t)((tile & 0x7FF) - 0x5E1) < mission_tiles[i])
        i--;
    sprite_source(host_sheet(0x2F9EC + (int16_t)ROM16(0x2F9EC + i * 2)), (uint16_t)(0x5E1 + mission_tiles[i]));
}

/* queue_sprite_hw_lim */
static void q_hw(void)
{
    struct hw_sprite *s;
    if (sprite_len >= (GFX_SPRITES - SPRITE_ROOM) * 8) {
        PIECE += 4;
        return;
    }
    sprite_len += 8;
    s = (struct hw_sprite *)((uint8_t *)sprite_list + sprite_len);
    s->y = Y;
    s->size_link = (uint16_t)rd();
    ATTR += rd();
    s->attr = ATTR;
    s->x = X;
    sprite_src_set(ATTR);
}

/* queue_sprite_lim */
static void q_lim(void)
{
    X += 0x80;
    Y += 0x80;
    q_hw();
}

/* queue_sprite_bottom_lim */
static void q_bottom(void)
{
    H = (int16_t)(((bus_read16(PIECE) >> 8) & 3) << 3);
    Y -= H;
    X += 0x80;
    Y += 0x78;
    q_hw();
}

static int shape(void)
{
    return ROM8(SHAPE);
}

/* plane_cell_at and the n - 1 cells after it: the priority of the cells under a sprite. */
static int16_t cells_priority(short x, short y, int n)
{
    return (int16_t)((uint16_t)~plane_cells_at(x, y, n) & 0x8000);
}

static struct obj *obj_at(uint16_t id)
{
    return (struct obj *)(objects + id);
}

static int screen_x(int16_t x)
{
    return (x >> 4) - view_org_x;
}

static int screen_y(int16_t y)
{
    return (y >> 5) - view_org_y;
}

/* Sprite pieces of a frame: dx, then (dy, piece) pairs each followed by the next dx, ending when x goes
   negative. */
static void frame_pieces(void)
{
    X += rd();
    do {
        Y += rd();
        q_hw();
        X += rd();
    } while (!ENDED(X));
}

static void record(void)
{
    if (SLOTS)
        *SLOTS++ = sprite_len;
}

/* Carried items / extra frame (frame set 0x2B0C8) of a person, drawn at the saved position. */
static void carried_pieces(struct obj *p, int16_t kind, int16_t x, int16_t y, int agent_flash, int enemy)
{
    from_people();
    PIECE = 0x2B0C8 + (int16_t)ROM16(0x2B0C8 + kind);
    X = x + rd();
    Y = y + rd();
    ATTR &= (int16_t)0x8000;
    if (enemy && PIECE < 0x2B466)
        ATTR += 0x2000;
    record();
    q_hw();
    X += rd();
    if (ENDED(X))
        return;
    for (;;) {
        Y += rd();
        ATTR &= (int16_t)0x8000;
        if (agent_flash && bus_read16(PIECE + 2) == 0x259F && !(((uint8_t)(p->x >> 8) + game_frame) & 1))
            return;
        record();
        q_hw();
        X += rd();
        if (ENDED(X))
            return;
    }
}

static const uint16_t agent_draw_recs[4] = {0xCDD6, 0xCDF2, 0xCE0E, 0xCE2A};

static struct agent_draw_rec *agent_rec(int slot)
{
    return (struct agent_draw_rec *)(ram + (uint16_t)(agent_draw_recs[slot] + draw_buf_ofs));
}

/* draw_agent (006098): player agent: its record takes the screen position; in a vehicle (if alive) only
   a position marker; else the body pieces of its anim (frame set 0x2AC1C) and the carried item pieces
   (0x2B0C8). Each sprite's list offset is kept in the record. Port: under a roof or with the head covered
   the original drew a marker instead of the body (or above it); the body sprite gets GFX_INSIDE or GFX_XRAY
   instead, and on interior floor its block goes to gfx_agents_inside. */
static void draw_agent(struct obj *p)
{
    static const uint8_t slot_of[4] = {0, 3, 2, 1};
    static const signed char low_shapes[11] = {0, 1, -1, 1, -1, -1, 1, -1, 1, -1, -1};
    int slot = slot_of[(((char *)p - (char *)agents) >> 3) & 3];
    struct agent_draw_rec *r = agent_rec(slot);
    int16_t ox = X, oy = Y, kind, x0, y0, d4;
    const uint8_t *a;
    uint8_t s = (uint8_t)shape();
    struct hw_sprite *body;

    X = (int16_t)screen_x(r->x);
    Y = (int16_t)screen_y(r->y);
    r->rest_x = r->step_x = ox - X;
    r->rest_y = r->step_y = oy - Y;
    X -= 8;
    Y += 2;
    if (s < 11 && low_shapes[s]) {
        if (low_shapes[s] < 0)
            ATTR = 0;
        else
            ATTR = (int16_t)((uint16_t)~plane_cell_at(X + 8, Y) & 0x8000);
    } else {
        int16_t cx = X;
        if (scroll_step[0] < 0)
            cx += scroll_step[0];
        ATTR = cells_priority(cx, Y + 2, scroll_step[0] ? 4 : 3);
    }
    if (p->flags & 0x80) {
        if (s < 0x1D && p->hp < 0)
            return;
        X += 0x84;
        Y += 0x60;
        ATTR = (int16_t)(0xC488 + slot);
        PIECE = 0x69C;
        r->flag |= 0xFF00;
        *(uint16_t *)(ram + r->list_end) = sprite_len;
        r->list_end += 2;
        q_hw();
        return;
    }
    if ((uint16_t)(p->anim - 1) == 0 || p->anim == 0)
        return;
    SLOTS = (uint16_t *)(ram + r->list_end);
    a = rom + 0x30B32 + (uint16_t)(p->anim << 3);
    kind = a[0];
    x0 = X;
    y0 = Y;
    ATTR += (int16_t)be16(a + 2);
    PIECE = 0x2AC1C + (int16_t)ROM16(0x2AC1C + a[1]);
    record();
    d4 = rd();
    Y += d4;
    q_bottom();
    body = (struct hw_sprite *)((uint8_t *)sprite_list + sprite_len);
    if (s >= 0x1D) {
        body->size_link |= GFX_INSIDE;
        if (inside_n < 4)
            inside[inside_n++] = (uint16_t)((((uint16_t)p->y & 0x7F00) >> 8) * 96 + ((uint16_t)p->x >> 8));
    }
    X += rd();
    if (ENDED(X)) {
        Y += rd();
        ATTR &= 0x6000;
        q_hw();
        if (kind)
            carried_pieces(p, kind, x0, y0, 1, 0);
        else {
            SLOTS = 0;
            return;
        }
    } else {
        Y += rd();
        ATTR = (int16_t)((ATTR & 0x8000) + rd());
        ATTR += (int16_t)mission_tiles[slot];
        PIECE = 0x69C;
        record();
        from_heads((uint16_t)ATTR);
        q_hw();
        if (kind)
            y0 += d4;
        if (ATTR >= 0) {
            int16_t cy;
            Y -= d4;
            cy = Y - 124;
            if (cy > 0 && (int16_t)plane_cell_at(X - 124, cy) < 0)
                body->size_link |= GFX_XRAY;
        }
        if (kind)
            carried_pieces(p, kind, x0, y0, 1, 0);
    }
    r = agent_rec(slot);
    r->flag |= 0xFF00;
    r->list_end = (uint16_t)((uint8_t *)SLOTS - ram);
    SLOTS = 0;
}

/* Body pieces of anim p (frame set `set`), then its carried items (0x2B0C8). */
static void draw_body(struct obj *p, uint32_t set)
{
    const uint8_t *a;
    int16_t kind, x0, y0, d4;

    if ((uint16_t)(p->anim - 1) == 0 || p->anim == 0)
        return;
    a = rom + 0x30B32 + (uint16_t)(p->anim << 3);
    kind = a[0];
    x0 = X;
    y0 = Y;
    ATTR += (int16_t)be16(a + 2);
    PIECE = set + (int16_t)ROM16(set + a[1]);
    d4 = rd();
    Y += d4;
    q_bottom();
    X += rd();
    if (ENDED(X)) {
        Y += rd();
        ATTR &= 0x6000;
        q_hw();
    } else {
        Y += rd();
        ATTR = (int16_t)((ATTR & 0x8000) + rd());
        if (p->stats & 1)
            ATTR += 6;
        PIECE = 0x69C;
        from_heads((uint16_t)ATTR);
        q_hw();
    }
    if (kind)
        carried_pieces(p, kind, x0, y0 + d4, 0, p->faction == 4);
}

/* draw_enforcer (005FD2) / draw_guard (005FE4): legs (piece 0x6AC), body (0x6B4) bobbing while standing,
   and the muzzle flash (0x6B0) cycling 4 frames when shown_frame is 0xEC. */
static void draw_trooper(struct obj *p, uint16_t tile)
{
    static const uint16_t flash[4] = {0x0581, 0x0585, 0x0589, 0x0585};
    int16_t saved;

    ATTR |= tile;
    if (p->flags & 0x80)
        return;
    if (p->flags & 0x10)
        return;
    saved = ATTR;
    ATTR = (int16_t)((ATTR & 0x8000) | 0x48C);
    PIECE = 0x6AC;
    Y -= 8;
    q_lim();
    ATTR = saved;
    if (!p->speed) {
        int16_t b = (int16_t)((clock_ticks & 0x70) >> 4);
        if (b & 4)
            b = -(b & 3);
        Y += b;
    }
    Y -= 0x10;
    PIECE = 0x6B4;
    q_hw();
    if (p->shown_frame == 0xEC) {
        ATTR = (int16_t)((ATTR & 0x8000) + flash[game_frame & 3]);
        PIECE = 0x6B0;
        q_hw();
    }
}

/* draw_person (005F22): player agents go to draw_agent; others get the sprite priority of the plane cells
   under the feet, join _onscreen_list (alive, on foot or in a car that is not a train, not a player
   squad's follower, x on screen) and are drawn by faction / 4. Port: also on building floor tiles (shape
   >= 0x1D), which the original skips, at low priority; draw_one marks them GFX_HIDDEN: shown only where the
   building is cut away. */
static void draw_person(struct obj *p)
{
    int16_t f, bit;

    if (p->faction == 8) {
        draw_agent(p);
        return;
    }
    X -= 8;
    Y += 2;
    ATTR = cells_priority(X + 4, Y, 2);
    if (shape() >= 0x1D)
        ATTR = 0;
    f = (int16_t)(int8_t)(p->faction & 0xFC);
    if ((uint16_t)f >= 0x24)
        return;
    bit = f == 0 ? 0x7CF8 : f == 8 ? 0 : 2;
    if (bit && p->hp >= 0) {
        int listed = 1;
        if (p->vehicle) {
            uint16_t v = p->vehicle;
            while (obj_at(v)->kind != 2)
                v = obj_at(v)->vehicle;
            if (((struct vehicle *)obj_at(v))->pad[0] || ((struct vehicle *)obj_at(v))->pad[1])
                listed = 0;
        }
        if (listed && p->leader && p->leader < 0x162)
            listed = 0;
        if (listed && (uint16_t)(X + view_ex) <= 0x130 + 2 * view_ex) {
            onscreen_room += 4;
            if (onscreen_room <= 0 && (uint8_t *)LIST < ram + 0xF6FE) {
                onscreen_mask |= (uint8_t)bit;
                *LIST++ = (uint16_t)bit;
                *LIST++ = ID;
            }
        }
    }
    switch (f) {
    case 4:
        ATTR += 0x2000;
        if (!(p->flags & 0x80))
            draw_body(p, 0x2AC1C);
        break;
    case 0xC:
    case 0x10:
        draw_trooper(p, 0x48E);
        break;
    case 0x14:
    case 0x18:
        draw_trooper(p, 0x4494);
        break;
    case 0x1C:
        ATTR += 0x2000;
        /* fall through */
    case 0x20:
        if (!(p->flags & 0x80))
            draw_body(p, 0x2AE6C);
        break;
    }
}

/* draw_vehicle (006338): not trains (route set); a player agent driving it has its record take the
   vehicle's position; one sprite (piece 0x6D8, frames by dir from ROM 0x2B54C) or the wreck (0x6D0). */
static void draw_vehicle(struct obj *p)
{
    static const uint16_t links[4] = {0xCDE4, 0xCE38, 0xCE1C, 0xCE00};
    struct vehicle *v = (struct vehicle *)p;
    uint16_t r = v->first_rider;

    if (v->pad[0] || v->pad[1])
        return;
    if (r && obj_at(r)->flags < 0) {
        uint16_t *end = (uint16_t *)(ram + (uint16_t)(links[(((r - 2) >> 2) & 6) >> 1] + draw_buf_ofs));
        struct agent_draw_rec *rec = (struct agent_draw_rec *)((uint8_t *)end - 0xE);
        *(uint16_t *)(ram + *end) = sprite_len;
        *end += 2;
        X = (int16_t)screen_x(rec->x);
        Y = (int16_t)screen_y(rec->y);
    }
    from_vehicles();
    ATTR = cells_priority(X - 16, Y, 4);
    ATTR += (int16_t)ROM16(0x2B54C + 6 + ((uint8_t)v->b19 >> 1));
    if (!(p->flags & 0x10)) {
        ATTR += (int16_t)ROM16(0x2B54C + (v->dir >> 6) * 2);
        PIECE = 0x6D8;
        X += 0x70;
        Y += 0x65;
        q_hw();
        return;
    }
    ATTR &= 0x6000;
    if (v->dir & 0x80)
        ATTR ^= 0x800;
    ATTR += 0x78A;
    PIECE = 0x6D0;
    X += 0x70;
    Y += 0x7C;
    q_hw();
}

static void effect_pieces(struct obj *p, int one)
{
    uint32_t a;
    int16_t set;
    if ((uint16_t)(p->anim - 1) == 0 || p->anim == 0)
        return;
    a = 0x30B32 + (uint16_t)(p->anim << 3);
    set = (int16_t)ROM16(a);
    ATTR += (int16_t)ROM16(a + 2);
    PIECE = 0x2B560 + (int16_t)ROM16(0x2B560 + set);
    if (one) {
        X += rd();
        Y += rd();
        q_hw();
    } else
        frame_pieces();
}

/* draw_effect (0063F6): request its pending sound once, then draw it by type: draw_effect_sprite (frame set
   0x2B560) or draw_effect_flicker (one piece, on alternate frames when many effects are active). Port: also
   on building floor tiles, at low priority (see draw_person). */
static void draw_effect(struct obj *p)
{
    static const uint8_t kinds[53] = {
        0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
        0, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 0, 0, 0,
    };
    struct effect *e = (struct effect *)p;
    int k;

    if (e->sound >= 0) {
        int16_t n = e->sound;
        e->sound = -1;
        queue_sound_prio(n);
    }
    if ((p->flags & 0x80) || p->type >= 53)
        return;
    k = kinds[p->type];
    if (k == 1) {
        ATTR = shape() >= 0x1D ? 0 : cells_priority(X - 8, Y + 4, 2);
        effect_pieces(p, 0);
    } else if (k == 2) {
        unsigned bit5 = (unsigned)((uint8_t *)p - ram) & 0x20;
        uint16_t c;
        if (FLICKER < 0 && ((FLICKER & 0x40000000) ? !bit5 : bit5))
            return;
        c = (uint16_t)~plane_cell_at(X - 4, Y + 4);
        if (!(c & 0x8000) && shape() < 0x1D)
            return;
        ATTR = (int16_t)(c & 0x8000);
        effect_pieces(p, 1);
    }
}

/* item_sprite_kind (006584), indexed by type (entry 0 is the last byte of draw_item's rts). */
const uint8_t item_sprite_kind[57] = {
    0x75, 0x00, 0x01, 0x02, 0x02, 0x01, 0x02, 0x01, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* draw_item (006538): an item on the ground: at most 2 per tile; one cell (piece 0x69C, tile 0x6506 +
   item_sprite_kind, low priority), flipped by the item's flip bits. Port: also on building floor tiles (see
   draw_person). */
static void draw_item(struct obj *o)
{
    struct item *it = (struct item *)o;
    if ((o->flags & 0x80) || item_sprite_count >= 2)
        return;
    item_sprite_count++;
    X -= 4;
    Y -= 4;
    ATTR = it->type < sizeof item_sprite_kind ? item_sprite_kind[it->type] : 0;
    if (ATTR && (it->flip & 1))
        ATTR ^= 0x1000;
    if (it->flip < 0)
        ATTR ^= 0x800;
    ATTR += 0x6506;
    PIECE = 0x69C;
    q_lim();
}

/* draw_door (0065F6): two pieces (0x6B0, the second mirrored), frame shown_frame - frame_base; requests
   sample 1 on frame 2. */
static void draw_door(struct obj *p, uint16_t tile)
{
    static const uint16_t door_frames[4] = {0x0000, 0x0004, 0xFFFF, 0x0004};
    uint16_t f = (uint16_t)((p->shown_frame - p->frame_base) & 0xFFFE);
    uint32_t sum = (uint32_t)tile + door_frames[(f >> 1) & 3];
    if (sum > 0xFFFF)
        return;
    ATTR = (int16_t)sum;
    X += 0x78;
    Y += 0x73;
    PIECE = 0x6B0;
    q_hw();
    PIECE -= 4;
    ATTR ^= 0x1800;
    Y -= 0x10;
    q_hw();
    if (f == 2)
        queue_sound_prio(1);
}

/* draw_bobbing (00664C): piece 0x6AC (tile 0xA52F) moving up and down with the clock. */
static void draw_bobbing(void)
{
    int16_t b = (int16_t)((clock_ticks & 0x30) >> 4);
    if (clock_ticks & 0x40)
        b = 4 - b;
    Y -= b;
    ATTR = (int16_t)0xA52F;
    X -= 8;
    Y -= 8;
    PIECE = 0x6AC;
    q_bottom();
}

/* draw_static_anim (006672): pieces of the object's anim (frame sets 0x2B624 and 0x2B63C). */
static void draw_static_anim(struct obj *p)
{
    const uint8_t *a = rom + 0x30B32 + (uint16_t)(p->anim << 3);
    int16_t kind = a[0], x0 = X, y0 = Y;
    ATTR = (int16_t)(mission_tile_attr | 0x8000);
    ATTR += (int16_t)be16(a + 2);
    PIECE = 0x2B624 + (int16_t)ROM16(0x2B624 + a[1]);
    from_statics();
    frame_pieces();
    if (!kind)
        return;
    from_people();
    PIECE = 0x2B63C + (int16_t)ROM16(0x2B63C + kind);
    X = x0 + rd();
    Y = y0 + rd();
    ATTR &= (int16_t)0x8000;
    q_hw();
}

/* draw_blinking (006678): piece 0x6B0 on even frames, priority by the plane cells; not for type 0x28. */
static void draw_blinking(struct obj *p, uint16_t tile)
{
    if (p->type == 0x28)
        return;
    ATTR = (int16_t)(cells_priority(X - 8, Y, 2) | tile);
    X += 0x78;
    Y += 0x70;
    PIECE = 0x6B0;
    if (!(game_frame & 1))
        q_hw();
}

/* draw_static (0065BC): by the draw routine number (faction field / 4). */
static void draw_static(struct obj *p)
{
    int16_t f = (int16_t)(int8_t)(p->faction & 0xFC);
    if ((uint16_t)f >= 0x28)
        return;
    switch (f) {
    case 4:
    case 8:
        draw_door(p, 0xA527);
        break;
    case 0xC:
        draw_door(p, 0xAD27);
        break;
    case 0x10:
        draw_bobbing();
        break;
    case 0x14:
    case 0x18:
    case 0x1C:
        draw_static_anim(p);
        break;
    case 0x20:
        draw_blinking(p, 0x2D41);
        break;
    case 0x24:
        draw_blinking(p, 0x2541);
        break;
    }
}

static void draw_kind(struct obj *p)
{
    switch (p->kind) {
    case 1:
        draw_person(p);
        break;
    case 2:
        draw_vehicle(p);
        break;
    case 3:
        draw_effect(p);
        break;
    case 4:
        draw_item(p);
        break;
    case 5:
        draw_static(p);
        break;
    }
}

static void draw_one(uint16_t id)
{
    struct obj *p = obj_at(id);
    uint16_t first = sprite_len;
    ID = id;
    X = (int16_t)screen_x(p->x);
    Y = (int16_t)screen_y(p->y);
    from_people();
    draw_kind(p);
    sprite_source(-1, 0);
    if (shape() >= 0x1D && ((p->kind == 1 && p->faction != 8) || p->kind == 3 || p->kind == 4))
        while (first < sprite_len) {
            first += 8;
            ((struct hw_sprite *)((uint8_t *)sprite_list + first))->size_link |= GFX_HIDDEN;
        }
    else if (shape() >= 0x1D && p->kind != 1)
        while (first < sprite_len) {
            first += 8;
            ((struct hw_sprite *)((uint8_t *)sprite_list + first))->size_link |= GFX_INTERIOR;
        }
    else if (shape() < 0x1D && !(p->kind == 1 && p->faction == 8))
        while (first < sprite_len) {
            first += 8;
            ((struct hw_sprite *)((uint8_t *)sprite_list + first))->size_link |= GFX_SURFACE;
        }
}

/* DrawObjects (005CF6): draw the objects on the visible tiles. Resets the 4 agent draw records, then walks
   the _grid rows under the view; each tile's list is drawn from its last object back, first those in the
   upper half of the tile (y low byte < 0x80), then the lower half, for depth order. The VDP work runs
   after the first 15 rows. Visible people go into _onscreen_list. The original's tiles (from the view's
   top row, 26 rows of 22-23 tiles) are widened by the larger view (view_ex, view_above, view_below). */
void DrawObjects(void)
{
    int16_t vx = view_cell_x, vy = view_cell_y;
    int c0, c1, r, r0, r1, first, c;
    int i;

    if (!scroll_on)
        for (i = 0; i < 4; i++) {
            struct agent_draw_rec *rec = agent_rec(i);
            rec->x = agents[i].x;
            rec->y = agents[i].y;
        }
    for (i = 0; i < 4; i++) {
        struct agent_draw_rec *rec = agent_rec(i);
        rec->flag = 0;
        rec->list_end = (uint16_t)((uint8_t *)rec->list - ram);
    }
    FLICKER = (int32_t)(int16_t)(16 - free_effects);
    if (game_frame & 1)
        FLICKER &= ~0x40000000;
    inside_n = 0;
    onscreen_mask = 0;
    onscreen_room = (int16_t)0xFF88;
    LIST = onscreen_list;
    /* the original's columns: from one left of the view's (none at the left edge) up to 23, fewer at the
       right edge; rows: 15 (fewer near the bottom), then 11 */
    c0 = vx ? (vx >> 1) - 1 : 0;
    c1 = c0 + (vx ? 23 : 22) - ((uint16_t)vx >= 0x94 ? (vx != 0x94 ? 2 : 1) : 0);
    r0 = vy >> 1;
    first = 15 + (vy > 0x8C ? -((vy - 0x8C) >> 1) : 0);
    r1 = r0 + first + 11;
    c0 -= (view_ex + 15) / 16;
    c1 += (view_ex + 15) / 16;
    r0 -= (view_above + 7) / 8;
    r1 += view_below > 48 ? (view_below - 32 + 7) / 8 : 0;
    first += (view_above + 7) / 8;
    if (c0 < 0)
        c0 = 0;
    if (c1 > 96)
        c1 = 96;
    if (r0 < 0) {
        first += r0;
        r0 = 0;
    }
    if (r1 > 96)
        r1 = 96;
    vbl_refresh |= 0x80;
    for (r = r0; r < r1; r++) {
        uint32_t sh = tile_map + (int16_t)ROM16(tile_map + r * 2) + c0;
        for (c = c0; c < c1; c++, sh++) {
            uint16_t id = ((uint16_t *)grid)[r * 96 + c], last, o;
            if (!id)
                continue;
            SHAPE = sh;
            for (last = id; obj_at(last)->next; last = obj_at(last)->next)
                ;
            item_sprite_count = 0;
            for (o = last; o; o = obj_at(o)->prev)
                if (!(obj_at(o)->y & 0x80))
                    draw_one(o);
            for (o = last; o; o = obj_at(o)->prev)
                if (obj_at(o)->y & 0x80)
                    draw_one(o);
        }
        if (r - r0 + 1 == first) {
            vblank_tail(1);
            vbl_refresh |= 0x80;
        }
    }
    vblank_tail(1);
    gfx_agents_inside(inside, inside_n);
    *LIST = 0;
    onscreen_room = (int16_t)((uint8_t *)LIST - (uint8_t *)onscreen_list);
    for (i = 0; i < 4; i++) {
        struct agent_draw_rec *rec = agent_rec(i);
        *(uint16_t *)(ram + rec->list_end) |= 0xFF00;
    }
}

/* DrawTargetMarkers (006712): for each pad with a marker on, piece 0x6B0 on its target (tile + 4 when
   LineOfSight within the weapon range fails); targets off the view are skipped. */
static void draw_target_marker(uint16_t target, uint16_t range, struct obj *from, uint16_t tile)
{
    struct obj *t = obj_at(target);
    int16_t x, y;
    if (!LineOfSight(from, t, range))
        tile += 4;
    x = (int16_t)screen_x(t->x);
    if ((uint16_t)(x + view_ex) >= 0x140 + 2 * view_ex)
        return;
    y = (int16_t)screen_y(t->y);
    if ((uint16_t)(y + view_above) >= 0xC8 + view_above + view_below - 48)
        return;
    X = x + 0x78;
    Y = y + 0x68;
    ATTR = (int16_t)tile;
    PIECE = 0x6B0;
    from_people();
    q_hw();
    sprite_source(-1, 0);
}

void DrawTargetMarkers(void)
{
    if (marker_on && marker_target)
        draw_target_marker(marker_target, marker_range, focus_obj, 0x85AC);
    if (pad2_marker_on && pad2_marker_target)
        draw_target_marker(pad2_marker_target, pad2_marker_range, focus_obj2, 0x85B4);
}

/* Sound requests (sound.s). */

/* sound_prios (005BF4): priority of each of the 10 samples; samples 10 and 11 read the next 2 bytes
   (the btst d3,d6 that starts PlaySample). */
static const int8_t sound_prios[12] = {1, 0, 0x0B, 4, 8, 5, 9, 3, 2, 0x0A, 0x07, 0x06};

/* ClearSoundRequests (005B7C): no sample requested this frame. */
void ClearSoundRequests(void)
{
    sound_req = -1;
    sound_req_prio = -1;
}

/* PlayQueuedSound (005B86): play the sample chosen this frame (sample table ROM 0x1EF934). */
void PlayQueuedSound(void)
{
    if (sound_req < 0)
        return;
    snd_busy = 0xFF;
    snd_sample_play(0x1EF934, sound_req, 0);
    snd_busy = 0;
}

/* queue_sound_prio (005BE0): request sample n if it outranks this frame's request. */
void queue_sound_prio(short n)
{
    int8_t p = sound_prios[n];
    if (p <= sound_req_prio)
        return;
    sound_req = (int8_t)n;
    sound_req_prio = p;
}

/* QueueSound (005BB0): request sample n if obj is near the view (in half tiles; the larger view adds
   as many as DrawObjects walks). */
void QueueSound(void *obj, short n)
{
    struct obj *o = obj;
    int16_t ex = (view_ex + 15) / 16 * 2, up = (view_above + 7) / 8 * 2;
    int16_t down = view_below > 48 ? (view_below - 32 + 7) / 8 * 2 : 0;
    uint16_t d;
    d = (uint16_t)((uint8_t)(1 + (uint8_t)(o->x >> 8)) * 2 - view_cell_x + ex);
    if (d > 0x2C + 2 * ex)
        return;
    d = (uint16_t)((uint8_t)(2 + (uint8_t)(o->y >> 8)) * 2 - view_cell_y + up);
    if (d > 0x34 + up + down)
        return;
    queue_sound_prio(n);
}

/* PlaySample (005BFE): play sample n now (unused). */
void PlaySample(short n)
{
    snd_busy = 0xFF;
    snd_sample_play(0x1EF934, n, 0);
    snd_busy = 0;
}

static void start_track(uint16_t n)
{
    uint32_t track = ROM32(0x1E3B16 + n * 4);
    cur_track = (short)n;
    snd_busy = 0xFF;
    snd_music_start(track);
    snd_busy = 0;
}

static void stop_music(void)
{
    snd_busy = 0xFF;
    snd_music_stop();
    snd_stream_stop();
    snd_busy = 0;
    cur_track |= (short)0xFF00;  /* st.b on its high byte */
}

/* PlayMusic (005C24): stop the music and play track n (track table ROM 0x1E3B16); remembered in saved_track. */
void PlayMusic(short n)
{
    stop_music();
    start_track((uint16_t)n);
    saved_track = (uint16_t)n;
}

/* StopMusic (005C74) */
void StopMusic(void)
{
    stop_music();
}

/* ResumeSound (005C96): play saved_track again. */
void ResumeSound(void)
{
    start_track(saved_track);
    cur_track = (short)saved_track;
}

/* PauseSound (005CD0): stop the music (keeps saved_track). */
void PauseSound(void)
{
    stop_music();
}

/* util.s */

/* Square (00679C) */
int32_t Square(short n)
{
    return (int32_t)n * n;
}

/* isqrt (0067CA): integer square root (Newton; table below 17, 0x7D00 above 0x3A980000). */
uint16_t isqrt(int32_t n)
{
    static const uint16_t small[17] = {0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4};
    if (n <= 0x7D00) {
        uint16_t v = (uint16_t)n, prev2 = 0xFFFF, prev, g = 0x7F, q;
        if ((int16_t)v < 0)
            v = (uint16_t)-v;
        if ((int16_t)v <= 16)
            return small[v];
        prev = v;
        for (;;) {
            q = (uint16_t)((uint32_t)(int32_t)(int16_t)v / g);
            if (q == prev)
                return prev;
            if (q == prev2)
                return q;
            prev2 = prev;
            prev = q;
            g = (uint16_t)((int16_t)(q + g) >> 1);
        }
    }
    if (n > 0x3A980000)
        return 0x7D00;
    {
        uint32_t u = (uint32_t)n;
        int32_t g = 30000, q;
        uint16_t prev, prev2;
        q = (int16_t)(u / 30000);
        g = (q + g) >> 1;
        prev2 = (uint16_t)q;
        q = (int16_t)(u / (uint16_t)g);
        g = (q + g) >> 1;
        prev = (uint16_t)q;
        for (;;) {
            q = (int16_t)(u / (uint16_t)g);
            if ((uint16_t)q == prev)
                return prev;
            if ((uint16_t)q == prev2)
                return (uint16_t)q;
            prev2 = prev;
            prev = (uint16_t)q;
            g = (q + g) >> 1;
        }
    }
}

/* Sqrt (0067C6) */
short Sqrt(int32_t n)
{
    return (short)isqrt(n);
}

/* MemClear (006882) */
void MemClear(void *p, int32_t n)
{
    if (n > 0)
        memset(p, 0, (size_t)n);
}

/* MemCopy (0068C8): forward copy. */
char *MemCopy(void *src, void *dst, int32_t n)
{
    const uint8_t *s = src;
    uint8_t *d = dst;
    for (; n > 0; n--)
        *d++ = *s++;
    return dst;
}

/* atan_table (0069E4): atan(n / 256) for n = 0-256, in 1/256 turns. */
static const uint8_t atan_table[257] = {
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
    3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7,
    7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 11,
    11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 13, 13, 14, 14, 14, 14,
    14, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 17,
    17, 17, 18, 18, 18, 18, 18, 18, 18, 19, 19, 19, 19, 19, 19, 19, 19, 20, 20, 20, 20, 20, 20, 20,
    20, 20, 21, 21, 21, 21, 21, 21, 21, 21, 22, 22, 22, 22, 22, 22, 22, 22, 22, 23, 23, 23, 23, 23,
    23, 23, 23, 23, 24, 24, 24, 24, 24, 24, 24, 24, 24, 25, 25, 25, 25, 25, 25, 25, 25, 25, 26, 26,
    26, 26, 26, 26, 26, 26, 26, 26, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 28, 28, 28, 28, 28,
    28, 28, 28, 28, 28, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 30, 30, 30, 30, 30, 30, 30,
    30, 30, 30, 30, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 32,
};

static uint16_t atan_q(uint16_t num, uint16_t den)
{
    uint32_t q = ((uint32_t)num << 8) / den;
    return atan_table[q > 256 ? 256 : q];
}

/* Angle (006910): direction 0-255 of (dx, dy) (0 = +y, 64 = +x). */
short Angle(short dx, short dy)
{
    short ny;
    if (!dx && !dy)
        return 0;
    ny = (short)-dy;
    if (dx >= 0) {
        if (ny >= 0)
            return dx >= ny ? (short)(atan_q((uint16_t)ny, (uint16_t)dx) + 0x40)
                            : (short)(0x80 - atan_q((uint16_t)dx, (uint16_t)ny));
        ny = (short)-ny;
        return dx >= ny ? (short)(0x40 - atan_q((uint16_t)ny, (uint16_t)dx)) : (short)atan_q((uint16_t)dx, (uint16_t)ny);
    }
    dx = (short)-dx;
    if (ny >= 0)
        return dx >= ny ? (short)(0xC0 - atan_q((uint16_t)ny, (uint16_t)dx))
                        : (short)(atan_q((uint16_t)dx, (uint16_t)ny) + 0x80);
    ny = (short)-ny;
    return dx >= ny ? (short)(atan_q((uint16_t)ny, (uint16_t)dx) + 0xC0)
                    : (short)((0x100 - atan_q((uint16_t)dx, (uint16_t)ny)) & 0xFF);
}

/* unpack_tiles_at (006C3A): unpack the packed tiles at src (word length first) to VRAM tile `tile`;
   returns the tiles written. */
uint16_t unpack_tiles_at(uint32_t src, uint16_t tile)
{
    uint16_t n = unpack_to_vram(P68(src + 2), bus_read16(src), (uint16_t)(tile << 5));
    return (uint16_t)((n + 0x1F) >> 5);
}

/* unpack_tiles (006C52): unpack to the next free VRAM tiles; returns the first. */
uint16_t unpack_tiles(uint32_t src)
{
    uint16_t n = unpack_to_vram(P68(src + 2), bus_read16(src), (uint16_t)(vram_next << 5));
    return vram_alloc((uint16_t)((n + 0x1F) >> 5));
}

/* unpack_tiles_map (006C70): unpack tiles to free VRAM and the packed map into dst (cells made native),
   adding the first tile to its cells. Returns the first tile; *cells = the map cells. */
uint16_t unpack_tiles_map(uint32_t tiles, uint32_t map, uint16_t *dst, uint16_t *cells)
{
    uint16_t first = unpack_tiles(tiles), n, i;
    uint8_t *end = unpack(P68(map + 2), bus_read16(map), (uint8_t *)dst);
    n = (uint16_t)((end - (uint8_t *)dst) >> 1);
    for (i = 0; i < n; i++)
        dst[i] = be16(dst + i);
    plane_add_from_tile_at(dst, (short)(n - 1), 0, first);
    if (cells)
        *cells = n;
    return first;
}

/* unpack_tiles_map_rel (006C6C): the map at src + (src) (unused). */
uint16_t unpack_tiles_map_rel(uint32_t src, uint16_t *dst, uint16_t *cells)
{
    return unpack_tiles_map(src, src + (int16_t)bus_read16(src), dst, cells);
}

/* add_to_cells (006C9E): copy 1000 cells adding add to each (unused). */
void add_to_cells(uint16_t *dst, const uint16_t *src, uint16_t add)
{
    int i;
    for (i = 0; i < 1000; i++)
        dst[i] = src[i] + add;
}
