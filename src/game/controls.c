/* Pad controls in a mission, from controls.s and the start of screens.s: each pad's buttons become its
   player's command (struct syndicate: arg0/arg1, op; PlayerCommand carries it out, op + 0x20 = the whole
   group). The pad state block (pad_new or pad2_new) has the raw buttons and latches at its start and the
   pad's mission state 0x2954 bytes on (pad_lock, marker_on, group_mode, marker_target, ...). */
#include <string.h>
#include "render.h"
#include "draw.h"

extern char objects[];
extern short grid[];
extern char two_players;
extern short squad_max;
extern struct syndicate syndicates[];
extern uint16_t last_weapon[4];
extern struct obj *focus_obj, *focus_obj2;
extern uint8_t group_speed, pad2_group_speed;
extern char game_flags;
extern short hud_msg;
extern short frame_time;
extern uint8_t onscreen_mask;
extern uint16_t onscreen_list[];
extern short weapon_range[];

/* Offsets from the pad block (pad_new / pad2_new). */
enum {
    P_DIRS = 0, P_DIR = 2, P_START = 8, P_A = 0x11, P_B = 0x12, P_C = 0x13,
    P_LOCK = 0x2954, P_STAY = 0x2955, P_MARKER = 0x2956, P_GROUP = 0x2957,
    P_TARGET = 0x295C, P_DRUG = 0x295E, P_RANGE = 0x2964,
};

static uint8_t *P;              /* a6: the pad block */
static struct syndicate *CMD;   /* a5 */
static struct team_record *REC; /* a4 */
static struct obj *AG;          /* a3: the agent being steered */
static uint16_t *LASTW;         /* a2: its last weapon */

static uint16_t *pw(int ofs)
{
    return (uint16_t *)(P + ofs);
}

static struct obj *at(uint16_t id)
{
    return (struct obj *)(objects + id);
}

static int train(uint16_t id)
{
    const struct vehicle *v = (const struct vehicle *)at(id);
    return v->pad[0] || v->pad[1];
}

static struct obj **focus_slot(void)
{
    return P == &pad_new ? &focus_obj : &focus_obj2;
}

/* ResetControls (0092B8): pad locks and modes off, squad size 4 (2 each with two players), player 1
   selects from agent 0, player 2 from agent 2, no last weapons, focus on agents 0 and 2. */
void ResetControls(void)
{
    squad_max = two_players ? 2 : 4;
    syndicates[0].op = 0;
    team_rec[0].first_agent = 0;
    team_rec[0].sel_agent = 0;
    syndicates[1].op = 0;
    team_rec[1].first_agent = 2;
    team_rec[1].sel_agent = 0;
    memset(ram + 0xF68C, 0, 16);
    memset(last_weapon, 0, sizeof last_weapon);
    focus_obj = &agents[0];
    focus_obj2 = &agents[2];
}

/* set_marker_range (0093B0): the pad's marker range = range of the agent's held weapon, 0 if none. */
static void set_marker_range(void)
{
    *pw(P_RANGE) = AG->held ? (uint16_t)weapon_range[(int8_t)at(AG->held)->type] : 0;
}

static int on_screen(const struct obj *o, int16_t top)
{
    int16_t x = (int16_t)((o->x >> 4) - cam_x), y = (int16_t)((o->y >> 5) - cam_y - top);
    return (uint16_t)(x + view_ex) <= 0x140 + 2 * view_ex && (uint16_t)(y + view_above) < 0xB0 + view_above + view_below - 48;
}

/* octant_tests (009D96): is angle a within the octant the agent faces (0x40 wide). */
static int in_octant(uint8_t a)
{
    unsigned o = (uint8_t)(AG->dir + 0x10) >> 5;
    return (uint8_t)(a - o * 0x20 + 0x20) < 0x40;
}

static int faces(const struct obj *o)
{
    return in_octant((uint8_t)Angle(o->x - AG->x, o->y - AG->y));
}

/* The class searched for in _onscreen_list: 2 when the mask has it, else 1. */
static uint16_t target_class(void)
{
    uint8_t c = 4;
    do
        c >>= 1;
    while (c > onscreen_mask);
    return c;
}

