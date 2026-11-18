#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "game.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "equip.h"
#include "hit.h"
#include "maths.h"
#include "move.h"
#include "sound.h"

#define START_EFFECT ((struct obj *(*)(short, short, char, unsigned char, short, char))StartEffect)

struct item *NthItem(p, n)
struct obj *p;
unsigned short n;
{
    struct item *it, *t;
    int i;

    i = 1;
    it = (struct item *)((long)objects + p->items);
    for (; i < n; i++)
        if (it->next_item) {
            t = it;
            it = (struct item *)(objects + t->next_item);
        }
    return it;
}

int AttachItem(it, holder)
struct item *it;
struct obj *holder;
{
    struct item *q;
    unsigned short n = 0;

    it->next_item = n;
    if (holder->items) {
        q = (struct item *)((long)objects + holder->items);
        while (q->next_item) {
            q = (struct item *)((char *)objects + q->next_item);
            n++;
        }
        if (n >= 7)
            return 0;
        it->prev_item = (long)q - (long)objects;
        q->next_item = (long)it - (long)objects;
    } else {
        it->prev_item = (long)holder - (long)objects;
        holder->items = (long)it - (long)objects;
    }
    it->flags |= 0x80;
    it->owner = (long)holder - (long)objects;
}

long CarriedWeight(p)
struct obj *p;
{
    unsigned id, sum;
    struct item *it;

    sum = 0;
    if ((id = p->items) != 0)
        while (id) {
            it = (struct item *)(objects + id);
            sum += item_weight[it->type];
            id = it->next_item;
        }
    return sum;
}

void RememberTargetReply(p)
struct obj *p;
{
    struct item *it; long q;
 if (p->held) { q = (long)objects + p->held; it = (struct item *)q; if (it->ammo >= 0) p->reaction = held_reaction[it->type]; }
}

int HasItemType(p, type)
struct obj *p;
int type;
{
    unsigned id;
    struct item *it;

    if ((id = p->items) != 0)
        while (id) {
            it = (struct item *)(objects + id);
            if (it->type == type)
                return 1;
            id = it->next_item;
        }
    return 0;
}

int CountItems(p)
struct obj *p;
{
    unsigned id;
    int n;
    unsigned long off;

    n = 0;
    if ((id = p->items) != 0)
        while (id) {
            off = id;
            n++;
            id = ((struct item *)(objects + off))->next_item;
        }
    return n;
}

int TargetItemFlag(p)
struct obj *p;
{
    struct item *it;

    it = (struct item *)((long)objects + p->held);
    if (it >= items)
        return item_flag[it->type];
    return 0;
}

int TargetRaisesAlert(p)
struct obj *p;
{
    struct item *it;

    it = (struct item *)((long)objects + p->held);
    if (it >= items)
        return item_alert[it->type];
    return 0;
}

int HeldEmpty(a)
struct obj *a;
{
    struct item *it;

    it = (struct item *)((long)objects + a->held);
    if (it >= items && it->ammo < 0)
        return 1;
    return 0;
}

int DropHeldItem(p)
struct obj *p;
{
    short vz_;
    struct item *q;
    struct item *it;
    struct item *t;
    long u;

    if (p->held) {
        it = (struct item *)((long)objects + p->held);
        DATOGGLE(it->flags, it->next_item);
        u = (&language)[1] - (&language)[0];
        q = (struct item *)((long)objects + it->prev_item);
        DTOGGLE(p->x, p->y);
        if ((struct item *)p == q) {
            if (it->next_item)
                { t = (struct item *)((long)objects + it->next_item); t->prev_item = it->prev_item; }
            ATOGGLE(it->flags, it->next_item);
            DTOGGLE(p->x, p->y);
            p->items = it->next_item;
        } else {

            q->next_item = it->next_item;

            if (it->next_item) {

                { struct item *t2; t2 = it; ((struct item *)(objects + t2->next_item))->prev_item = it->prev_item; }
            }
        }
        it->prev_item = 0;
        it->next_item = 0;
        it->owner = 0;
        it->flags &= ~0x80;
        it->flip = Random(0x100);
    }
    p->held = p->reaction = 0;
}

