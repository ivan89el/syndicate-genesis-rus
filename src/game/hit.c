/* Hit and search helpers over the map's tile lists, from hit.s. A box test `near(o, x, y, r)` is the
   original's unsigned compares: o.x - r <= x <= o.x + r, the same for y. */
#include "render.h"
#include "draw.h"
#include "maths.h"

extern char objects[];
extern short grid[];
extern short cursor_x, cursor_y;
extern short RandomStep(void);
extern short MoveCursorFast(short speed, short dir);

static struct obj *at(uint16_t id)
{
    return (struct obj *)(objects + id);
}

static int near(const struct obj *o, uint16_t x, uint16_t y, uint16_t r)
{
    return (uint16_t)(o->x - r) <= x && (uint16_t)(o->y - r) <= y && (uint16_t)(o->x + r) >= x &&
           (uint16_t)(o->y + r) >= y;
}

static int is_train(const struct obj *o)
{
    const struct vehicle *v = (const struct vehicle *)o;
    return v->pad[0] || v->pad[1];
}

/* Holding a working type 0x11 item (shield). */
static int shielded(const struct obj *o)
{
    return o->held && at(o->held)->type == 0x11 && at(o->held)->hp >= 0;
}

/* The player's side (faction 8) does not hit its own agents or their followers. */
static int same_side(const struct obj *by, const struct obj *o)
{
    return by->faction == 8 && (o->faction == 8 || (o->leader && o->leader < 0x162));
}

/* First tile of an area: the high byte of a coordinate, one tile back when its low byte is < 0x80; 0
   when outside 0-0x5E. */
static int area_start(short v, unsigned *t)
{
    unsigned n = (uint8_t)((uint16_t)v >> 8);
    if (!((uint16_t)v & 0x80))
        n = (uint8_t)(n - 1);
    *t = n;
    return n <= 0x5E;
}

struct hit_area {
    struct obj *src;
    uint16_t x, y, r, events;
    int hit;
};

static void hit_area_list(struct hit_area *h, uint16_t id)
{
    for (; id; id = at(id)->next) {
        struct obj *o = at(id);
        struct obj *s = h->src;
        if (o->flags & 0x10)
            continue;
        switch (o->kind) {
        case 1: {
            uint16_t owner;
            if (o->flags & 0x90 || !near(o, h->x, h->y, (uint16_t)(0x40 + h->r)) || shielded(o))
                continue;
            if (s->kind == 3) {
                owner = s->role;
                if (owner == id)
                    continue;
                if (!(h->events & 0x80)) {
                    struct obj *ow = at(owner);
                    if (same_side(ow, o))
                        continue;
                    if (ow->leader && (id < 0x162 || o->leader < 0x162))
                        continue;
                }
                o->attacker = owner;
            }
            o->events |= h->events;
            h->hit = 1;
            if (s->kind == 2) {
                o->hit_dir = s->dir;
                o->attacker = s->role;
            } else
                o->hit_dir = (char)Angle(o->x - s->x, o->y - s->y);
            break;
        }
        case 2:
            if (!near(o, h->x, h->y, (uint16_t)(0x80 + h->r)) || is_train(o))
                continue;
            o->events |= h->events;
            h->hit = 1;
            if (s->kind == 3)
                o->attacker = s->role;
            break;
        case 4:
            if (o->type != 0xC || ((struct item *)o)->prev_item || !near(o, h->x, h->y, (uint16_t)(0x40 + h->r)))
                continue;
            o->events |= h->events;
            h->hit = 1;
            break;
        case 5:
            if (o->type == 1 && near(o, (uint16_t)cursor_x, (uint16_t)cursor_y, (uint16_t)(0x40 + h->r))) {
                o->events |= h->events;
                h->hit = 1;
            } else if (o->type == 0xC && near(o, (uint16_t)cursor_x, (uint16_t)cursor_y, (uint16_t)(0x80 + h->r))) {
                o->events |= h->events;
                h->hit = 1;
            }
            break;
        }
    }
}

/* HitArea (00875A): OR events into every object in the 3 x 3 tiles around (x, y) - r that lies within
   0x40 + r (vehicles 0x80 + r) of it: people (not hidden or dead) and loose type 0xC items; people get the
   attacker (src's owner when src is an effect) and the direction from src; statics of type 1 and 0xC by
   the box around the cursor. Returns non-zero if anything was hit. */