/* Marker target d2: set it when it is on screen (locking the pad when it changed), else none. */
static void set_target(uint16_t id)
{
    if (!on_screen(at(id), 0x10)) {
        *pw(P_TARGET) = 0;
        return;
    }
    if (*pw(P_TARGET) != id) {
        *pw(P_TARGET) = id;
        P[P_LOCK] = 0xFF;
    }
}

/* pick_target (009CDA): marker target = the nearest person of the highest class in _onscreen_list within
   the octant the agent faces, if on screen; else none. */
static void pick_target(void)
{
    uint32_t best = 0xFFFFFFFF;
    uint16_t found = 0, cls, *l;
    if (!onscreen_mask || !onscreen_list[0]) {
        *pw(P_TARGET) = 0;
        return;
    }
    cls = target_class();
    for (l = onscreen_list; l[0]; l += 2) {
        struct obj *o;
        int16_t dx, dy;
        uint32_t d;
        if (l[0] != cls)
            continue;
        o = at(l[1]);
        dx = o->x - AG->x;
        dy = o->y - AG->y;
        d = (uint32_t)(dx * dx) + (uint32_t)(dy * dy);
        if (d >= best)
            continue;
        if (in_octant((uint8_t)Angle(dx, dy))) {
            best = d;
            found = l[1];
        }
    }
    set_target(found);
}

static int target_alive_on_screen(void)
{
    uint16_t t = *pw(P_TARGET);
    return t && at(t)->hp >= 0 && on_screen(at(t), 0x10);
}

/* targeting_on (009CA2): turn targeting on; keep the marker target if it is alive and on screen, else
   pick_target. */
static void targeting_on(void)
{
    P[P_MARKER] = 0xFF;
    if (target_alive_on_screen())
        set_target(*pw(P_TARGET));
    else
        pick_target();
}

/* pad_retarget (009E00): C held with targeting on: keep a live on-screen target, else pick_target; a new
   pad direction moves the marker to the nearest candidate beyond the current target that way, within the
   agent's facing octant. */
static void pad_retarget(void)
{
    uint16_t cur = *pw(P_TARGET), best, cls, *l;
    int16_t dir;
    uint16_t top, lim;
    const struct obj *c;

    if (!target_alive_on_screen()) {
        pick_target();
        return;
    }
    if (P[P_LOCK])
        return;
    dir = (int16_t)*pw(P_DIR);
    if (dir < 0)
        return;
    P[P_LOCK] = 0xFF;
    if (!onscreen_mask || !onscreen_list[0]) {
        *pw(P_TARGET) = 0;
        return;
    }
    cls = target_class();
    c = at(cur);
    best = cur;
    top = (uint16_t)((cam_y + 0x10 > view_above ? cam_y + 0x10 - view_above : 0) << 5);
    lim = top;
    switch (dir) {
    case 2:
        lim = 0xFFFF;
        break;
    case 6:
        lim = 0;
        break;
    case 3:
    case 4:
    case 5:
        lim = top + 0x1600 + ((view_above + view_below - 48) << 5);
        break;
    }
    for (l = onscreen_list; l[0]; l += 2) {
        const struct obj *o;
        uint16_t ox, oy;
        int take = 0;
        if (l[0] != cls)
            continue;
        o = at(l[1]);
        ox = (uint16_t)o->x;
        oy = (uint16_t)o->y;
        switch (dir) {
        case 0: take = oy < (uint16_t)c->y && oy >= lim; break;
        case 1: take = (uint16_t)c->x < ox && oy < (uint16_t)c->y && oy >= lim; break;
        case 2: take = ox > (uint16_t)c->x && ox <= lim; break;
        case 3: take = (uint16_t)c->x < ox && oy > (uint16_t)c->y && oy <= lim; break;
        case 4: take = oy > (uint16_t)c->y && oy <= lim; break;
        case 5: take = (uint16_t)c->x > ox && oy > (uint16_t)c->y && oy <= lim; break;
        case 6: take = ox < (uint16_t)c->x && ox >= lim; break;
        case 7: take = (uint16_t)c->x > ox && oy < (uint16_t)c->y && oy >= lim; break;
        }
        if (!take || !faces(o))
            continue;
        lim = (dir == 2 || dir == 6) ? ox : oy;
        best = l[1];
    }
    *pw(P_TARGET) = best;
}