int DropAllItems(p)
struct obj *p;
{
    unsigned short i;
    struct item *q;
    short x, y;
    long unused;

    i = p->items;
    if (i) {
        p->items = 0;
        p->held = p->reaction = 0;
        while (i) {
            q = (struct item *)(objects + i);
            i = q->next_item;
            q->prev_item = 0;
            q->next_item = 0;
            q->owner = 0;
            q->flags &= ~0x80;
            q->flip = Random(0x100);
            x = p->x & 0xff;
            y = p->y & 0xff;
            x += Random(0xff) - 100;
            y += Random(0xff) - 100;
            if (x >= 0x100)
                x -= 100;
            if (y >= 0x100)
                y -= 100;
            if (x < 0)
                x += 100;
            if (y < 0)
                y += 100;
            x = (p->x & 0xff00) + x;
            y = (p->y & 0xff00) + y;
            if (!CanStandAt(x, y)) {
                x = p->x;
                y = p->y;
            }
            MoveObject(q, x, y);
        }
    }
}

int DestroyAllItems(p)
struct obj *p;
{
    unsigned id;
    struct item *it;

    if ((id = p->items) != 0) {
        p->items = 0;
        p->held = p->reaction = 0;
        while (id) {
            it = (struct item *)(objects + id);
            FreeObject(it);
            id = it->next_item;
            it->type = 0;
        }
    }
}

int PickWeapon(p, dist)
struct obj *p;
unsigned short dist;
{
    unsigned short prio;
    struct item *best;
    struct item *it;
    unsigned short id;
    long q;
    struct obj *o;

    best = 0;
    prio = 1;
    if (id = p->items) {
        while (id) {
            it = (struct item *)(objects + id);
            switch (it->type) {
            case 1:
                break;
            case 2:
                if (prio <= 4 && it->ammo >= 0 && dist <= 0x500) {
                    best = it;
                    prio = 4;
                }
                break;
            case 4:
                if (prio <= 5 && it->ammo >= 0 && dist <= 0x400) {
                    best = it;
                    prio = 5;
                }
                break;
            case 5:
                if (prio <= 7 && it->ammo >= 0 && dist <= 0x700) {
                    best = it;
                    prio = 7;
                }
                break;
            case 6:
                if (prio <= 8 && it->ammo >= 0 && dist <= 0xB00) {
                    best = it;
                    prio = 8;
                }
                break;
            case 7:
                if (prio <= 9 && it->ammo >= 0 && dist <= 0x1000) {
                    best = it;
                    prio = 9;
                }
                break;
            case 8:
                if (prio <= 6 && it->ammo >= 0 && dist <= 0x600) {
                    best = it;
                    prio = 6;
                }
                break;
            case 9:
                if (prio <= 5 && it->ammo >= 0 && dist <= 0x1800) {
                    best = it;
                    prio = 5;
                }
                break;
            case 19:
                break;
            case 3:
                if (prio <= 1 && it->ammo >= 0 && dist <= 0x1400) {
                    best = it;
                    prio = 1;
                }
                break;
            }
            id = it->next_item;
        }
    }
    if ((long)best == 0) {
        if ((o = (struct obj *)q, 1) * 0 + (q = (long)objects + p->held, o = (struct obj *)q)->hp < 0)
            return 0;
        return p->held;
    }
    return (char *)best - objects;
}