short HitArea(void *src, short x, short y, short r, short events)
{
    struct hit_area h;
    unsigned tx, ty, i, j;
    h.src = src;
    h.x = (uint16_t)(x - r);
    h.y = (uint16_t)(y - r);
    h.r = (uint16_t)r;
    h.events = (uint16_t)events;
    h.hit = 0;
    tx = (uint8_t)((h.x >> 8) - 1);
    if (tx > 0x5D)
        return 0;
    ty = (uint8_t)((h.y >> 8) - 1);
    if (ty > 0x5D)
        return 0;
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++) {
            uint16_t id = (uint16_t)grid[(ty + j) * 96 + tx + i];
            if (id)
                hit_area_list(&h, id);
        }
    return h.hit ? 0xFF : 0;
}

/* hit_dodge (008BD4): chance (of 255) that a shot hits, by stats bits 5-6. */
static const uint8_t hit_dodge[4] = {0xFF, 0x7F, 0x3F, 0x2A};

struct hit_test {
    struct obj *src;
    uint16_t events;
    int hit;
};

static void hit_test_list(struct hit_test *h, uint16_t id)
{
    uint16_t cx = (uint16_t)cursor_x, cy = (uint16_t)cursor_y;
    for (; id; id = at(id)->next) {
        struct obj *o = at(id);
        struct obj *s = h->src;
        uint16_t owner = s->role;
        if (o->flags & 0x10)
            continue;
        switch (o->kind) {
        case 1: {
            struct obj *ow = at(owner);
            uint16_t dodge;
            if (o->flags & 0x90 || !near(o, cx, cy, 0x80) || owner == id)
                continue;
            if (o->held && at(o->held)->type == 0x11 && at(o->held)->hp >= 0) {
                h->hit = 1;
                continue;
            }
            if (same_side(ow, o))
                continue;
            if (!ow->leader) {
                if ((o->role & 0xC) && (ow->role & 0xC))
                    continue;
            } else if (id < 0x162 || o->leader < 0x162)
                continue;
            o->attacker = owner;
            dodge = (o->stats & 0x60) >> 5;
            if (dodge && (uint8_t)RandomStep() > hit_dodge[dodge])
                continue;
            o->hp--;
            o->events |= h->events;
            o->hit_dir = s->dir;
            h->hit = 1;
            break;
        }
        case 2:
            if (!near(o, cx, cy, 0xC0) || owner == o->role || is_train(o))
                continue;
            o->events |= h->events;
            o->attacker = owner;
            o->hp--;
            h->hit = 1;
            break;
        case 4:
            if (o->type != 0xC || ((struct item *)o)->prev_item || !near(o, cx, cy, 0x80))
                continue;
            o->events |= h->events;
            h->hit = 1;
            break;
        case 5:
            if ((o->type == 1 && near(o, cx, cy, 0x80)) || (o->type == 0xC && near(o, cx, cy, 0xC0))) {
                o->events |= h->events;
                o->hp--;
                h->hit = 1;
            }
            break;
        }
    }
}

/* HitTest (008A80): hit the objects in the 2 x 2 tiles at the cursor: people within 0x80 (one hp, a dodge
   chance by stats bits 5-6), vehicles within 0xC0 (not src's, not trains), loose type 0xC items, statics
   of type 1 (0x80) and 0xC (0xC0). Returns non-zero if anything was hit. */
short HitTest(void *src, short events)
{
    struct hit_test h;
    unsigned tx, ty, i, j;
    if (!area_start(cursor_x, &tx) || !area_start(cursor_y, &ty))
        return 0;
    h.src = src;
    h.events = (uint16_t)events;
    h.hit = 0;
    for (j = 0; j < 2; j++)
        for (i = 0; i < 2; i++) {
            uint16_t id = (uint16_t)grid[(ty + j) * 96 + tx + i];
            if (id)
                hit_test_list(&h, id);
        }
    return h.hit ? 0xFF : 0;
}

static struct obj *find_at_list(struct obj *src, uint16_t id, uint16_t x, uint16_t y)
{
    for (; id; id = at(id)->next) {
        struct obj *o = at(id);
        if (o->flags & 0x10)
            continue;
        switch (o->kind) {
        case 1:
            if (o->flags & 0x90 || same_side(src, o))
                continue;
            if (!src->leader && (o->role & 0xC) && (src->role & 0xC))
                continue;
            if (near(o, x, y, 0x80))
                return o;
            break;
        case 2:
            if (near(o, x, y, 0xC0) && (uint16_t)((char *)src - objects) != o->role && !is_train(o))
                return o;
            break;
        case 4:
            if (o->type == 0xC && !((struct item *)o)->prev_item && near(o, x, y, 0x80))
                return o;
            break;
        case 5:
            if ((o->type == 1 && near(o, x, y, 0x80)) || (o->type == 0xC && near(o, x, y, 0xC0)))
                return o;
            break;
        }
    }
    return 0;
}