static void cmd_at(int16_t x, int16_t y, uint8_t op)
{
    CMD->arg0 = (uint16_t)x;
    CMD->arg1 = (uint16_t)y;
    CMD->op = op;
}

/* cmd_stay (009B26): walk to the agent's own position (op 3). */
static void cmd_stay(void)
{
    cmd_at(AG->x, AG->y, 3);
}

/* fire_delay (00980B): button repeat delay by held weapon type. */
static const uint8_t fire_delay[21] = {
    0x6c, 0x7f, 0x7f, 0x7f, 0x7f, 0x21, 0x32, 0x7f, 0x32, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f,
    0x7f, 0x7f, 0x7f, 0x7f, 0x7f,
};

/* pad_fire (0097A2): fire (op 8) at the marker target, or at the point 32 steps ahead; the button repeat
   delay (*latch) by weapon type. */
static void pad_fire(uint8_t *latch)
{
    uint16_t held = AG->held, t;
    if (held) {
        uint8_t type = at(held)->type;
        *latch = type < sizeof fire_delay ? fire_delay[type] : 0x7F;
        if (type == 0xB || type == 0x11) {
            CMD->op = 8;
            return;
        }
    } else
        *latch = 0x7F;
    t = *pw(P_TARGET);
    if (t) {
        CMD->arg0 = (uint16_t)at(t)->x;
        CMD->arg1 = (uint16_t)at(t)->y;
    } else {
        CMD->arg0 = (uint16_t)((sin_table[AG->dir] << 5) + AG->x);
        CMD->arg1 = (uint16_t)((cos_table[AG->dir] << 5) + AG->y);
    }
    CMD->op = 8;
}

/* pad_drug_choose (0098B8): left/right: previous/next drug. */
static void pad_drug_choose(uint8_t lr)
{
    uint16_t d = *pw(P_DRUG);
    if (!lr)
        return;
    if (lr < 8)
        d = d >= 4 ? d - 4 : 0;
    else if (lr == 8) {
        d += 4;
        if (d >= 0xC)
            d = 8;
    } else
        return;
    *pw(P_DRUG) = d;
    P[P_LOCK] = 0xFF;
}

/* pad_drug_menu (00985E): A held: up/down raise or lower the chosen drug by 0x20 (ops 0xC, 0xE, 0xD
   with the new level), left/right choose adrenaline, perception or intelligence. */
static void pad_drug_menu(void)
{
    static const uint8_t level_ofs[3] = {0x45, 0x4D, 0x49};
    static const uint8_t ops[3] = {0x0C, 0x0E, 0x0D};
    uint8_t lr = P[P_DIRS] & 0xC, ud, v;
    uint16_t d = *pw(P_DRUG);
    if (lr == P[P_DIRS]) {
        pad_drug_choose(lr);
        return;
    }
    if (lr)
        return;
    ud = P[P_DIRS];
    v = ((uint8_t *)AG)[level_ofs[d >> 2]];
    if (ud == 1)
        v = v > 0xFF - 0x20 ? 0xFF : (uint8_t)(v + 0x20);
    else if (ud == 2)
        v = v < 0x20 ? 0 : (uint8_t)(v - 0x20);
    else
        return;
    CMD->arg1 = v;
    CMD->arg0 = REC->sel_agent;
    CMD->op = ops[d >> 2];
    P[P_LOCK] = 0x21;
}

/* pad_select_agent (009942): select the previous/next living agent (op 6). */
static void pad_select_agent(uint8_t lr)
{
    struct obj *base = &agents[REC->first_agent];
    short n = squad_max;
    uint16_t s = REC->sel_agent;
    if (!lr)
        return;
    if (lr == 8) {
        do {
            if (++s >= (uint16_t)squad_max)
                s = 0;
            if (base[s].hp >= 0)
                break;
        } while (--n);
    } else if (lr < 8) {
        do {
            s = s ? s - 1 : (uint16_t)(squad_max - 1);
            if (base[s].hp >= 0)
                break;
        } while (--n);
    } else
        return;
    CMD->arg0 = s;
    CMD->op = 6;
    P[P_LOCK] = 0xFF;
}