int ChooseWeapon(p, dist, want)
struct obj *p;
unsigned short dist;
unsigned char want;
{
    unsigned short prio;
    struct item *best;
    struct item *it;
    unsigned short id;
    struct item *found;
    short m;
    short vz_;

    best = 0;
    found = 0;
    m = -1;
    prio = 1;
    if (id = p->items) {
        while (id) {
            it = (struct item *)(objects + id);
            switch (it->type) {
            case 2:
                if (prio <= 4 && it->ammo >= 0 && dist <= 0x500) {
                    best = it;
                    prio = 4;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 4:
                if (prio <= 5 && it->ammo >= 0 && dist <= 0x400) {
                    best = it;
                    prio = 5;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 5:
                if (prio <= 7 && it->ammo >= 0 && dist <= 0x700) {
                    best = it;
                    prio = 7;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 6:
                if (prio <= 8 && it->ammo >= 0 && dist <= 0xB00) {
                    best = it;
                    prio = 8;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 7:
                if (prio <= 9 && it->ammo >= 0 && dist <= 0x1000) {
                    best = it;
                    prio = 9;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 8:
                if (prio <= 6 && it->ammo >= 0 && dist <= 0x600) {
                    best = it;
                    prio = 6;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 9:
                if (prio <= 5 && it->ammo >= 0 && dist <= 0x1800) {
                    best = it;
                    prio = 5;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 3:
                if (prio <= 1 && it->ammo >= 0 && dist <= 0x1400) {
                    best = it;
                    prio = 1;
                }
                if (it->type == want && it->ammo > m)
                    found = it;
                break;
            case 1:
                if (it->type == want)
                    found = it;
                break;
            case 17:
            case 18:
            case 19:
                if (it->type == want && it->ammo > m && it->ammo >= (long)max_ammo[it->type] * 10 / 100)
                    found = it;
                break;
            case 11:
            case 13:
            case 14:
            case 15:
                if (it->type == want)
                    found = it;
                break;
            }
            id = it->next_item;
        }
    }
    if (found)
        return (long)found - (long)objects;
    DTOGGLE(p->x, p->y);
    if (!best) {
        if (((struct obj *)((long)objects + p->held))->hp < 0)
            return 0;
        return p->held;
    }
    ATOGGLE(best->x, best->y);
    return (char *)best - objects;
}

struct obj *StartEffect(x, y, dir, range, owner, type)
short x, y;
char dir;
unsigned char range;
short owner;
char type;
{
    struct obj *o;

    if (o = AllocEffect(x, y)) {
        o->dir = dir;
        o->hp = range;
        o->type = type;
        o->role = owner;
        return o;
    }
    return 0;
}

void CancelBurn(p)
struct obj *p;
{
    unsigned short t;

    if (p->events) {
        t = p->events;
        p->events = 0;
        if (t & 0xD9L)
            p->hp = -1;
    }
}

void UpdateItems()
{
    short vz_;
    struct item *p;
    short i, mode, s, spread, anim;
    struct obj *holder;
    struct obj *fx;
    struct obj *q;
    long u1, u2;

    for (p = items; p < items + 128; p++) {
        if (!p->kind)
            continue;
        mode = 0;
        anim = 0;
        if (p->owner) {
            holder = (struct obj *)((long)objects + p->owner);
            DTOGGLE(p->x, p->y);
            MoveObject(p, holder->x, holder->y);
            p->dir = holder->dir;
            if ((unsigned)((long)p - (long)objects) == holder->held && p->ammo >= 0) {
                DTOGGLE(p->x, p->y);
                if (holder->reaction) {
                    mode = 2;
                    spread = 15 - PerceptionMod(holder, 15);
                } else
                    mode = 1;
            }
        }
        switch (p->type) {
        case 0:
            break;
        case 1:
            if (mode == 1) {
                DTOGGLE(holder->dir, holder->flags);
                StartEffect(p->x, p->y, 0, 0, p->owner, 0x32);
            }
            if (!mode) {
                anim = 0x16f;
                AnimNext(p);
            }
            break;
        case 2:
            if (mode == 2) {
                EventStub(2, p);
                QueueSound(p, 7);
                if (spread)
                    s = Random(spread) - spread / 2;
                else
                    s = 0;
                START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir + s, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x1d);
                p->ammo--;
            }
            if (!mode) {
                anim = 0x170;
                AnimNext(p);
            }
            break;
        case 3:
            if (mode == 2) {
                p->x + p->y;
                EventStub(0x16, p);
                QueueSound(p, 9);
                START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x2c);
                p->x + p->y;
                p->ammo--;
            }
            if (!mode) {
                anim = 0x171;
                AnimNext(p);
            }
            break;
        case 4:
            if (mode == 2) {
                EventStub(1, p);
                QueueSound(p, 10);
                p->ammo--;
                for (i = -3; i <= 3; i++) {
                    short t;

                    if (spread)
                        t = Random(spread) - spread / 2;
                    else
                        t = 0;
                    START_EFFECT(p->x, p->y, i / 2 + *(unsigned char *)&(q = (struct obj *)p)->dir + t, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x1d);
                }
            }
            fx->dir + fx->flags;
            if (!mode) {
                anim = 0x172;
                AnimNext(p);
            }
            break;
        case 5:
            if (mode == 2) {
                EventStub(0xb, p);
                QueueSound(p, 0xb);
                if (spread)
                    s = Random(spread) - spread / 2;
                else
                    s = 0;
                START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir + s, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x1d);
                p->ammo--;
            }
            if (!mode) {
                anim = 0x173;
                AnimNext(p);
            }
            break;
        case 6:
            if (mode == 2) {
                EventStub(0xd, p);
                QueueSound(p, 6);
                for (i = 0; i < 5; i++) {
                    short t;

                    p->ammo + p->anim;
                    if (spread)
                        t = Random(spread) - spread / 2;
                    else
                        t = 0;
                    START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir + t, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x1d);
                    p->ammo--;
                }
            }
            if (!mode) {
                anim = 0x174;
                AnimNext(p);
            }
            break;
        case 7:
            if (mode == 2) {
                EventStub(4, p);
                QueueSound(p, 4);
                if (spread)
                    s = Random(spread) - spread / 2;
                else
                    s = 0;
                p->x + p->y;
                START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir + s, (long)(int)(weapon_range[p->type] >> 6), p->owner, 0x26);
                p->x + p->y;
                p->ammo--;
            }
            if (!mode) {
                anim = 0x175;
                AnimNext(p);
            }
            break;
        case 8:
            if (mode == 2) {
                EventStub(5, p);
                QueueSound(p, 3);
                fx = START_EFFECT(p->x + SinScaled(0xa0, (*(unsigned char *)&p->dir + 0x10) & 0xe0), p->y + CosScaled(0xa0, (*(unsigned char *)&p->dir + 0x10) & 0xe0), *(unsigned char *)&p->dir, (long)(int)(weapon_range[p->type] / 0x72), p->owner, 0x20);
                if (fx) {
                    cursor_x = fx->x;
                    cursor_y = fx->y;
                    MoveCursorDir((unsigned short)Random(0x156) + 0x39L, fx->dir);
                    MoveObject(fx, cursor_x, cursor_y);
                }
                p->ammo--;
            }
            if (!mode) {
                anim = 0x176;
                AnimNext(p);
            }
            break;
        case 9:
            if (mode == 2) {
                holder->dir + holder->flags;
                EventStub(0xc, p);
                QueueSound(p, 5);
                if (spread)
                    s = Random(spread) - spread / 2;
                else
                    s = 0;
                START_EFFECT(p->x, p->y, *(unsigned char *)&p->dir + s, (long)(int)(weapon_range[p->type] >> 7), p->owner, 0x1d);
                p->ammo--;
            }
            if (!mode) {
                anim = 0x177;
                AnimNext(p);
            }
            break;
        case 10:
            if (!mode) {
                anim = 0x178;
                AnimNext(p);
            }
            break;
        case 11:
            if (mode == 2 && holder->hp < 0x10 && !((short)holder->flags & 0x10)) {
                holder->hp = 0x10;
                p->ammo--;
            }
            if (!mode) {
                anim = 0x179;
                AnimNext(p);
            }
            break;
        case 12:
            if (!p->prev_item) {
                anim = 0x17a;
                AnimNext(p);
                CancelBurn(p);
                if (!(p->ammo & 0xf))
                    QueueSound(p, 0);
                p->ammo--;
                if (p->ammo < 0) {
                    fx = AllocEffect(p->x, p->y);
                    if (fx) {
                        fx->type = 0x34;
                        fx->dir = 0;
                        fx->role = p->owner;
                        fx->flags |= 0x80;
                    }
                    FreeObject(p);
                    p->type = 0;
                }
            } else {
                p->ammo = max_ammo[p->type];
                p->events = 0;
            }
            break;
        case 13:
            if (!mode) {
                anim = 0x17b;
                AnimNext(p);
            }
            break;
        case 14:
            if (!mode) {
                anim = 0x2ea;
                AnimNext(p);
            }
            break;
        case 15:
            if (!mode) {
                anim = 0x2ea;
                AnimNext(p);
            }
            break;
        case 16:
            if (!mode) {
                anim = 0x17c;
                AnimNext(p);
            }
            break;
        case 0x11:
        case 0x12:
        case 0x13:
            if (mode && p->ammo >= 0) {
                p->ammo -= 2;
                if (p->ammo < 0)
                    p->ammo = -1;
            }
            if (!mode) {
                anim = 0x17d;
                AnimNext(p);
            }
            if (!p->recharge) {
                unsigned short m;

                m = max_ammo[p->type];
                if (p->ammo < m) {
                    p->ammo += 3;
                    if (p->ammo > m)
                        p->ammo = m;
                }
            }
            p->recharge = p->recharge + 1 & 3;
            break;
        }
        if (anim != p->shown_frame && anim != 0) {
            p->anim = anim_starts[anim];
            p->shown_frame = anim;
        }
    }
}

int IsRider(p, v)
struct obj *p, *v;
{
    unsigned id;
    struct obj *o;

    if (p->vehicle && (id = v->role) != 0)
        while (id) {
            o = (struct obj *)(objects + id);
            if (o == p)
                return 1;
            id = o->rider;
        }
    return 0;
}

void KillRiders(v)
struct obj *v;
{
    unsigned id;
    struct obj *o;

    for (id = v->role; id; id = o->rider) {
        o = (struct obj *)(objects + id);
        BehLeaveVehicle(o);
        o->attacker = v->attacker;
        o->flags |= 8;
        o->type = 0x14;
    }
}

int EjectRiders(p)
struct obj *p;
{
    unsigned id;
    struct obj *q;

    if (p->type != 5 && p->type != 6) {
        for (id = p->role; id; id = q->rider) {
            q = (struct obj *)(objects + id);
            if (q->leader == 0) {
                if ((long)q->role & 1) {
                    BehLeaveVehicle(q);
                    q->type = 0x1f;
                    q->resume_type = 0x1f;
                    q->target = p->attacker;
                    q->ipa[0].level = q->ipa[0].dose = 0xff;
                    q->ipa[1].level = q->ipa[1].dose = 0xff;
                    q->ipa[2].level = q->ipa[2].dose = 0xff;
                } else if (q->role & 0xCL) {
                    BehLeaveVehicle(q);
                    q->type = 0x20;
                    q->resume_type = 0x20;
                    q->target = p->attacker;
                    q->ipa[0].level = q->ipa[0].dose = 0xff;
                    q->ipa[1].level = q->ipa[1].dose = 0xff;
                    q->ipa[2].level = q->ipa[2].dose = 0xff;
                }
            }
        }
    }
}

int VehicleHit(p)
struct obj *p;
{
    if (!(p->flags & 0x10) && p->events) {
        if (!p->role || p->role != p->attacker) {
            if ((long)*(unsigned short *)&p->events & 8) {
                p->hp -= 10;
                EjectRiders(p);
            } else if ((long)*(unsigned short *)&p->events & 0x10) {
                p->hp -= 0x12c;
                EjectRiders(p);
            } else if ((long)*(unsigned short *)&p->events & 0x80) {
                p->hp -= 0x12c;
                EjectRiders(p);
            } else if ((long)*(unsigned short *)&p->events & 0x40)
                EjectRiders(p);
        }
        p->events &= 0x200;
    }
}

int VehicleBurn(p, wreck_type)
struct obj *p;
char wreck_type;
{
    struct obj *q;
    unsigned id;

    if (p->hp < 0) {
        p->flags |= 0x18;
        p->hp = 5;
        p->type = wreck_type;
        q = AllocEffect(p->x + 1, p->y + 1);
        if (q)
            q->type = 0xd;
    } else {
        if ((id = p->role) != 0 && ((struct obj *)(objects + id))->speed >= 0x20)
            HitArea(p, cursor_x, cursor_y, 0x78, 1);
        p->dir = (p->dir & 0xc0) + 0x20;
        AnimNext(p);
        VehicleHit(p);
    }
}

void VehicleWreck(v, score)
struct obj *v;
long score;
{
    long unused;

    if (--v->hp < 0) {
        v->type++;
        if (v->attacker && (unsigned)((short)&agents[4] - (short)objects) > v->attacker)
            mission_score += score;
    }
    v->flags |= 0x18;
    AnimNext(v);
    KillRiders(v);
}

void UpdateVehicles()
{
    struct obj *p;
    short frame;
    short dir;
    struct obj *carrier;
    short vz_;

    for (p = (struct obj *)vehicles; p < vehicles_end; p = (struct obj *)((char *)p + 0x28)) {
        if (!p->kind)
            continue;
        if (p->route) {
            switch (*(unsigned char *)((long)tile_map + tile_map[p->y >> 8] + (p->x >> 8))) {
            case 0x18:
                dir = 0x20;
                break;
            case 0x19:
                dir = 0xE0;
                break;
            case 0x17:
                dir = 0x60;
                break;
            case 0x16:
                dir = 0xA0;
                break;
            }
            p->dir = dir;
            ((struct vehicle *)p)->road_dir = dir;
            if ((p->route -= frame_time) < 0)
                p->route = 0;
            continue;
        }
        frame = 0;
        if (p->u.item.owner) {
            carrier = (struct obj *)((long)objects + p->u.item.owner);
            cursor_x = carrier->x + p->leader;
            cursor_y = carrier->y + p->rider;
            MoveObject(p, cursor_x, cursor_y);
        } else {
            cursor_x = p->x;
            cursor_y = p->y;
        }
        DTOGGLE(p->x, p->y);
        switch (p->type) {
        case 0:
            break;
        case 13:
        case 14:
            VehicleBurn(p, 15);
            frame = ((p->dir + 0x10) / 32 & 7) + 0x1BE;
            break;
        case 15:
            VehicleWreck(p, 9000L);
            frame = ((p->dir + 0x20) / 64 & 3) + 0x1C6;
            break;
        case 16:
            frame = ((p->dir + 0x20) / 64 & 3) + 0x1CA;
            p->hp = -1;
            break;
        }
        if (frame != p->shown_frame && frame) {
            p->anim = anim_starts[frame];
            p->shown_frame = frame;
        }
    }
}

int HitSides(p, a, b, c, d)
struct obj *p;
short a, b, c, d;
{
    if (a)
        HitArea(p, p->x - 0x340, p->y - 0x140, 0x80, 0x200);
    if (b)
        HitArea(p, p->x - 0x140, p->y + 0x340, 0x80, 0x200);
    if (c)
        HitArea(p, p->x + 0x340, p->y + 0x140, 0x80, 0x200);
    if (d)
        HitArea(p, p->x + 0x140, p->y - 0x340, 0x80, 0x200);
}

int VehicleDamage(p)
struct obj *p;
{
    if (p->events) {
        if ((long)*(unsigned short *)&p->events & 8) {
            p->hp -= 5;
            p->events &= ~8;
        }
        if ((long)*(unsigned short *)&p->events & 1) {
            p->hp -= 0x14;
            p->events &= ~1;
        }
        if ((long)*(unsigned short *)&p->events & 0x10) {
            p->hp -= 0x46;
            p->events &= ~0x10;
        }
        if ((long)*(unsigned short *)&p->events & 0x80) {
            p->hp -= 0x6e;
            p->events &= ~0x80;
        }
        if ((long)*(unsigned short *)&p->events & 0x40)
            p->events &= ~0x40;
    }
}

void CentreInCell(p)
struct obj *p;
{
    p->x = StepToward(p->x, 0x80);
    p->y = StepToward(p->y, 0x80);
}

void UpdateStatics()
{
    short vz_;
    struct obj *p;
    short frame;
    struct obj *o;
    struct obj *q;

    for (p = statics; p < statics_end; p = (struct obj *)((char *)p + 0x1A)) {
        if (!p->kind)
            continue;
        frame = 0;
        switch (p->type) {
        case 0:
            break;
        case 1:
            VehicleDamage(p);
            if (p->hp < 0) {
                p->type++;
                p->hp = 100;
            }
            AnimNext(p);
            frame = ((p->dir + 0x20) / 64 & 1) + 0x26a;
            break;
        case 2:
            if (--p->hp < 0) {
                p->type++;
                mission_score += 0x578;
            }
            AnimNext(p);
            frame = ((p->dir + 0x20) / 64 & 1) + 0x26c;
            break;
        case 3:
            frame = ((p->dir + 0x20) / 64 & 1) + 0x26e;
            break;
        case 4:
            p->anim + p->dir;
            p->dir = 0;
            p->hp = 100;
            p->type++;
            break;
        case 5:
            HitSides(p, 0, 1, 1, 1);
            if (!(p->dir++ & 0x3f))
                p->type++;
            CentreInCell(p);
            frame = 0x410;
            break;
        case 6:
            HitSides(p, 1, 0, 1, 1);
            if (!(p->dir++ & 0x3f))
                p->type++;
            CentreInCell(p);
            frame = 0x411;
            break;
        case 7:
            HitSides(p, 1, 1, 0, 1);
            if (!(p->dir++ & 0x3f))
                p->type++;
            CentreInCell(p);
            frame = 0x412;
            break;
        case 8:
            HitSides(p, 1, 1, 1, 0);
            if (!(p->dir++ & 0x3f))
                p->type = 5;
            CentreInCell(p);
            frame = 0x413;
            break;
        case 9:
            AnimNext(p);
            frame = 0x414;
            break;
        case 12:
            VehicleDamage(p);
            if (p->hp < 0) {
                p->type = 0x10;
                o = AllocEffect(p->x, p->y);
                if (o)
                    o->type = 0x10;
                FreeObject(p);
            } else {
                if (PersonNear(p))
                    p->type = 0xd;
                frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1);
            }
            break;
        case 13:
            if (AnimNext(p))
                p->type = 0xe;
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) + 2;
            break;
        case 14:
            p->flags &= ~2;
            if (!PersonNear(p))
                p->type = 0xf;
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) + 4;
            break;
        case 15:
            if (AnimNext(p)) {
                p->type = 0xc;
                p->hp = 0x28;
            }
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) + 6;
            break;
        case 16:
            AnimNext(p);
            break;
        case 0x26:
            o = (struct obj *)(long)(objects + p->attacker);
            if (p->faction == 0x2c) {
                if (o->type != 0x26)
                    p->type = 0x2a;
            } else if (VehicleNearPos(*(long *)&p->x)) {
                p->type = 0x28;
                while (o != p && o >= statics) {
                    o->type = 0x7f;
                    o = (struct obj *)((char *)objects + (unsigned long)o->attacker);
                }
            } else if (p->dir == 0 || p->dir == 0x80)
                    frame = 0x18b;
                else
                    frame = 0x188;
            break;
        case 0x27:
            if (AnimNext(p)) {
                p->type = 0x28;
                p->flags |= 0x80;
            } else if (p->dir == 0 || p->dir == 0x80)
                    frame = 0x18c;
                else
                    frame = 0x189;
            break;
        case 0x28:
            o = (struct obj *)(long)(objects + p->attacker);
            if (!VehicleNearPos(*(long *)&p->x)) {
                p->type = 0x26;
                p->flags &= ~0x80;
            } else
                while (o != p && o >= statics) {
                    o->type = 0x7f;
                    o = (struct obj *)((char *)objects + (unsigned long)o->attacker);
                }
            break;
        case 0x29:
            if (AnimNext(p)) {
                p->type = 0x26;
                DATOGGLE(p->anim, p->dir);
                p->hp = 0x28;
                if (p->dir == 0 || p->dir == 0x80)
                    frame = 0x18b;
                else
                    frame = 0x188;
            }
            break;
        case 0x2a:
            if (((struct obj *)((char *)objects + (unsigned long)p->attacker))->type == 0x26)
                p->type = 0x26;
            break;
        case 0x2b:
            break;
        }
        p->x + p->y;
        if (frame != p->shown_frame && frame != 0) {
            p->anim = anim_starts[frame];
            p->shown_frame = frame;
        }
    }
    for (p = statics; p < statics_end; p = (struct obj *)((char *)p + 0x1A))
        if (p->type == 0x7f)
            p->type = 0x28;
}