/* FindAt (008D7E): the first object in the 2 x 2 tiles at (x, y) that src can target, or 0. */
struct obj *FindAt(struct obj *src, short x, short y)
{
    unsigned tx, ty, i, j;
    if (!area_start(x, &tx) || !area_start(y, &ty))
        return 0;
    for (j = 0; j < 2; j++)
        for (i = 0; i < 2; i++) {
            uint16_t id = (uint16_t)grid[(ty + j) * 96 + tx + i];
            struct obj *o;
            if (id && (o = find_at_list(src, id, (uint16_t)x, (uint16_t)y)))
                return o;
        }
    return 0;
}

/* FindAgentAhead (008FE2): the person (not p, not hidden or dead) of the same group (same leader, or
   leading or led by p) within dist of the point p reaches moving at twice its speed; 0 if none. The
   cursor is set back to p's position. When the move is blocked the original returns the sine table
   address MoveCursor left in a0; its "x, y" are the table entries 2 and 3 on from the direction. */
struct obj *FindAgentAhead(struct obj *p, short dist)
{
    static struct obj table_obj;
    struct obj *found = 0;
    short d;
    d = MoveCursorFast((short)((uint8_t)p->speed * 2), p->dir);
    if (d >= 0) {
        unsigned i = p->dir;
        table_obj.x = i + 2 < 256 ? sin_table[i + 2] : 0;
        table_obj.y = i + 3 < 256 ? sin_table[i + 3] : 0;
        found = &table_obj;
    } else {
        int16_t half = (int16_t)(dist >> 1);
        unsigned tx, ty, i, j;
        uint16_t span;
        cursor_x -= half;
        tx = (uint8_t)(((uint16_t)cursor_x >> 8) - 1);
        if (tx <= 0x5E) {
            cursor_y -= half;
            ty = (uint8_t)(((uint16_t)cursor_y >> 8) - 1);
            if (ty <= 0x5E) {
                cursor_y -= half;
                cursor_x -= half;
                span = (uint16_t)(half * 4);
                for (j = 0; j < 2 && !found; j++)
                    for (i = 0; i < 2 && !found; i++) {
                        uint16_t id = (uint16_t)grid[(ty + j) * 96 + tx + i];
                        for (; id; id = at(id)->next) {
                            struct obj *o = at(id);
                            uint16_t pid = (uint16_t)((char *)p - objects);
                            if (o->kind != 1 || o == p || (o->flags & 0x90))
                                continue;
                            if ((uint16_t)(o->x - cursor_x) >= span || (uint16_t)(o->y - cursor_y) >= span)
                                continue;
                            if (o->leader == p->leader || o->leader == pid || p->leader == id) {
                                found = o;
                                break;
                            }
                        }
                    }
            }
        }
    }
    cursor_x = p->x;
    cursor_y = p->y;
    return found;
}

/* VehicleNearPos (0090D2): 1 if a vehicle (not a wreck, not a train) is in the 5 x 5 tiles around (x, y). */
char VehicleNearPos(short x, short y)
{
    unsigned tx = (uint8_t)(((uint16_t)x >> 8) - 2), ty = (uint8_t)(((uint16_t)y >> 8) - 2), i, j;
    if (tx > 0x5B || ty > 0x5B)
        return 0;
    for (j = 0; j < 5; j++)
        for (i = 0; i < 5; i++) {
            uint16_t id;
            for (id = (uint16_t)grid[(ty + j) * 96 + tx + i]; id; id = at(id)->next) {
                struct obj *o = at(id);
                if (o->kind == 2 && !(o->flags & 0x10) && !is_train(o))
                    return 1;
            }
        }
    return 0;
}

/* PersonNear (0091F8): 1 if a person (not dead) is in the 3 x 3 tiles around p (p itself counts). */
char PersonNear(struct obj *p)
{
    unsigned tx = (uint8_t)(((uint16_t)p->x >> 8) - 1), ty = (uint8_t)(((uint16_t)p->y >> 8) - 1), i, j;
    if (((uint16_t)p->x >> 8) == 0)
        tx = 0;
    if (tx > 0x5D)
        tx = 0x5D;
    if (((uint16_t)p->y >> 8) == 0)
        ty = 0;
    if (ty > 0x5D)
        ty = 0x5D;
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++) {
            uint16_t id;
            for (id = (uint16_t)grid[(ty + j) * 96 + tx + i]; id; id = at(id)->next) {
                struct obj *o = at(id);
                if (o->kind == 1 && !(o->flags & 0x10))
                    return 1;
            }
        }
    return 0;
}