/* pad_choose (0098E4): B held: up/down step through the carried items, left/right select the
   previous/next living agent (in a vehicle in group mode only up/down). */
static void pad_choose(void)
{
    uint8_t lr = P[P_DIRS] & 0xC, ud;
    uint16_t it;
    if (AG->vehicle && P[P_GROUP]) {
        if (lr)
            return;
    } else {
        if (lr == P[P_DIRS]) {
            pad_select_agent(lr);
            return;
        }
        if (lr)
            return;
    }
    ud = P[P_DIRS];
    if (!ud)
        return;
    if (ud == 1) {
        it = ((struct item *)at(*LASTW))->prev_item;
        if (it < 0x3442) {
            uint16_t n = AG->items;
            do {
                it = n;
                n = ((struct item *)at(n))->next_item;
            } while (n);
        }
    } else if (ud == 2) {
        it = ((struct item *)at(*LASTW))->next_item;
        if (!it)
            it = AG->items;
    } else
        return;
    *LASTW = it;
    P[P_LOCK] = 0xFF;
}

/* clear_marker_if (009BBE) */
static void clear_marker_if(uint16_t *t, uint16_t id)
{
    if (*t == id)
        *t = 0;
}

/* pad_idle (009AB0): no direction: for the agent (in group mode the whole squad) stop (op 0x18 in a
   vehicle, op 3 on its own spot on foot); standing on an item pick it up (fewer than 8 carried), on a
   vehicle enter it (op 9). Returns 1 when it ended the command without the group adjustment. */
static int pad_idle(void)
{
    struct obj *a;
    short n;
    int skip = 0;
    if (!P[P_GROUP]) {
        a = AG;
        n = 0;
    } else {
        a = &agents[REC->first_agent];
        n = (short)(squad_max - 1);
    }
    for (; n >= 0; n--, a++) {
        uint16_t id;
        if (a->vehicle) {
            if (a == AG) {
                /* drops its return address: the loop goes on, then pad_command returns at once */
                CMD->op = 0x18;
                AG->speed = 0;
                skip = 1;
            }
            continue;
        }
        if (a->type) {
            if (a == AG && a->type == 2)
                cmd_stay();
            continue;
        }
        if (P[P_STAY]) {
            cmd_stay();
            return skip;
        }
        id = (uint16_t)grid[(uint8_t)((uint16_t)a->y >> 8) * 96 + (uint8_t)((uint16_t)a->x >> 8)];
        if (!id)
            continue;
        for (; id; id = at(id)->next) {
            struct obj *o = at(id);
            if (o->kind == 4) {
                uint16_t k, c = 0;
                if (((struct item *)o)->owner)
                    continue;
                for (k = a->items; k; k = ((struct item *)at(k))->next_item)
                    c++;
                if (c < 8) {
                    a->timer = id;
                    a->type = 5;
                    a->resume_type = 9;
                    hud_msg = 7;
                }
                goto next_agent;
            }
            if (o->kind == 2 && a == AG && !((struct vehicle *)o)->first_rider && o->hp >= 0) {
                CMD->arg0 = id;
                hud_msg = 0x11;
                CMD->op = 9;
                clear_marker_if((uint16_t *)(ram + 0xF694), id);
                clear_marker_if((uint16_t *)(ram + 0xF698), id);
                return skip;
            }
        }
        if (a == AG)
            cmd_stay();
    next_agent:;
    }
    return skip;
}

/* pad_move (0099A2): with two players an agent off the screen walks to the screen centre (op 0x1B; in a
   vehicle leaves it, op 0x19); a direction walks one step that way (op 3; in a vehicle drives or stops,
   op 0x18); none: pad_idle. Returns 1 when the command skips the group adjustment. */
static int pad_move(void)
{
    static const int16_t step_dx[8] = {0, 0xC0, 0xC0, 0xC0, 0, -0xC0, -0xC0, -0xC0};
    static const int16_t step_dy[8] = {-0xC0, -0xC0, 0, 0xC0, 0xC0, 0xC0, 0, -0xC0};
    static const uint8_t need[8] = {0x00, 0xE0, 0x00, 0xA0, 0x00, 0x60, 0x00, 0x20};
    int16_t d;
    int16_t x, y;

    if (two_players && ((uint16_t)(((uint16_t)AG->x >> 4) - cam_x + view_ex) >= 0x140 + 2 * view_ex ||
                        (uint16_t)(((uint16_t)AG->y >> 5) - cam_y - 8 + view_above) >= 0xB0 + view_above + view_below - 48)) {
        AG->flags &= 0x7FFF;
        if (AG->vehicle) {
            P[P_STAY] = 0xFF;
            CMD->op = 0x19;
            return 0;
        }
        cmd_at((int16_t)((cam_x + 0xA0) << 4), (int16_t)((cam_y + 0x58) << 5), 0x1B);
        return 0;
    }
    d = (int16_t)*pw(P_DIR);
    if (d < 0)
        return pad_idle();
    if (AG->vehicle) {
        uint8_t vd = at(AG->vehicle)->dir;
        AG->dir = vd;
        if (!need[d] || need[d] == vd) {
            CMD->op = 0x18;
            AG->speed = 0;
            return 1;
        }
        if (!AG->speed)
            AG->speed = 0x10;
    }
    x = AG->x + step_dx[d];
    y = AG->y + step_dy[d];
    cmd_at(x, y, 3);
    P[P_STAY] = 0;
    if (AG->speed)
        pad2_group_speed = AG->speed;
    if ((uint16_t)(((uint16_t)x >> 4) - cam_x + view_ex) < 0x140 + 2 * view_ex &&
        (uint16_t)(((uint16_t)y >> 5) - cam_y - 8 + view_above) < 0xB0 + view_above + view_below - 48)
        return 0;
    if (!AG->vehicle) {
        cmd_stay();
        return 0;
    }
    CMD->op = 0x18;
    AG->speed = 0;
    return 1;
}

/* pad_use_by_type (009BDE): use item id by its type: 1-8 op 7 and targeting on, 0xA op 8 (unless
   destroyed), 0xB op 0xA, 0x13 nothing, others op 7 with targeting off. */
static void pad_use_by_type(uint16_t id)
{
    uint8_t t = at(id)->type;
    if (t >= 1 && t <= 8) {
        CMD->arg0 = id;
        CMD->op = 7;
        targeting_on();
    } else if (t == 0xA) {
        if (at(id)->hp >= 0) {
            CMD->arg0 = id;
            CMD->op = 8;
        }
    } else if (t == 0xB) {
        uint16_t n;
        if (AG->type || AG->resume_type)
            return;
        CMD->arg0 = id;
        CMD->op = 0xA;
        P[P_STAY] = 0xFF;
        n = ((struct item *)at(id))->next_item;
        *LASTW = n ? n : AG->items;
    } else if (t != 0x13) {
        P[P_MARKER] = 0;
        CMD->arg0 = id;
        CMD->op = 7;
    }
}

/* pad_use_item (009BC6): types from 0xA on op 7, else pad_use_by_type. */
static void pad_use_item(uint16_t id)
{
    if (at(id)->type >= 0xA) {
        CMD->arg0 = id;
        CMD->op = 7;
        return;
    }
    pad_use_by_type(id);
}

/* A fresh press is 0xFF, held 0x7F (consumed), released 0. */
#define FRESH(b) ((int8_t)(b) < 0)

/* Start & A: in a vehicle leave it when stopped (returns 1), else group mode on/off (returns 0). */
static int toggle_group(void)
{
    if (AG->vehicle) {
        if (!AG->speed) {
            P[P_STAY] = 0xFF;
            hud_msg = 0x12;
            CMD->op = 0x19;
        }
        return 1;
    }
    CMD->arg0 = (uint16_t)AG->x;
    CMD->arg1 = (uint16_t)AG->y;
    if (P[P_GROUP]) {
        P[P_GROUP] = 0;
        hud_msg = 2;
        CMD->op = 0x38;
    } else {
        P[P_GROUP] = 0xFF;
        hud_msg = 1;
        CMD->op = 0x23;
    }
    return 0;
}

/* Start & B: drop the held weapon (or the last chosen item), not in a vehicle. */
static void drop_weapon(void)
{
    uint16_t it;
    if (AG->vehicle)
        return;
    it = AG->held;
    if (!it && !(it = *LASTW))
        return;
    if (AG->type || AG->resume_type)
        return;
    CMD->arg0 = it;
    CMD->op = 0xA;
    P[P_STAY] = 0xFF;
    it = ((struct item *)at(it))->next_item;
    *LASTW = it ? it : AG->items;
    hud_msg = 8;
}

static unsigned actions; /* host actions newly pressed this frame (port addition, player 1 only) */

/* pad_command (0093D4): turn the pad into the command for its selected agent (a dead one passes to the
   next living agent). */
static void pad_command(void)
{
    int skip_group = 0;
    uint8_t a, b, c;

    pad2_group_speed = 0xFF;
    for (;;) {
        unsigned idx = (uint8_t)(REC->first_agent + REC->sel_agent);
        short k;
        LASTW = (uint16_t *)((uint8_t *)last_weapon + idx * 2);
        AG = &agents[idx];
        if (AG->hp >= 0)
            break;
        P[P_LOCK] = 0xFF;
        P[P_STAY] = 0xFF;
        P[P_MARKER] = 0;
        for (k = 0; k < squad_max; k++)
            if (agents[REC->first_agent + k].hp >= 0)
                break;
        if (k == squad_max)
            return;
        REC->sel_agent = (unsigned char)k;
    }
    if (!P[P_DIRS])
        P[P_LOCK] = 0;
    AG->flags |= (short)0x8000;
    *focus_slot() = AG;

    if (CMD == &syndicates[0] && actions) {
        unsigned n;
        if (actions & ACT_DESTRUCT) {
            hud_msg = 0x13;
            CMD->op = 0x10;
        } else if (actions & ACT_PANIC) {
            targeting_on();
            hud_msg = 3;
            CMD->op = 0x11;
        } else if (actions & ACT_GUARD) {
            targeting_on();
            hud_msg = 4;
            CMD->op = 0xF;
        } else if (actions & ACT_SLEEP) {
            P[P_MARKER] = 0;
            hud_msg = 5;
            CMD->op = 0x1C;
        } else if (actions & ACT_GROUP) {
            if (!toggle_group())
                return;
        } else if (actions & ACT_DROP) {
            drop_weapon();
            return;
        } else if (actions & (ACT_PREV | ACT_NEXT)) {
            pad_select_agent(actions & ACT_PREV ? 4 : 8);
            return;
        } else {
            for (n = 0; n < 4; n++)
                if (actions & ACT_AGENT1 << n && n < (unsigned)squad_max && agents[REC->first_agent + n].hp >= 0) {
                    CMD->arg0 = n;
                    CMD->op = 6;
                }
            return;
        }
        goto group;
    }

    if (P[P_START]) {
        if (!FRESH(P[P_START]))
            return;
        if ((game_flags & 6) && !(P[P_START + 1] | P[P_START + 2] | P[P_START + 3]))
            return;
        P[P_START] = 0x7F;
        if (P[P_A]) {
            P[P_A] = 0x7F;
            if (P[P_B] || P[P_C])
                return;
            if (toggle_group())
                goto group;
            return;
        }
        if (!P[P_B])
            return;
        P[P_B] = 0x7F;
        if (P[P_C])
            return;
        drop_weapon();
        return;
    }

    a = P[P_A];
    b = P[P_B];
    c = P[P_C];
    if (a && b && c) {
        if (FRESH(a | b | c)) {
            P[P_A] = P[P_B] = P[P_C] = 0x7F;
            hud_msg = 0x13;
            CMD->op = 0x10;
        }
        goto group;
    }
    if (a && b) {
        if (FRESH(a | b)) {
            P[P_A] = P[P_B] = 0x7F;
            targeting_on();
            hud_msg = 3;
            CMD->op = 0x11;
        }
        goto group;
    }
    if (!a && b && c) {
        if (FRESH(b | c)) {
            P[P_B] = P[P_C] = 0x7F;
            P[P_MARKER] = 0;
            hud_msg = 5;
            CMD->op = 0x1C;
        }
        goto group;
    }
    if (a && c) {
        if (FRESH(a | c)) {
            P[P_A] = P[P_C] = 0x7F;
            targeting_on();
            hud_msg = 4;
            CMD->op = 0xF;
        }
        goto group;
    }
    if (a) {
        int8_t l;
        if (FRESH(a)) {
            P[P_A] = 0x7F;
            P[P_LOCK] = 0xFF;
            goto group;
        }
        hud_msg = (short)(((clock_ticks >> 8) & 3) + 9);
        l = (int8_t)P[P_LOCK];
        if (l < 0)
            return;
        l = (int8_t)(l - (uint8_t)frame_time);
        P[P_LOCK] = (uint8_t)l;
        if (l > 0)
            return;
        P[P_LOCK] = 0;
        pad_drug_menu();
        goto group;
    }
    if (b) {
        uint8_t d, lr;
        if (FRESH(b)) {
            P[P_B] = 0x7F;
            P[P_LOCK] = 0xFF;
            return;
        }
        hud_msg = (short)(((clock_ticks >> 8) & 3) + 0xD);
        if (P[P_LOCK])
            return;
        d = P[P_DIRS];
        if (!d)
            return;
        lr = d & 0xC;
        if (lr) {
            if (lr == d)
                pad_choose();
            return;
        }
        if (!*LASTW)
            goto group;
        pad_choose();
        P[P_LOCK] = 0xFF;
        if (!*LASTW)
            return;
        pad_use_item(*LASTW);
        goto group;
    }
    if (P[P_MARKER]) {
        uint16_t t = *pw(P_TARGET);
        struct obj *o = t ? at(t) : 0;
        if (!o || o->hp < 0 || (o->vehicle && train(o->vehicle)) || !faces(o))
            pick_target();
    }
    c = P[P_C];
    if (!c) {
        skip_group = pad_move();
    } else if (!FRESH(c)) {
        if (!P[P_MARKER])
            return;
        pad_retarget();
        if (P[P_C] >= 0x7F)
            return;
        P[P_C] = (uint8_t)(P[P_C] - (uint8_t)frame_time);
        if ((int8_t)P[P_C] <= 0)
            pad_fire(&P[P_C]);
        else
            return;
    } else if (P[P_MARKER]) {
        P[P_C] = 0x7F;
        pad_fire(&P[P_C]);
    } else {
        static uint8_t no_latch; /* the original writes the delay through a stale a1 */
        P[P_LOCK] = 0xFF;
        if (!*LASTW)
            pad_fire(&no_latch);
        else
            pad_use_by_type(*LASTW);
    }
    if (skip_group)
        return;
group:
    if (P[P_GROUP] && !(AG->vehicle && CMD->op == 3))
        CMD->op += 0x20;
}

/* ReadControls (00931C): latch the buttons, clear the agents' "controlled" flag (bit 15), turn each pad
   into its player's command (one pad steers all 4 agents in one-player games; with two, a dead focus agent
   hands over to pad 2) and set the marker ranges. */
void ReadControls(void)
{
    static unsigned held;
    int i;
    LatchPadState();
    actions = host_actions() & ~held;
    held = host_actions();
    for (i = 0; i < 4; i++)
        agents[i].flags &= 0x7FFF;
    P = &pad_new;
    CMD = &syndicates[0];
    REC = &team_rec[0];
    pad_command();
    set_marker_range();
    if (!two_players) {
        team_rec[1].first_agent = team_rec[0].first_agent;
        team_rec[1].sel_agent = team_rec[0].sel_agent;
        group_speed = pad2_group_speed;
        return;
    }
    group_speed = pad2_group_speed;
    P = &pad2_new;
    CMD = &syndicates[1];
    REC = &team_rec[1];
    pad_command();
    set_marker_range();
    if (focus_obj->hp < 0)
        focus_obj = focus_obj2;
}
