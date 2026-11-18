#include "syn.h"
#include "mission.h"
#include "game.h"
#include "agent_anim.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "title.h"
#include "attract.h"
#include "equip.h"
#include "hit.h"
#include "maths.h"
#include "move.h"
#include "sound.h"
#include "util.h"

short PathClear(struct obj *p)
{
    unsigned short d;
    unsigned short t;
    short x, y, sx, sy;
    unsigned short n;
    uint32_t dist;

    t = p->target_x - p->x;
    x = p->target_y - p->y;
    d = Angle(t, x);
    dist = DistanceSq(t, x);
    if (dist < 0x400000L)
        n = Sqrt(dist) >> 7;
    else
        n = 16;
    x = p->x;
    y = p->y;
    sx = sin_table[d] >> 1;
    sy = cos_table[d] >> 1;
    t = p->speed * step_mul;
    x += SinScaled(t, d);
    y += CosScaled(t, d);
    if (!CanStandAt(x, y))
        return 0;
    sx -= sx >> 4;
    sy -= sy >> 4;
    for (d = 1; d < n; d++) {
        x += sx;
        y += sy;
        if (!CanStandAt(x, y))
            return 0;
    }
    return 1;
}

short KillUnit(struct obj *p)
{
    struct obj *q;

    CreditKill(p);
    p->speed = 0;
    p->hp = -1;
    p->flags |= 0x18;
    DropAllItems(p);
    p->type = 0x23;
    p->resume_type = 0x23;
    q = AllocEffect(p->x, p->y);
    if (q)
        q->type = 0x10;
}

#define SIGN(e) ((e) < 0 ? -1 : (e) > 0 ? 1 : 0)

short EaseStat(unsigned char *pr, unsigned char *pg, unsigned char *pb, char a, unsigned char pt, unsigned char pmode, short pflag)
{
    unsigned char mode;
    short pc, pa;
    unsigned char t;
    short flag;
    register short s;

    t = pt;
    mode = pmode;
    flag = pflag;

    if (a) {
        *pr = a + 0x80;
        *pb = a;
        return;
    }
    switch (mode) {
    case 0:
        pa = 4;
        pc = 0x14;
        break;
    case 1:
        pa = 8;
        pc = 0x1C;
        break;
    case 2:
        pa = 0x10;
        pc = 0x28;
        break;
    case 3:
        pa = 0x28;
        pc = 0x80;
        break;
    }
    if (t % pc == 0) {
        if (*pb == *pr && *pb == *pg)
            *pb += SIGN(0x80 - *pb);
        else {
            s = SIGN(*pr - *pb);
            if (s < 0 || !flag || (t & 0xF) == 0)
                *pb += s;
        }
    }
    if (t % pa == 0) {
        s = SIGN(*pr - *pg);
        if (s == 0) {
            s = SIGN(*pb - *pr);
            if (s < 0 || !flag || (t & 0xF) == 0) {
                *pg += s;
                *pr += s;
            }
        } else if (s < 0 || !flag || (t & 0xF) == 0)
            *pg += s;
    }
}

void EaseStats(struct obj *p)
{
    short f;
    int32_t unused;

    p->stat_tick++;
    if (p->ipa[0].level < 10)
        p->stat_tick &= 7;
    if (p->hp < 0x10 && p->hp >= 0 && (int32_t)p->role & 2) {
        switch ((p->stats & 0x60L) >> 5) {
        case 1:
            if (!(p->stat_tick & 0x7F))
                p->hp++;
            break;
        case 2:
            if (!(p->stat_tick & 0x3F))
                p->hp++;
            break;
        case 3:
            if (!(p->stat_tick & 0x1F))
                p->hp++;
            break;
        }
    }
    f = p->type != 0x1C ? 0 : 1;
    EaseStat(&p->ipa[0].level, &p->ipa[0].lag, &p->ipa[0].base, p->ipa[0].dose, p->stat_tick, (p->stats & 0x180L) >> 7, f);
    EaseStat(&p->ipa[1].level, &p->ipa[1].lag, &p->ipa[1].base, p->ipa[1].dose, p->stat_tick, (p->stats & 0x600L) >> 9, f);
    EaseStat(&p->ipa[2].level, &p->ipa[2].lag, &p->ipa[2].base, p->ipa[2].dose, p->stat_tick, (p->stats & 0x1800L) >> 11, f);
}

short SteerToTarget(struct obj *p)
{
    short t;

    if (*(int32_t *)&p->target_x == cursor) {
        GoalReached(p);
    } else {
        p->speed = WalkSpeed(p, p->top_speed);
        t = p->speed * step_mul;
        t = MoveCursorToward(t, p->target_x - cursor_x, p->target_y - cursor_y);
        if (t >= 0)
            p->dir = t;
    }
}

short StepBlocked(struct obj *p, unsigned char dir)
{
    short t;

    p->speed = WalkSpeed(p, p->top_speed);
    t = p->speed * step_mul;
    if (CanStandAt(SinScaled(t, dir) + p->x, CosScaled(t, dir) + p->y))
        return 0;
    return 1;
}

short StepBlocked2(struct obj *p, unsigned char dir)
{
    short t;

    p->speed = WalkSpeed(p, p->top_speed);
    t = p->speed * step_mul;
    if (CanStandAt(SinScaled(t, dir) + p->x, CosScaled(t, dir) + p->y))
        return 0;
    return 1;
}

short TryStep(struct obj *p)
{
    if (CanStandAt(cursor_x, cursor_y)) {
        MoveObject((char *)p, cursor_x, cursor_y);
        return 0;
    }
    return 1;
}

short PerceptionMod(struct obj *p, short val)
{
    short d;

    if ((d = p->ipa[2].level - p->ipa[2].base) == 0)
        return 0;
    if (d < 0)
        return d * val / p->ipa[2].base;
    return d * val / (255 - p->ipa[2].base);
}

short StatRange(struct obj *pp, short pv)
{
    struct obj *p = pp;
    short v = pv;
    short d;

    d = p->ipa[2].level - p->ipa[2].base;
    if (d == 0) {
        if (v < 0) v++;
        return v >> 1;
    } else if (d < 0) {
        v += d * v / p->ipa[2].base;
        if (v < 0) v++;
        return v >> 1;
    } else {
        v += d * v / (255 - p->ipa[2].base);
        if (v < 0) v++;
        return v >> 1;
    }
}

short IntelligenceMod(struct obj *p, short val)
{
    short d;

    if ((d = p->ipa[1].level - p->ipa[1].base) == 0)
        return 0;
    if (d < 0)
        return d * val / p->ipa[1].base;
    return d * val / (255 - p->ipa[1].base);
}

short SpeedMod(struct obj *p, short val)
{
    short d;

    if ((d = p->ipa[0].level - p->ipa[0].base) == 0)
        return 0;
    if (d < 0)
        return d * val / p->ipa[0].base;
    return d * val / (255 - p->ipa[0].base);
}

short WalkSpeed(struct obj *p, short val)
{
    int32_t d;

    if (p->role & 0x1002L) {
        d = (int32_t)(((p->stats & 0x18L) >> 3) * 10000 + 1000) - CarriedWeight(p);
        if (d < 0) {
            val = (32 - (abs((short)d) >> 5)) * val / 32;
            if (val < 16)
                val = 16;
        }
        val = SpeedMod(p, val / 4) + (short)(val * 3) / 4; /* Sierra: the call first */
        if (val < 25)
            val = 25;
        if (p->faction == 8 && (p->flags & 4) && p->type == 2) {
            if ((short)p->flags < 0) {
                switch ((unsigned short)((char *)p - (char *)agents)) {
                case 0:
                case 0x58:
                    if (group_mode && val > group_speed)
                        val = group_speed;
                    break;
                case 0xB0:
                case 0x108:
                    if ((two_players ? pad2_group_mode : group_mode) && val > pad2_group_speed)
                        val = pad2_group_speed;
                    break;
                }
            } else
                val += 4;
        }
    } else {
        val = SpeedMod(p, val / 4) + (short)(val * 3) / 4; /* Sierra: the call first */
        if (val < 25)
            val = 25;
    }
    return val;
}

short NearestAgent(unsigned short x, unsigned short y)
{
    unsigned short id;
    uint32_t best, dist;
    struct obj *p;

    id = (uint16_t)((intptr_t)agents - (intptr_t)objects);
    best = -1;
    for (p = agents; p < agents + 4; p++) {
        if (p->hp >= 0) {
            dist = DistanceSq((int32_t)p->x - x, (int32_t)p->y - y);
            if (dist < best) {
                best = dist;
                id = (uint16_t)((intptr_t)p - (intptr_t)objects);
            }
        }
    }
    return id;
}

short GoalReached(struct obj *pp)
{
    short vz_;
    struct obj *p = pp;
    struct obj *q;
    unsigned short i;

    if ((char)p->type == p->resume_type || p->resume_type == 0) {
        if (p->leader) {
            ATOGGLE(p->resume_type, p->faction);
            p->resume_type = 0x1e;
            p->route_start = 0;
            p->route = 0;
        } else if (p->flags & 0x1000) {
            p->resume_type = 0x1d;
        } else if (p->route_start) {
            p->resume_type = 1;
        } else if (p->hp >= 0) {
            switch (*(unsigned char *)&p->faction) {
            case 8:
                p->resume_type = 0;
                break;
            case 4:
                DTOGGLE(p->x, p->y);
                i = p->items;
                while (i) {
                    q = (struct obj *)objects;
                    q = (struct obj *)((char *)q + (uint32_t)i);
                    if (q->hp >= 0) {
                        p->route = p->route_start = (short)route_list - (short)objects;
                        p->resume_type = 1;
                        break;
                    }
                    i = q->role;
                }
                if (i)
                    break;
            default:
                p->flags |= 0x1000;
                p->resume_type = 0x1d;
            }
        }
    }
    p->type = p->resume_type;
}

short CanPersuade(struct obj *ppersuader, struct obj *ptarget)
{
    unsigned short n;
    unsigned short team;
    struct obj *o;
    struct obj *target;
    struct obj *persuader;
    int32_t u1, u2;
    short vz_;
    intptr_t q;
    struct obj *o2;

    persuader = ppersuader;
    target = ptarget;
    n = 0;
    if (target < agents + 4)
        return 0;
    team = persuader->faction == 8 ? 0 : persuader - agents;
    if (target->hp < 0)
        return 0;
    DTOGGLE(target->x, persuader->x);
    if (DTOGGLE(target->x, persuader->x), target->leader && ((int32_t)(short)UB(((o2 = (struct obj *)q, 1) * 0 + (q = (intptr_t)objects + target->leader, o2 = (struct obj *)q)), 0x19) == 8 ? 0L : (DTOGGLE(target->x, persuader->x), o2 = (struct obj *)((intptr_t)objects + target->leader), DATOGGLE(target->x, persuader->x), o2 - agents)) == (persuader->faction == 8 ? 0L : persuader - agents)
        || (target->faction == 8 ? 0L : target - agents) == (persuader->faction == 8 ? 0L : persuader - agents))
        return 0;
    target->x + target->y;
    if ((int32_t)target->role & 2) {
        for (o = agents; o < agents_end; o++) {
            if (o->flags & 0x10)
                continue;
            DTOGGLE(target->x, persuader->x);
            if (!o->leader)
                continue;

            if ((o->x + o->y, (((struct obj *)((char *)objects + (int32_t)(uint32_t)o->leader))->faction == 8 ? 0L : (DTOGGLE(target->x, persuader->x), q = (intptr_t)((struct obj *)(objects + o->leader)), o->x + o->y, (struct obj *)q - agents)) != team))
                continue;
            if ((int32_t)o->role & 2)
                n += 5;
            else if ((int32_t)o->role & 4)
                n += 4;
            else if ((int32_t)o->role & 8)
                n += 3;
            else if ((int32_t)o->role & 0x10)
                n += 2;
            else if ((int32_t)o->role & 1)
                n += 1;
        }
        if (n >= persuade_agent[(short)((persuader->stats & 0x600L) >> 9)])
            return 1;
    } else {
    if ((int32_t)target->role & 1)
        return 1;
    for (o = agents; o < agents_end; o++) {
        if (!o->leader)
            continue;
        if ((DTOGGLE(o->x, o->y), ((((struct obj *)((intptr_t)objects + (int32_t)(uint32_t)o->leader)))->faction == 8 ? 0L : (DTOGGLE(target->x, persuader->x), ((struct obj *)((intptr_t)objects + (int32_t)(uint32_t)o->leader)) - agents)) != team))
            continue;
        if (o->flags & 0x10)
            continue;
        if ((int32_t)o->role & 2)
            n += 5;
        else if ((int32_t)o->role & 4)
            n += 2;
        else if ((int32_t)o->role & 8)
            n += 2;
        else if ((int32_t)o->role & 0x10)
            n += 1;
        else if ((int32_t)o->role & 1)
            n += 1;
    }
    if ((int32_t)target->role & 0x10 && (n > 0 || (persuader->stats & 0x600L) >> 9))
        return 1;
    if ((int32_t)target->role & 8 && n >= persuade_guard[(short)((persuader->stats & 0x600L) >> 9)])
        return 1;
    if ((int32_t)target->role & 4 && n >= persuade_enforcer[(short)((persuader->stats & 0x600L) >> 9)])
        return 1;
    }
    return 0;
}

short NextBehaviour(struct obj *p)
{
    short e;
    short vz_;

    if (p->events) {
        e = p->events;
        p->events = 0;
        if (e & 0x80) {
            p->flags |= 8;
            return 0x15;
        }
        if (e & 8) {
            p->flags |= 8;
            return 0x14;
        }
        if (e & 0x40) {
            p->flags |= 8;
            return 0x12;
        }
        if (e & 1) {
            if (p->type == 0x13 || p->type == 0x16)
                return p->type;
            p->flags |= 8;
            return 0x13;
        }
        if (e & 0x10) {
            p->flags |= 8;
            return 0x11;
        }
        if (e & 0x400) {
            if (CanPersuade((struct obj *)((intptr_t)objects + p->attacker), p)) {
                LTOGGLE(p->attacker);
                if (follower_count >= 0x10 && (short)p->role >= 0)
                    ;
                else {
                    if ((short)p->role >= 0)
                        follower_count++;
                    p->flags |= 8;
                    p->leader = p->attacker;
                    p->resume_type = 0x1e;
                    p->route_start = 0;
                    p->route = 0;
                    EventStub(14, p);
                    QueueSound(p, 8);
                    return 0x2c;
                }
            }
        }
    }
    return p->type;
}

short TurnToFreeSide(struct obj *p, short v)
{
    short a;
    unsigned short i;
    short vz_;

    a = (p->dir & 0xFFC0) - 0x20;
    i = 0;
    do {
        if (StepBlocked(p, a))
            break;
        a += 0x40;
        i++;
    } while (i < 4);
    *(int32_t *)&p->avoid_x = *(int32_t *)&p->target_x;
    p->avoid_tries = 8;
    p->u.avoid_dist = DistanceSq(p->target_x - p->x, p->target_y - p->y);
    p->avoid_dir = a;
    p->count = v;
    DTOGGLE(p->x, p->y);
    DTOGGLE(p->x, p->y);
    if (a - (short)(unsigned short)p->dir < 0) {
        p->dir = a + 0x40;
        p->type = 0xe;
    } else {
        p->dir = a - 0x40;
        p->type = 0xf;
    }
}

short ProbeStepCell(struct obj *p, short step)
{
    unsigned short dir;
    short y, a, b, x, n;

    dir = p->dir + step;
    a = 0x7f;
    b = 0x59;
    n = 4;
    do {
        x = p->x;
        y = p->y;
        switch ((int32_t)dir >> 5) {
        case 0:
            y += a;
            break;
        case 1:
            x += b;
            y += b;
            break;
        case 2:
            x += a;
            break;
        case 3:
            x += b;
            y -= b;
            break;
        case 4:
            y -= a;
            break;
        case 5:
            x -= b;
            y -= b;
            break;
        case 6:
            x -= a;
            break;
        case 7:
            x -= b;
            y += b;
            break;
        default:
            x += SinScaled(a, (unsigned char)dir);
            y += CosScaled(a, (unsigned char)dir);
        }
        if (CanStandAt(x, y)) {
            p->x = x;
            p->y = y;
            break;
        }
        dir -= step;
    } while (--n);
    p->dir = dir;
}

short ProbeStep(struct obj *p, short step)
{
    unsigned short dir;
    short y;
    unsigned short a, b;
    short x, n;

    dir = p->dir + step;
    a = p->speed * step_mul;
    b = (a * 0xb5L) >> 8;
    n = 4;
    do {
        x = p->x;
        y = p->y;
        switch ((int32_t)dir >> 5) {
        case 0:
            y += a;
            break;
        case 1:
            x += b;
            y += b;
            break;
        case 2:
            x += a;
            break;
        case 3:
            x += b;
            y -= b;
            break;
        case 4:
            y -= a;
            break;
        case 5:
            x -= b;
            y -= b;
            break;
        case 6:
            x -= a;
            break;
        case 7:
            x -= b;
            y += b;
            break;
        default:
            x += SinScaled(a, (unsigned char)dir);
            y += CosScaled(a, (unsigned char)dir);
        }
        if (CanStandAt(x, y)) {
            p->x = x;
            p->y = y;
            break;
        }
        dir -= step;
    } while (--n);
    p->dir = dir;
}

void AvoidObstacle(struct obj *p, short n)
{
    int32_t i, j;
    int32_t rdist;
    unsigned char d, d2;
    uint32_t t;
    int32_t ridx, ldist, lidx;
    int32_t dist;
    struct obj l, r;
    short s;

    rdist = 0;
    ridx = 0;
    ldist = 0;
    lidx = 0;
    *(struct pt *)&p->avoid_x = *(struct pt *)&p->target_x;
    dist = DistanceSq(p->target_x - p->x, p->target_y - p->y);
    if (avoid_used == 0 || p->faction == 8) {
        avoid_used = 1;
        d2 = d = (p->dir & 0xC0) - 0x20;
        for (i = 0; i < 4; i++) {
            if (StepBlocked2(p, d))
                break;
            d += 0x40;
        }
        for (i = 0; i < 4; i++) {
            { int32_t vz_; vz_ = dist; }
            if (StepBlocked(p, d2))
                break;
            d2 += 0x40;
        }
        if (i < 4) {
            p->avoid_tries = 8;
            p->u.avoid_dist = dist;
            p->avoid_dir = d2;
            p->count = n;
            MemCopy(p, &l, 0x58L);
            l.dir = d - 0x40;
            l.avoid_dir = d - 0x40;
            l.u.avoid_dist = DistanceSq(l.target_x - l.x, l.target_y - l.y);
            MemCopy(p, &r, 0x58L);
            r.dir = d + 0x40;
            r.avoid_dir = d + 0x40;
            r.u.avoid_dist = DistanceSq(r.target_x - r.x, r.target_y - r.y);
            p->type = j = 0;
            for (j = 0; j < 32; j++) {
                if (j)
                    ProbeStepCell(&r, -0x40);
                else
                    ProbeStep(&r, -0x40);
                if (HIBYTE(p->target_x) == HIBYTE(r.x) && HIBYTE(p->target_y) == HIBYTE(r.y)) {
                    p->dir = p->avoid_dir + 0x40;
                    p->type = 0xe;
                    break;
                }
                t = DistanceSq(r.target_x - r.x, r.target_y - r.y);
                if (t < r.u.avoid_dist) {
                    r.u.avoid_dist = t;
                    rdist = t;
                    ridx = j;
                }
                if (j)
                    ProbeStepCell(&l, 0x40);
                else
                    ProbeStep(&l, 0x40);
                if (HIBYTE(p->target_x) == HIBYTE(l.x) && HIBYTE(p->target_y) == HIBYTE(l.y)) {
                    p->dir = p->avoid_dir - 0x40;
                    p->type = 0xf;
                    break;
                }
                t = DistanceSq(l.target_x - l.x, l.target_y - l.y);
                if (t < l.u.avoid_dist) {
                    l.u.avoid_dist = t;
                    ldist = t;
                    lidx = j;
                }
            }
            if (lidx == 0) {
                p->dir = p->avoid_dir + 0x40;
                p->type = 0xe;
            } else if (ridx == 0) {
                p->dir = p->avoid_dir - 0x40;
                p->type = 0xf;
            } else if (lidx > ridx) {
                if (ldist >= rdist) {
                    p->dir = p->avoid_dir + 0x40;
                    p->type = 0xe;
                } else if ((i = (lidx - ridx) << 7) < rdist - ldist) {
                    p->dir = p->avoid_dir - 0x40;
                    p->type = 0xf;
                } else {
                    p->dir = p->avoid_dir + 0x40;
                    p->type = 0xe;
                }
            } else {
                if (rdist >= ldist) {
                    p->dir = p->avoid_dir - 0x40;
                    p->type = 0xf;
                } else if ((i = (ridx - lidx) << 7) < ldist - rdist) {
                    p->dir = p->avoid_dir + 0x40;
                    p->type = 0xe;
                } else {
                    p->dir = p->avoid_dir - 0x40;
                    p->type = 0xf;
                }
            }
        } else {
            d += 0x20;
            for (i = 0; i < 4; i++) {
                if (StepBlocked(p, d))
                    break;
                d += 0x40;
            }
            d += (Random(2) * 2 - 1) * 32;
            cursor_x = p->x;
            cursor_y = p->y;
            p->dir = d;
            s = MoveCursorFast(p->speed * 2, p->dir);
            if (s >= 0)
                p->dir = s;
            TryStep(p);
        }
    } else
        TurnToFreeSide(p, n);
}

short TryTurn(struct obj *p, short step)
{
    int32_t unused;
    unsigned short dir;
    short y;
    unsigned short sp;
    unsigned short dg;
    short x;
    short i;

    dir = step * 3 + p->dir;
    sp = p->speed * step_mul;
    dg = sp * 0xB5L >> 8;
    i = 8;
    do {
        x = p->x;
        y = p->y;
        switch ((int32_t)dir >> 5) {
        case 0:
            y += sp;
            break;
        case 1:
            x += dg;
            y += dg;
            break;
        case 2:
            x += sp;
            break;
        case 3:
            x += dg;
            y -= dg;
            break;
        case 4:
            y -= sp;
            break;
        case 5:
            x -= dg;
            y -= dg;
            break;
        case 6:
            x -= sp;
            break;
        case 7:
            x -= dg;
            y += dg;
            break;
        default:
            x += SinScaled(sp, (unsigned char)dir);
            y += CosScaled(sp, (unsigned char)dir);
        }
        if (CanStandAt(x, y)) {
            cursor_x = x;
            cursor_y = y;
            if (!CursorOffMap()) {
                MoveObject(p, cursor_x, cursor_y);
                break;
            }
            return 0;
        }
        dir -= step;
    } while (--i);
    if ((int32_t)p->role & 2) {
        if (abs(p->target_x - p->avoid_x) < 0x400)
            if (abs(p->target_y - p->avoid_y) < 0x400)
                p->count++;
    }
    if (--p->count == 0 || !p->avoid_tries)
        return 0;
    if (p->dir != dir) {
        p->dir = dir;
        p->avoid_tries--;
    } else
        p->avoid_tries = 8;
    return 1;
}

struct obj *CanSee(struct obj *pfrom, struct obj *pto, short prange)
{
    struct obj *from = pfrom;
    struct obj *q;
    struct obj *to = pto;
    unsigned short i;
    short range = prange;

    if (to->type == 0x17)
        return 0;
    i = to->vehicle;
    if (i) {
        while (i) {
            q = (struct obj *)(objects + i);
            if (q->kind == 2)
                break;
            i = q->vehicle;
        }
        if (VehicleSight(from, q, range) == q)
            return to;
        return 0;
    }
    return LineOfSight(from, to, range);
}

struct obj *LineOfSight(struct obj *from, struct obj *to, unsigned short range)
{
    short x, y, i;
    unsigned char dir;
    struct obj *q;

    if ((int32_t)from->role & 2) {
        if ((from->faction == 8 ? 0L : from - agents) == (to->faction == 8 ? 0L : to - agents))
            return 0;
    }
    if (to->type == 0x17)
        return 0;
    if ((short)Distance(to->x - from->x, to->y - from->y) >= range)
        return 0;
    range >>= 7;
    if (range < 1)
        return 0;
    x = from->x;
    y = from->y;
    dir = Angle(to->x - x, to->y - y);
    for (i = 0; i < range; i++) {
        if (tile_blocks[TILE_AT(y >> 8, (x >> 8))] > 0)
            return 0;
        q = FindAt(from, x, y);
        if (q) {
            if (q->kind == 1) {
                if (to == q)
                    return q;
                if (from != q)
                    return q;
            } else
                return 0;
        }
        x += sin_table[dir] >> 1;
        y += cos_table[dir] >> 1;
    }
    return 0;
}

struct obj *VehicleSight(struct obj *from, struct obj *to, unsigned short range)
{
    short x, y, i;
    unsigned char dir;
    struct obj *q;
    int32_t u1, u2;

    if (to->route)
        return 0;
    if ((short)Distance(to->x - from->x, to->y - from->y) >= range)
        return 0;
    range >>= 7;
    if (range < 1)
        return 0;
    x = from->x;
    y = from->y;
    dir = Angle(to->x - x, to->y - y);
    for (i = 0; i < range; i++) {
        if (tile_blocks[TILE_AT(y >> 8, (x >> 8))] > 0)
            return 0;
        q = FindAt(from, x, y);
        if (q && q == to)
            return to;
        x += sin_table[dir] >> 1;
        y += cos_table[dir] >> 1;
    }
    return 0;
}

short TerrainReaction(struct obj *p)
{
    unsigned char dir;

    switch (p->type) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
    case 22: case 23: case 24: case 25: case 26: case 27:
    case 29: case 31: case 32: case 35: case 46:
        switch (TILE_AT(p->y >> 8, (p->x >> 8))) {
        case 18:
            if (!(p->flags & 0x80)) {
                p->flags |= 0x18;
                p->type = 0x21;
                p->hp = -1;
            }
            break;
        case 11: case 12: case 13: case 14: case 15: case 16:
        case 22: case 23: case 24: case 25:
            if (!p->vehicle && p->flags >= 0 && !(p->flags & 0x18) && p->type != 0x27) {
                if (TileCrossed(p->x, p->y)) {
                    dir = 0;
if ((p->x & 0xFF) < 0x80) {
if (!TileWalkable(p->x - 0x100, p->y))
 dir = 0xC0;
 else if (!TileWalkable(p->x + 0x100, p->y))
 dir = 0x40;
} else {
if (!TileWalkable(p->x + 0x100, p->y))
 dir = 0x40;
 else if (!TileWalkable(p->x - 0x100, p->y))
 dir = 0xC0;
}
if (dir == 0) {
if ((p->y & 0xFF) < 0x80) {
if (!TileWalkable(p->x, p->y - 0x100))
 dir = 0x80;
 else if (!TileWalkable(p->x, p->y + 0x100))
 dir = 0;
} else {
if (!TileWalkable(p->x, p->y + 0x100))
 dir = 0;
 else if (!TileWalkable(p->x, p->y - 0x100))
 dir = 0x80;
}
}
                    p->type = 0x27;
                    p->hit_dir = p->dir;
                    p->dir = dir;
                }
            }
            break;
        }
        break;
    }
}

short CreditKill(struct obj *p)
{
    short vz_;
    struct obj *o;

    if (p->attacker) {
        o = (struct obj *)((intptr_t)objects + p->attacker);
        DTOGGLE(p->attacker, p->role);
        if (o < agents + 4) {
            if ((int32_t)p->role & 1)
                civilian_kills++;
            else if ((int32_t)p->role & 2) {
                if (p < agents + 4)
                    friendly_kills++;
                else
                    enemy_kills++;
            } else if ((int32_t)p->role & 0x10)
                other_kills++;
            else if ((int32_t)p->role & 4)
                enforcer_kills++;
            else if ((int32_t)p->role & 8)
                guard_kills++;
        }
        if (((int32_t)o->role & 1) || ((int32_t)o->role & 2) || ((int32_t)o->role & 0x10)) {
            if (((int32_t)p->role & 4) && !((int32_t)o->role & 4))
                o->role |= 0x200;
            else
                o->role |= 0x40;
        }
    }
}

struct obj *FindEnemyInSight(struct obj *from, short range, short skill)
{
    struct obj *q;
    char faction;

    if (skill > 0) {
        faction = from->faction;
        for (q = agents; q < agents_end; q++) {
            if (q->faction != faction && q->kind == 1 && (q->held || ((int32_t)q->role & 2)) && !(q->flags & 0x98) && !q->leader) {
                if (LineOfSight(from, q, range) == q)
                    return q;
            }
        }
    }
    return 0;
}

void RunReactions(void)
{
    short vz_;
    unsigned short cnt, n;
    struct obj *p;
    struct obj *q;
    struct sel *t;
    struct obj *o;
    uint32_t d;
    int32_t r;
    int32_t unused;

    cnt = 0;
    n = 0;
    if (reaction_timer > 0)
        reaction_timer--;
    sel_list[sel_count].id = 0;
    while (cnt < 8 && n < 0x80 && sel_count) {
        n++;
        p = agents + reaction_cursor;
        if (p->kind == 1 && !(p->role & 0x30L) && !p->vehicle && !(p->flags & 0x98) && !p->leader) {
            switch (p->type) {
            case 0xe:
            case 0xf:
                if (!((int32_t)p->role & 2))
                    break;
            case 0: case 2: case 3: case 4: case 5: case 0xc: case 0x10: case 0x1d:
            case 0x28: case 0x29: case 0x2d: case 0x2e:
                if ((int32_t)p->role & 2 && (short)p->flags >= 0) {
                    if (IntelligenceMod(p, 100) <= 0)
                        break;
                    for (t = sel_list; t->id; t++) {
                        DTOGGLE(p->x, p->y);
                        DTOGGLE(t->flags, t->id);
                        o = (struct obj *)((intptr_t)objects + *(unsigned short *)&t->id);
                        DTOGGLE(p->x, p->y);
                        if ((int32_t)*(unsigned short *)&t->flags & 0x80) {
                            p->target = t->id;
                            sel_list[sel_count].id + sel_list[sel_count].id;
                            p->type = 0x1f;
                            break;
                        }
                        if (o->leader)
                            continue;
                        d = (unsigned short)Distance(o->x - p->x, o->y - p->y);
                        p->x + p->y;
                        if (d >= 0xe00 || o == p || !(t->flags & 0x11L))
                            continue;
                        if ((p->faction == 8 ? 0 : p - agents) == ((int32_t)(short)*(unsigned char *)&o->faction == 8 ? 0 : (intptr_t)((char *)o - (intptr_t)agents) / 0x58))
                            continue;
                        p->x + p->y;
                        q = (struct obj *)((intptr_t)objects + p->held);
                        if (q < (struct obj *)items)
                            p->held = PickWeapon(p, (short)d);
                        else if (q->hp < 0)
                            p->held = PickWeapon(p, (short)d);
                        if (!p->held)
                            p->held = PickWeapon(p, (short)d);
                        DTOGGLE(p->x, p->y);
                        if (!p->held)
                            continue;
                        q = (struct obj *)((intptr_t)objects + p->held);
                        DTOGGLE(p->x, p->y);
                        q->x + q->y;
                        r = (short)PerceptionMod(p, weapon_range[q->type]);
                        if (r <= d)
                            continue;
                        if (LineOfSight(p, o, (short)r) == o) {
                            p->reaction = 0;
                            p->count = 3;
                            if (!p->vehicle)
                                p->dir = Angle(o->x - p->x, o->y - p->y);
                            p->type = 0x1c;
                        } else if (!p->items) {
                            q->hp + q->type;
                            p->target = t->id;
                            p->type = 0x1f;
                        }
                    }
                } else if ((int32_t)p->role & 4) {
                    EaseStats(p);
                    p->x + p->y;
                    for (t = sel_list; t->id; t++) {
                        o = (struct obj *)(intptr_t)(objects + *(unsigned short *)&t->id);
                        DTOGGLE(p->x, p->y);
                        if ((int32_t)*(unsigned short *)&t->flags & 0x80) {
                            p->target = t->id;
                            p->type = 0x1f;
                            break;
                        }
                        d = DistanceSq(o->x - p->x, o->y - p->y);
                        if (d >= 0x640000 || o == p || (t->flags & 0x11L) != 0x11)
                            continue;
                        if (Square(StatRange(p, 0xa00)) < d)
                            continue;
                        if (p->held = PickWeapon(p, p->reaction = 0)) {
                            p->target = t->id;
                            p->timer = (30 - SpeedMod(p, 0x1e)) * 10;
                            p->count = SpeedMod(p, 0x32);
                            p->type = 0x22;
                            if (!reaction_timer) {
                                EventStub(0x1c, p);
                                reaction_timer = 0xc8;
                            }
                        } else {
                            p->target = t->id;
                            p->type = 0x1f;
                        }
                    }
                } else if ((int32_t)p->role & 1) {
                    EaseStats(p);
                    for (t = sel_list; t->id; t++) {
                        o = (struct obj *)(intptr_t)(objects + *(unsigned short *)&t->id);
                        DTOGGLE(p->x, p->y);
                        if ((int32_t)*(unsigned short *)&t->flags & 0x80) {
                            p->target = t->id;
                            p->type = 0x1f;
                            break;
                        }
                        if (DistanceSq(o->x - p->x, o->y - p->y) < Square(StatRange(p, 0xa00)) && o != p && (int32_t)*(unsigned short *)&t->flags & 1) {
                            p->target = t->id;
                            p->type = 0x1f;
                            break;
                        }
                    }
                } else if ((int32_t)p->role & 8) {
                    EaseStats(p);
                    for (t = sel_list; t->id; t++) {
                        o = (struct obj *)(intptr_t)(objects + *(unsigned short *)&t->id);
                        DTOGGLE(p->x, p->y);
                        if ((int32_t)*(unsigned short *)&t->flags & 0x80) {
                            p->target = t->id;
                            p->type = 0x1f;
                            break;
                        }
                        d = DistanceSq(o->x - p->x, o->y - p->y);
                        if (d >= 0x400000 || o == p || !((int32_t)*(unsigned short *)&t->flags & 0x10))
                            continue;
                        if (Square(StatRange(p, 0x800)) < d)
                            continue;
                        if (p->held = PickWeapon(p, p->reaction = 0)) {
                            p->target = t->id;
                            p->timer = (30 - SpeedMod(p, 0x1e)) * 10;
                            p->count = SpeedMod(p, 0x32);
                            p->type = 0x22;
                        } else {
                            p->target = t->id;
                            p->type = 0x1f;
                        }
                    }
                }
                break;
            case 0x1:
            case 0x6:
            case 0x7:
            case 0x8:
            case 0x9:
            case 0xa:
            case 0xb:
            case 0xd:
            case 0x11:
            case 0x12:
            case 0x13:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x17:
            case 0x18:
            case 0x19:
            case 0x1a:
            case 0x1b:
            case 0x1c:
            case 0x1e:
            case 0x1f:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x25:
            case 0x26:
            case 0x27:
            case 0x2a:
            case 0x2b:
            case 0x2c:
                break;
            }
            cnt++;
        }
        reaction_cursor = reaction_cursor + 1 & 0x7f;
    }
    sel_count = 0;
}

short QueueReaction(struct obj *p)
{
    if (!(p->flags & 0x10) && sel_count < 0x80 && (p->role & 0xeL) && p->leader == 0) {
        sel_list[sel_count].flags = 0;
        if (TargetRaisesAlert(p)) {
            sel_list[sel_count].flags |= 1;
            if (p->reaction)
                sel_list[sel_count].flags |= 8;
        }
        if ((int32_t)p->role & 0x1000)
            sel_list[sel_count].flags |= 0x20;
        else if ((int32_t)p->role & 2)
            sel_list[sel_count].flags |= 0x10;
        if (sel_list[sel_count].flags) {
            sel_list[sel_count].id = (short)p - (short)objects;
            sel_count++;
        }
    }
}

short AimAt(struct obj *p, short x, short y)
{
    struct obj *o;
    short min_ammo;
    short vz_;
    short dx, dy; int32_t u1, u2;

    if (p->held) {
        o = (struct obj *)((intptr_t)objects + p->held);
        LTOGGLE(p->held);
        if (p->role & 0x100CL && !p->leader) {
            min_ammo = (max_ammo[o->type] + 1L) / 2;
            if (o->hp < min_ammo)
                o->hp = min_ammo;
        }
        if (o->hp >= 0) {
            dx = x - p->x;
            dy = y - p->y;
            if (!p->vehicle)
                p->dir = Angle(dx, dy);
            p->type = 0x2B;
            p->flags |= 8;
            RememberTargetReply(p);
            PickAgentFrame(p);
        }
    }
}

void BehIdle(struct obj *p)
{
    p->speed = 0;
    p->flags &= ~8;
    AnimNext(p);
    p->type = NextBehaviour(p);
    if (p->hp < 0) {
        p->flags |= 0x18;
        p->type = 0x18;
    }
}

void BehWalkRoute(struct obj *p)
{
    struct route_node *c;
    unsigned short id;
    short vz_;

    p->speed = 0;
    if (p->route && !p->leader) {
        c = (struct route_node *)((intptr_t)objects + *(unsigned short *)&p->route);
        DTOGGLE(p->x, p->y);
        switch (c->op) {
        case 1:
            p->type = 3;
            p->resume_type = 3;
            p->target_x = (c->x << 7) + 0x40;
            p->target_y = (c->y << 7) + 0x40;
            if ((uint16_t)(p->target_x - 0x70) > 0x5F20) {
                if (p->target_x < 0x70)
                    p->target_x = 0x70;
                else
                    p->target_x = 0x5F90;
            }
            if ((uint16_t)(p->target_y - 0x70) > 0x5F20) {
                if (p->target_y < 0x70)
                    p->target_y = 0x70;
                else
                    p->target_y = 0x5F90;
            }
            break;
        case 2:
            if (p->vehicle)
                break;
            p->type = 5;
            p->resume_type = 6;
            p->timer = c->arg;
            break;
        case 3:
            p->type = 7;
            p->resume_type = 7;
            break;
        case 4:
            p->type = 0xC;
            p->resume_type = 0xC;
            p->timer = c->arg;
            break;
        case 5:
            p->type = 0xD;
            p->resume_type = 0xD;
            p->timer = c->arg;
            break;
        case 6:
            p->type = 5;
            p->resume_type = 5;
            p->timer = c->arg;
            break;
        case 7:
            p->type = 0;
            p->resume_type = 0;
            ((short (*)())MissionFailed)();
            break;
        case 10:
            p->type = 0;
            p->resume_type = 0;
            MissionComplete();
            break;
        case 8:
            p->type = 0x28;
            p->resume_type = 0x28;
            p->target_x = (c->x << 7) + 0x40;
            p->target_y = (c->y << 7) + 0x40;
            if ((uint16_t)(p->target_x - 0x70) > 0x5F20) {
                if (p->target_x < 0x70)
                    p->target_x = 0x70;
                else
                    p->target_x = 0x5F90;
            }
            if ((uint16_t)(p->target_y - 0x70) > 0x5F20) {
                if (p->target_y < 0x70)
                    p->target_y = 0x70;
                else
                    p->target_y = 0x5F90;
            }
            break;
        case 9:
            p->route = 0;
            if (p->vehicle)
                p->type = 7;
            else
                p->type = 0x1D;
            p->resume_type = 0x1D;
            break;
        case 11:
            if (!(id = c->arg))
                id = NearestAgent(p->x, p->y);
            p->target = id;
            p->type = 0x20;
            if (((struct obj *)(objects + id))->hp < 0)
                break;
            return;
        case 12:
            p->type = 0x2D;
            p->resume_type = 0x2D;
            p->timer = c->arg;
            break;
        case 13:
            if (p->vehicle)
                p->type = 7;
            else
                p->type = 0x2E;
            p->resume_type = 0x2E;
            p->timer = c->arg;
            break;
        }
        if (!c->next) {
            if (p->hp >= 0) {
                if (p->faction == 4)
                    p->route = (short)route_list - (short)objects;
                else
                    p->route = p->route_start;
            }
        } else
            p->route = c->next;
    }
}

void BehWalk(struct obj *p)
{
    struct obj *o;
    unsigned short id;
    short vz_;

    if ((uint16_t)(p->target_x - 0x70) > 0x5F20) {
        if (p->target_x < 0x70)
            p->target_x = 0x70;
        else
            p->target_x = 0x5F90;
    }
    if ((uint16_t)(p->target_y - 0x70) > 0x5F20) {
        if (p->target_y < 0x70)
            p->target_y = 0x70;
        else
            p->target_y = 0x5F90;
    }
    if (id = p->vehicle) {
    while (id) {
        DTOGGLE(p->x, p->y);
        o = (struct obj *)objects;
        o = (struct obj *)((char *)o + (uint32_t)id);
        if (o->kind == 2)
            break;
    }
        if (id) {
        DriveVehicle(p, o);
        MoveObject(p, cursor_x, cursor_y);
        return;
        }
    }
    SteerToTarget(p);
    if (TryStep(p)) {
        if ((short)p->flags >= 0) {
            if (p->faction == 8) {
                if ((uint16_t)(p->target_x - p->x + 0x100) < 0x200 && (uint16_t)(p->target_y - p->y + 0x100) < 0x200)
                    p->type = 0;
                else
                    AvoidObstacle(p, DistanceSq(p->target_x - cursor_x, p->target_y - cursor_y) < 0x400000 ? 15 : 100);
            } else
                AvoidObstacle(p, 500);
        } else
            p->type = 0;
    }
    p->type = NextBehaviour(p);
    AnimStep(p);
}

void Follower(struct obj *p)
{
    struct obj *o;
    unsigned short id;
    short vz_;

    o = (struct obj *)((intptr_t)objects + p->timer);
    DATOGGLE(p->x, p->y);
    if (o->flags & 0x10) {
        p->resume_type = p->type;
        GoalReached(p);
        return;
    }
    if (p->leader && p->resume_type == 6 && !((struct obj *)(objects + p->leader))->vehicle) {
        p->resume_type = p->type;
        GoalReached(p);
        return;
    }
    *(int32_t *)&p->target_x = *(int32_t *)&o->x;
    DTOGGLE(p->x, p->y);
    if (o->kind == 2 && (uint16_t)Distance(p->target_x - cursor_x, p->target_y - cursor_y) < 0x80) {
        GoalReached(p);
        return;
    }
    if (id = p->vehicle) {
    while (id) {
        DTOGGLE(p->x, p->y);
        o = (struct obj *)objects;
        o = (struct obj *)((char *)o + (uint32_t)id);
        if (o->kind == 2)
            break;
    }
        if (id) {
        DriveVehicle(p, o);
        MoveObject(p, cursor_x, cursor_y);
        return;
        }
    }
    SteerToTarget(p);
    if (TryStep(p))
        AvoidObstacle(p, p->faction == 8 ? 20 : 500);
    p->type = NextBehaviour(p);
    AnimStep(p);
}

void Boarding(struct obj *p)
{
    struct obj *car;
    struct obj *o;
    unsigned short id;
    int32_t unused;
    int32_t pad;
    struct draw_slot *w;

    p->speed = 0;
    if (p->leader) {
        o = (struct obj *)((intptr_t)objects + p->leader);
        if (!o->vehicle) {
            p->resume_type = p->type;
            GoalReached(p);
            goto out;
        }
    }
    if (p->vehicle)
        goto fail;
    car = (struct obj *)(objects + p->timer);
    if (car->route)
        return;
    if ((uint16_t)Distance(car->x - p->x, car->y - p->y) >= 0x80) {
        p->type = 5;
        p->resume_type = 6;
        return;
    }
    if (car->flags & 0x10)
        goto fail;
    p->events = 0;
    if (id = car->role) {
        while (id) {
            o = (struct obj *)(objects + id);
            id = o->rider;
        }
        p->vehicle = (intptr_t)o - (intptr_t)objects;
        o->rider = (intptr_t)p - (intptr_t)objects;
        p->rider = 0;
        p->type = 8;
        p->flags |= 8;
    } else {
        p->vehicle = (intptr_t)car - (intptr_t)objects;
        p->rider = 0;
        car->role = (intptr_t)p - (intptr_t)objects;
        p->rider = 0;
        if (car->type == 9 || car->type == 10) {
            p->type = 8;
            p->flags |= 8;
        } else {
            p->top_speed = ((struct vehicle *)car)->top_speed;
            GoalReached(p);
        }
    }
    p->flags |= 0x80;
    p->speed = 0;
    MoveObject(p, car->x, car->y);
    if (p->faction == 8) {
        unused = (uintptr_t)p;
        id = unused - (intptr_t)objects;
        w = &agent_draw[id / 0x58];
        *(int32_t *)((char *)&w->pos + draw_buf_ofs) = *(int32_t *)&p->x;
    }
    return;
fail:
    p->resume_type = p->type;
    GoalReached(p);
out:;
}

void BehLeaveVehicle(struct obj *p)
{
    struct obj *o;
    struct obj *l;
    short vz_;

    p->speed = 0;
    if (p->vehicle) {
        p->events = 0;
        o = (struct obj *)((intptr_t)objects + p->vehicle);
        LTOGGLE(p->vehicle);
        if (o->kind == 2) {
            if (p->rider) {
                l = (struct obj *)((intptr_t)objects + p->rider);
                LTOGGLE(p->rider);
                l->vehicle = p->vehicle;
            }
            o->role = p->rider;
        } else {
            o = (struct obj *)((intptr_t)objects + p->vehicle);
            LTOGGLE(p->vehicle);
            if (p->rider) {
                l = (struct obj *)((intptr_t)objects + p->rider);
                LTOGGLE(p->rider);
                l->vehicle = p->vehicle;
            }
            o->rider = p->rider;
        }
        p->vehicle = 0;
        p->rider = 0;
        p->top_speed = p->base_speed;
        p->speed = 0;
        p->flags &= ~0x80;
        MoveObject(p, p->x + 1, p->y + 1);
    } else
        p->resume_type = p->type;
    GoalReached(p);
}

void BehRide(struct obj *p)
{
    short vz_;
    struct obj *car;
    struct obj *q;
    unsigned short n;
    struct obj *l;
    int32_t unused; intptr_t q2;

    car = (struct obj *)((intptr_t)objects + p->vehicle);

    LTOGGLE(p->vehicle);
    q = car;
    p->speed = 0;
    p->events = 0;
    if (p->leader && ((l = (struct obj *)q2, 1) * 0 + (q2 = (intptr_t)objects + p->leader, l = (struct obj *)q2)->vehicle == 0)) {
        p->type = 7;
        p->resume_type = 0x1E;
        p->flags &= ~8;
    } else if (q->kind == 2 && q->type != 9 && q->type != 10) {
        p->top_speed = ((struct vehicle *)car)->top_speed;
        p->flags &= ~8;
        p->resume_type = p->type;
        GoalReached(p);
    } else {
        for (n = p->vehicle; n != 0; n = car->vehicle) {
            car = (struct obj *)((intptr_t)objects + n);
            if (car->kind == 2)
                break;
        }
        MoveObject(p, car->x, car->y);
    }
}

void BehJoinGroup(struct obj *p)
{
    struct obj *o, *q;
    unsigned short m;
    short vz_;

    p->speed = 0;
    o = (struct obj *)((intptr_t)objects + p->timer);
    if (p->x != o->x || p->y != o->y) {
        p->type = 5;
        p->resume_type = 9;
        return;
    }
    DTOGGLE(p->x, o->x);
    if (o->flags & 0x80) {
        GoalReached(p);
        goto end;
    }
    if (!AnimNext(p))
        goto end;
    o->role = 0;
    ATOGGLE(o->x, o->y);
    if (o->hp >= 0) {
        m = max_ammo[o->type];
        if (o->hp > (int32_t)m)
            o->hp = m;
    }
    if (p->items) {
        DTOGGLE(p->x, p->y);
        q = (struct obj *)(objects + p->items);
        DATOGGLE(p->x, o->x);
        DTOGGLE(p->x, o->x);
        while (q->role)
            q = (struct obj *)((intptr_t)objects + *(unsigned short *)&q->role);
        DTOGGLE(p->x, p->y);
        o->u.item.prev = (intptr_t)q - (intptr_t)objects;
        q->role = (intptr_t)o - (intptr_t)objects;
    } else {
        o->u.item.prev = (intptr_t)p - (intptr_t)objects;
        p->items = (intptr_t)o - (intptr_t)objects;
    }
    if (p < agents + 4)
        panel_slots[(uint32_t)(short)((uint16_t)((intptr_t)p - (intptr_t)objects) / 0x58)].weapon = -1;
    o->flags |= 0x80;
    o->u.item.owner = (intptr_t)p - (intptr_t)objects;
    p->dir = 0x20;
fin:
    GoalReached(p);
end:;
}

void BehPutAway(struct obj *p)
{
    p->speed = 0;
    DropHeldItem(p);
    if (AnimNext(p)) {
        p->dir = 0x20;
        GoalReached(p);
    }
}

void BehNextGoal(struct obj *p)
{
    p->held = p->timer;
    GoalReached(p);
}

void BehReachObject(struct obj *p)
{
    struct obj *o;
    intptr_t q;

    p->speed = 0;
    q = (intptr_t)objects + p->timer;
    o = (struct obj *)q;
    if (HIBYTE(p->x) == HIBYTE(o->x) && HIBYTE(p->y) == HIBYTE(o->y)) {
        p->type = 0xD;
        p->timer = 200;
    }
    p->type = NextBehaviour(p);
}

void BehUntilDead(struct obj *p)
{
    intptr_t q; struct obj *o;
    p->speed = 0;
    if ((o = (struct obj *)q, 1) * 0 + (q = (intptr_t)objects + p->timer, o = (struct obj *)q)->hp < 0) {
        p->type = 0xD;
        p->resume_type = 0xD;
        p->timer = 10;
    }
    p->type = NextBehaviour(p);
}

short BehShotWait(struct obj *pp)
{
    short vz_;
    struct obj *p = pp;
    unsigned short m;

    p->speed = 0;
    if (p->timer == 0) {
        ATOGGLE(p->held, p->reaction);
        p->held = 0;
        p->reaction = 0;
        GoalReached(p);
    } else {
        m = (unsigned short)(double_speed ? 2 : 1) * frame_time;
        if ((short)(p->timer -= m) < 0)
            p->timer = 0;
    }
    p->type = NextBehaviour(p);
}

void BehGoRoundLeft(struct obj *p)
{
    struct obj *o;
    short vz_;

    if (p->faction == 8 && (uint16_t)(p->target_x - p->x + 0x100) < 0x200 && (uint16_t)(p->target_y - p->y + 0x100) < 0x200) {
        GoalReached(p);
        p->type = NextBehaviour(p);
        return;
    }
    if (HIBYTE(p->target_x) == HIBYTE(cursor_x) && HIBYTE(p->target_y) == HIBYTE(cursor_y)) {
        GoalReached(p);
        goto next;
    }
    if (p->leader) {
        if ((uint16_t)(cursor_x - 0x100) > 0x5E00 || (uint16_t)(cursor_y - 0x100) > 0x5E00) {
            p->resume_type = 0x1E;
            GoalReached(p);
            p->type = NextBehaviour(p);
            return;
        }
        o = (struct obj *)(intptr_t)(objects + p->leader);
        DTOGGLE(p->x, p->y);
        if (HIBYTE(o->target_x) != HIBYTE(p->target_x) || HIBYTE(o->target_y) != HIBYTE(p->target_y))
            GoalReached(p);
        p->ipa[0].level = o->ipa[0].level;
        p->ipa[1].level = o->ipa[1].level;
        p->ipa[2].level = o->ipa[2].level;
        if (TargetRaisesAlert(o))
            p->held = PickWeapon(p, 0);
        else
            p->held = 0;
        if (o->flags & 0x10) {
            p->leader = 0;
            p->flags &= ~8;
            p->resume_type = 0x1E;
            GoalReached(p);
            return;
        }
    }
    p->speed = WalkSpeed(p, p->top_speed);
    if (TryTurn(p, -32)) {
        AnimStep(p);
        if (!(unsigned char)PathClear(p))
            goto next;
    }
done:
    GoalReached(p);
next:
    p->type = NextBehaviour(p);
}

void BehGoRoundRight(struct obj *p)
{
    struct obj *o;
    short vz_;

    if (p->faction == 8 && (uint16_t)(p->target_x - p->x + 0x100) < 0x200 && (uint16_t)(p->target_y - p->y + 0x100) < 0x200) {
        GoalReached(p);
        p->type = NextBehaviour(p);
        return;
    }
    if (HIBYTE(p->target_x) == HIBYTE(cursor_x) && HIBYTE(p->target_y) == HIBYTE(cursor_y)) {
        GoalReached(p);
        goto next;
    }
    if (p->leader) {
        if ((uint16_t)(cursor_x - 0x100) > 0x5E00 || (uint16_t)(cursor_y - 0x100) > 0x5E00) {
            p->resume_type = 0x1E;
            GoalReached(p);
            p->type = NextBehaviour(p);
            return;
        }
        o = (struct obj *)(intptr_t)(objects + p->leader);
        DTOGGLE(p->x, p->y);
        if (HIBYTE(o->target_x) != HIBYTE(p->target_x) || HIBYTE(o->target_y) != HIBYTE(p->target_y))
            GoalReached(p);
        p->ipa[0].level = o->ipa[0].level;
        p->ipa[1].level = o->ipa[1].level;
        p->ipa[2].level = o->ipa[2].level;
        if (TargetRaisesAlert(o))
            p->held = PickWeapon(p, 0);
        else
            p->held = 0;
        if (o->flags & 0x10) {
            p->leader = 0;
            p->flags &= ~8;
            p->resume_type = 0x1E;
            GoalReached(p);
            return;
        }
    }
    p->speed = WalkSpeed(p, p->top_speed);
    if (TryTurn(p, 0x20)) {
        AnimStep(p);
        if (!(unsigned char)PathClear(p))
            goto next;
    }
done:
    GoalReached(p);
next:
    p->type = NextBehaviour(p);
}

void BehHurtRun(struct obj *p)
{
    short vz_;
    int32_t t;

    if (p->role & 0xCL) {
        ATOGGLE(p->dir, &p->ipa[0].base);
        KillUnit(p);
        return;
    }
    if (p->hp < 0)
        p->flags |= 0x18;
    if (p->count-- < 0) {
        if (p->hp < 0)
            p->type = 0x19;
        else {
            p->flags &= 0xFDF7;
            GoalReached(p);
        }
    } else {
        p->dir += Random(15) - 7L;
        t = p->ipa[0].level + 6L;
        if (t > 0xFF)
            t = 0xFF;
        p->ipa[0].level = t;
        p->speed = WalkSpeed(p, p->top_speed);
        MoveCursorFast((int32_t)(unsigned short)p->speed * 2, p->dir);
        TryStep(p);
        AnimNext(p);
    }
}

void BehNop10()
{
}

short BehHit(struct obj *p)
{
    unsigned short n = 0;

    if (!((int32_t)p->role & 0x1000))
        n = (p->stats & 0x60L) >> 5;
    p->count = 2;
    switch (n) {
    case 0:
        p->hp = -1;
        break;
    case 1:
        p->hp -= 8;
        break;
    case 2:
        p->hp -= 4;
        break;
    case 3:
        p->hp -= 2;
        break;
    }
    if (p->hp < 0)
        p->count = 0x14;
    p->type = 0x17;
    BehHurtRun(p);
}

short BehKnockback(struct obj *p)
{
    short d;

    if (p->hp < 0) {
        p->flags |= 0x18;
        if (p->role & 0xCL) {
            KillUnit(p);
            return;
        }
    }
    p->x + p->y;
    d = ((p->speed + ((int32_t)Random(p->speed) + 2) / 2) << 1) / 2;
    p->speed = (p->speed + 4) * 7 / 8;
    MoveCursor(d, p->dir);
    if (!TryStep(p)) {
        MoveCursor(d, p->dir);
        TryStep(p);
    }
    if (AnimNext(p)) {
        if (p->hp < 0) {
            p->flags |= 0x18;
            p->type = 0x18;
        } else {
            p->dir += 0x80;
            p->flags &= ~0x208;
            p->type = 0x16;
            p->hit_dir = p->dir;
            GoalReached(p);
        }
    }
    p->type = NextBehaviour(p);
}

short BehHitKnockback(struct obj *p)
{
    unsigned short n = 0;

    p->dir = p->hit_dir;
    p->type = 0x16;
    p->speed = 0x78;
    if (!((int32_t)p->role & 0x1000))
        n = (p->stats & 0x60L) >> 5;
    switch (n) {
    case 0:
    case 1:
        p->hp = -1;
        break;
    case 2:
        p->hp -= 8;
        break;
    case 3:
        p->hp -= 4;
        break;
    }
    BehKnockback(p);
}

short BehBlastedAway(struct obj *p)
{
    struct obj *t;
    short vz_;

    if (p->hp < 0)
        p->flags |= 0x18;
    p->reaction = 0;
    p->speed = 0x54;
    p->type = 0x16;
    t = (struct obj *)((intptr_t)objects + p->attacker);
    LTOGGLE(p->attacker);
    p->dir = Angle(p->x - t->x, p->y - t->y);
    BehKnockback(p);
}

short BehHitHard(struct obj *p)
{
    unsigned short n = 0;

    p->dir = p->hit_dir;
    p->type = 0x16;
    p->speed = 0xa0;
    if (!((int32_t)p->role & 0x1000))
        n = (p->stats & 0x60L) >> 5;
    switch (n) {
    case 0:
    case 1:
        p->hp = -1;
        break;
    case 2:
        p->hp -= 8;
        break;
    case 3:
        p->hp -= 4;
        break;
    }
    BehKnockback(p);
}

short BehHitAnim(struct obj *p)
{
    unsigned short n = 0;

    if (AnimNext(p)) {
        if (!((int32_t)p->role & 0x1000))
            n = (p->stats & 0x60L) >> 5;
        switch (n) {
        case 0:
        case 1:
            p->hp = -1;
            break;
        case 2:
            p->hp -= 8;
            break;
        case 3:
            p->hp -= 4;
            break;
        }
        if (p->hp < 0) {
            p->flags |= 0x98;
            p->type = 0x19;
        } else {
            p->flags &= ~0x208;
            GoalReached(p);
        }
    }
}

short BehDying(struct obj *p)
{
    if (p->role & 0xCL) {
        KillUnit(p);
    } else {
        p->speed = 0;
        p->hp = -1;
        p->flags |= 0x18;
        DropAllItems(p);
        if (AnimNext(p)) {
            p->type = 0x1A;
            CreditKill(p);
            if (p->faction == 8)
                p->count = 0;
            else
                p->count = 0x64;
        }
    }
}

short BehDyingDestroy(struct obj *p)
{
    if (p->role & 0xCL) {
        KillUnit(p);
    } else {
        p->flags |= 0x18;
        DestroyAllItems(p);
        p->hp = -1;
        if (AnimNext(p)) {
            p->type = 0x1B;
            p->count = 0x32;
            CreditKill(p);
        }
    }
}

void BehCorpse(struct obj *p)
{
    if (p->role & 0xCL)
        KillUnit(p);
    else {
        p->speed = 0;
        p->hp = -1;
        p->flags |= 0x18;
        AnimNext(p);
        if (p->count && --p->count == 0)
            FreeObject(p);
    }
}

void BehCorpseTimer(struct obj *p)
{
    if (p->role & 0xCL)
        KillUnit(p);
    else {
        p->speed = 0;
        p->hp = -1;
        if (--p->count == 0)
            p->type = 0x23;
        p->flags |= 0x18;
        AnimNext(p);
    }
}

short BehFire(struct obj *p)
{
    short skill;
    uint16_t weapon_id;
    struct obj *q;
    intptr_t l; int32_t range;
    short vz_;

    p->speed = 0;
    skill = IntelligenceMod(p, 0x32) + 0x32;
    p->reaction = 0;
    if (p->held) {
        l = (intptr_t)objects + p->held;
        q = (struct obj *)l;
        DATOGGLE(p->x, p->y);
        if (q->hp < 0) {
            weapon_id = PickWeapon(p, 0);
            if (weapon_id == p->held)
                GoalReached(p);
            else
                p->held = weapon_id;
        }
        range = (short)(weapon_range[q->type] >> 8);
        fire_range = StatRange(p, (short)range) << 8;
        q = FindEnemyInSight(p, fire_range, skill);
        if (q)
            AimAt(p, q->x, q->y);
    }
    AnimNext(p);
    if (p->count == 0)
        GoalReached(p);
    p->count--;
    p->type = NextBehaviour(p);
}

void BehWander(struct obj *p)
{
    short d; int32_t unused;

    p->speed = 0x10;
    d = MoveCursor((short)p->speed * (int32_t)step_mul, p->dir);
    if (d >= 0)
        p->dir = d;
    if (TryStep(p))
        TurnToFreeSide(p, 10);
    p->dir += Random(3) - 1L;
    p->flags |= 0x1000;
    AnimNext(p);
    p->type = NextBehaviour(p);
}

void BehFollowLeader(struct obj *pp)
{
    struct obj *o;
    struct obj *p = pp;
    struct item *it;
    struct obj *l;
    unsigned short id;
    int32_t s;
    char c;
    short d;
    short vz_;

    if (p->leader) {
        l = (struct obj *)((intptr_t)objects + p->leader);
        DTOGGLE(p->x, l->x);
        if (l->flags & 0x10) {
            p->leader = 0;
            p->flags &= ~8;
            p->resume_type = 0x1E;
            GoalReached(p);
            return;
        }
        DTOGGLE(p->x, l->x);
        if (id = l->vehicle) {
            while (id) {
                o = (struct obj *)objects;
                o = (struct obj *)((char *)o + (uint32_t)id);
                if (o->kind == 2) {
                    p->type = 5;
                    p->resume_type = 6;
                    p->timer = id;
                    return;
                }
                l = o;
                id = l->vehicle;
            }
        }
        if (!p->items) {
            ATOGGLE(l->x, l->y);
            id = grid[((p->y & 0x7F00) >> 3) * 3 + (p->x >> 8)];
            while (id) {
                o = (struct obj *)(objects + id);
                if (o->kind == 4 && (it = (struct item *)o, o->hp > 0) && !it->prev_item && o->type < 10 && o->type > 1) {
                    p->type = 5;
                    p->resume_type = 9;
                    p->timer = (char *)o - objects;
                    break;
                }
                id = o->next;
            }
        } else {
            ATOGGLE(l->x, l->y);
            if (((struct obj *)((intptr_t)objects + p->items))->hp < 0) {
                p->held = p->items;
                DropHeldItem(p);
            }
        }
        DTOGGLE(p->x, l->x);
        if (l->leader) {
            p->leader = l->leader;
            return;
        }
        s = PerceptionMod(l, 0xC0) + 0x40;
        if (s < 16)
            s = 16;
        p->ipa[0].level = l->ipa[0].level;
        p->ipa[1].level = l->ipa[1].level;
        p->ipa[2].level = l->ipa[2].level;
        if (TargetRaisesAlert(l))
            p->held = PickWeapon(p, 0);
        else
            p->held = 0;
        p->speed = WalkSpeed(p, p->top_speed);
        *(int32_t *)&p->target_x = *(int32_t *)&l->target_x;
        if ((uint16_t)(p->target_x - 0x100) >= 0x5E00) {
            if (p->target_x < 0x100)
                p->target_x = 0x100;
            else
                p->target_x = 0x5EFF;
        }
        if ((uint16_t)(p->target_y - 0x100) >= 0x5E00) {
            if (p->target_y < 0x100)
                p->target_y = 0x100;
            else
                p->target_y = 0x5EFF;
        }
        if (o = FindAgentAhead(p, (short)s))
            c = Angle(o->x - p->x, o->y - p->y) - p->dir;
        else
            c = p->dir - Angle(p->target_x - p->x, p->target_y - p->y);
        if (c < 0) {
            if (c >= -16)
                p->dir -= c;
            else
                p->dir += 16;
        } else if (c) {
            if (c <= 16)
                p->dir += c;
            else
                p->dir -= 16;
        }
        d = MoveCursorFast(p->speed * 2, p->dir);
        if (d >= 0)
            p->dir = d;
        if (TryStep(p)) {
            c = Angle(p->target_x - p->x, p->target_y - p->y) - p->dir;
            if (c > -16 && c < 16)
                AvoidObstacle(p, 500);
            else
                AvoidObstacle(p, 20);
        }
        p->type = NextBehaviour(p);
        AnimNext(p);
    }
}

void BehKeepClose(struct obj *p)
{
    struct obj *t;
    short d;
    short vz_;

    t = (struct obj *)((intptr_t)objects + p->target);
    DTOGGLE(p->x, t->x);
    if (t->kind) {
        p->speed = 0x28;
        if (map_min_x + 0x400 > p->x || map_max_x - 0x400 < p->x || map_min_y + 0x400 > p->y || map_max_y - 0x400 < p->y) {
            d = MoveCursorFast(p->speed * 2, p->dir);
            if (d >= 0)
                p->dir = d;
            if (TryStep(p))
                TurnToFreeSide(p, 10);
            p->dir += Random(3) - 1L;
            AnimNext(p);
            p->type = NextBehaviour(p);
        } else {
            p->dir = Angle(t->x - p->x, t->y - p->y) + 0x80;
            d = MoveCursorFast(p->speed * 2, (short)p->dir);
            if (d >= 0)
                p->dir = d;
            if (TryStep(p))
                TurnToFreeSide(p, 50);
            if (DistanceSq(t->x - p->x, t->y - p->y) > Square(StatRange(p, 0xA00)))
                GoalReached(p);
            AnimNext(p);
            p->type = NextBehaviour(p);
        }
    } else
        GoalReached(p);
}

void BehFaceWait(struct obj *p)
{
    struct obj *t;
    short vz_;

    p->speed = 0;
    t = (struct obj *)((intptr_t)objects + p->target);
    LTOGGLE(p->target);
    if (p->timer == 0 || t->held != 0) {
        p->type = 0x20;
    } else {
        if (p->vehicle == 0)
            p->dir = Angle(t->x - p->x, t->y - p->y);
        if ((short)(p->timer -= (double_speed ? 2 : 1) * *(unsigned short *)&frame_time) < 0)
            p->timer = 0;
        p->type = NextBehaviour(p);
    }
}

void Escort(struct obj *p)
{
    struct obj *v;
    struct obj *target;
    struct obj *weapon;
    struct obj *q;
    unsigned short id;
    uint32_t d;
    short s;
    int32_t unused;
    short vz_;

    if (p->count < 0)
        p->count = 0;
    target = (struct obj *)((intptr_t)objects + p->target);
    if (target->hp < 0) {
        p->held = 0;
        p->reaction = 0;
        GoalReached(p);
    }
    p->held = PickWeapon(p, p->reaction = 0);
    weapon = (struct obj *)(objects + p->held);
    if (weapon->hp < 0) {
        p->held = 0;
        p->reaction = 0;
        p->type = 0x1F;
    }
    *(int32_t *)&p->target_x = *(int32_t *)&target->x;
    DTOGGLE(p->x, target->x);
    if (id = target->vehicle) {
        while (id) {
            q = (struct obj *)objects;
            q = (struct obj *)((char *)q + (uint32_t)id);
            if (q->kind == 1) {
                target = q;
                id = target->vehicle;
            } else if (q->kind == 2) {
                v = q;
                break;
            }
        }
        d = DistanceSq(v->x - p->x, v->y - p->y);
        if (d < 0x4000) {
            p->speed = WalkSpeed(p, p->top_speed);
            p->dir = Angle(target->x - p->x, target->y - p->y);
            MoveCursorFast((int32_t)(unsigned short)p->speed * 2, (p->dir + 0x80) & 0xFF);
            TryStep(p);
        } else        if (VehicleSight(p, v, sight_range[weapon->type])) {
            AimAt(p, v->x, v->y);
            p->timer = 100 - SpeedMod(p, 100);
            p->resume_type = 0xD;
            return;
        }
        else if (d < 0x40000)
            goto tail;
        else {
        p->speed = WalkSpeed(p, p->top_speed);
        p->dir = Angle(target->x - p->x, target->y - p->y);
        s = MoveCursorFast(p->speed * 2, p->dir);
        if (s >= 0)
            p->dir = s;
        if (TryStep(p))
            AvoidObstacle(p, 10);
        }
        DTOGGLE(p->x, target->x);
        DTOGGLE(p->x, target->x);
    } else {
        d = DistanceSq(target->x - p->x, target->y - p->y);
        if (d < 0x4000) {
            p->speed = WalkSpeed(p, p->top_speed);
            p->dir = Angle(target->x - p->x, target->y - p->y);
            MoveCursorFast((int32_t)(unsigned short)p->speed * 2, (p->dir + 0x80) & 0xFF);
            TryStep(p);
        } else        if (LineOfSight(p, target, sight_range[weapon->type]) != 0) {
            vz_ = p->x - p->y;
            if (target->held && ((struct obj *)((intptr_t)objects + *(unsigned short *)&target->held))->type == 0x11)
                return;
            AimAt(p, target->x, target->y);
            p->timer = 100 - SpeedMod(p, 100);
            p->resume_type = 0xD;
            return;
        }
        else if (d < 0x40000)
            goto tail;
        else {
        DTOGGLE(p->x, target->x);
        p->speed = WalkSpeed(p, p->top_speed);
        p->dir = Angle(target->x - p->x, target->y - p->y);
        s = MoveCursorFast(p->speed * 2, p->dir);
        if (s >= 0)
            p->dir = s;
        if (TryStep(p))
            AvoidObstacle(p, 10);
        }
    }
turn:
    AnimNext(p);
tail:
    if (p->count < 0) {
        p->timer = 100 - SpeedMod(p, 100);
        p->type = 0xD;
    } else if (p->count > 0)
        p->count--;
    p->type = NextBehaviour(p);
}

void BehVanish(struct obj *p)
{
    p->speed = 0;
    p->hp = -1;
    DestroyAllItems(p);
    p->flags |= 0x18;
    if (AnimNext(p)) {
        p->flags |= 0x80;
        p->type = 0x1A;
    }
    FreeObject(p);
}

void BehRemove(struct obj *p)
{
    p->hp = -1;
    p->flags |= 0x18;
    FreeObject(p);
}

void BehNop24()
{
}

void BehNop25()
{
}

short BehWaitClear(struct obj *p)
{
    if (!TileCrossed(cursor_x + sin_table[p->dir], cursor_y + cos_table[p->dir])) {
        p->flags &= ~8;
        GoalReached(p);
    }
    p->type = NextBehaviour(p);
}

void BehPatrol(struct obj *p)
{
    short d;

    p->speed = 0x20;
    if (!TileWalkable(cursor_x, cursor_y)) {
        switch (p->dir) {
        case 0:
            if ((cursor_y & 0xFF) >= 0x40) {
                if (abs((char)p->hit_dir - (char)p->dir) > 0x40) {
                    p->dir += 0x80;
                    p->type = 0x26;
                } else {
                    p->flags &= ~8;
                    GoalReached(p);
                }
            }
            break;
        case 0x80:
            if ((cursor_y & 0xFF) <= 0xC0) {
                if (abs((char)p->hit_dir - (char)p->dir) > 0x40) {
                    p->dir += 0x80;
                    p->type = 0x26;
                } else {
                    p->flags &= ~8;
                    GoalReached(p);
                }
            }
            break;
        case 0xC0:
            if ((cursor_x & 0xFF) <= 0xC0) {
                if (abs((char)p->hit_dir - (char)p->dir) > 0x40) {
                    p->dir += 0x80;
                    p->type = 0x26;
                } else {
                    p->flags &= ~8;
                    GoalReached(p);
                }
            }
            break;
        case 0x40:
            if ((cursor_x & 0xFF) >= 0x40) {
                if (abs((char)p->hit_dir - (char)p->dir) > 0x40) {
                    p->dir += 0x80;
                    p->type = 0x26;
                } else {
                    p->flags &= ~8;
                    GoalReached(p);
                }
            }
            break;
        }
    }
    d = MoveCursorFast((int32_t)(unsigned short)p->speed * 2, p->dir);
    if (d >= 0)
        p->dir = d;
    if (TryStep(p))
        TurnToFreeSide(p, 10);
    AnimStep(p);
    p->type = NextBehaviour(p);
}

short BehLookRight(struct obj *p)
{
    struct obj *q;
    uint16_t id, i, x, y;

    p->speed = 0;
    if (p->count > 5 || p->count < 0)
        p->count = 0;
    else
        p->count++;
    x = p->target_x;
    y = p->target_y + p->count;
    if (y < 0x6000) {
        i = 0;
        do {
            x += 0x100;
            if (x < 0x6000) {
                id = grid[(short)((y & 0x7F00L) >> 3) * 3 + (x >> 8)];
                while (id) {
                    q = (struct obj *)(objects + id);
                    if (q->kind == 1 && (int32_t)q->role & 2) {
                        GoalReached(p);
                        return;
                    }
                    id = q->next;
                }
            }
            i++;
        } while (i < 5);
    }
    p->type = NextBehaviour(p);
}

void BehSeekVehicle(struct obj *pp)
{
    short vz_;
    register struct obj *p = pp;
    register struct obj *o;
    struct obj *l;
    unsigned short n;

    p->speed = 0;
    n = grid[(short)((int32_t)((p->y + cos_table[p->dir]) & 0x7F00) >> 3) * 3 + ((p->x + sin_table[p->dir]) >> 8)];
    while (n) {
        o = (struct obj *)((intptr_t)objects + n);
        if (o->kind == 2 && (o->type == 9 || o->type == 10)) {
            l = o;
            ATOGGLE(p->resume_type, p->dir);
            n = l->u.item.owner;
            while (n != 0) {
                l = (struct obj *)((intptr_t)objects + n);
                n = l->u.item.owner;
            }
            if (l->role == 0 || ((struct obj *)((intptr_t)objects + l->role))->type == 0x2A) {
                DTOGGLE(p->x, o->x);
                p->resume_type = 6;
                p->timer = (intptr_t)o - (intptr_t)objects;
                GoalReached(p);
            }
        }
        n = o->next;
    }
    if (p->count-- == 0) {
        p->dir += 0x80;
        GoalReached(p);
    }
    p->type = NextBehaviour(p);
}

void BehIdleCountdown(struct obj *p)
{
    p->speed = 0;
    if (p->timer == 0 || p->timer > 500) {
        p->timer = 500;
        p->type = 0xD;
    } else
        p->timer--;
    p->type = NextBehaviour(p);
}

short BehAnimNext(struct obj *p)
{
    short t;

    p->speed = 0;
    p->flags &= ~8;
    t = NextBehaviour(p);
    if (p->type != t) {
        p->type = t;
    } else if (AnimNext(p) || TargetItemFlag(p)) {
        PickAgentFrame(p);
        GoalReached(p);
        frame_picked = 1;
    } else {
        p->flags |= 8;
    }
}

void BehAnimLoop(struct obj *p)
{
    p->speed = 0;
    if (AnimNext(p))
        GoalReached(p);
    p->type = NextBehaviour(p);
}

void AgentBehavior(void)
{
    struct obj *p;
    unsigned short v;
    struct obj *o;
    struct draw_slot *q;
    char unused[40];
    short vz_;

    RunReactions();
    avoid_used = 0;
    for (p = agents, q = (struct draw_slot *)((char *)agent_draw + draw_buf_ofs); p < agents + 4; p++, q++) {
    o->x;
        p->faction = 8;
        q->dir = p->dir;
        if ((v = p->vehicle) != 0)
            q->pos = *(int32_t *)&((struct obj *)(objects + v))->x;
        else
            q->pos = *(int32_t *)&p->x;
    }
    follower_count = 0;
    for (p = agents; p < agents_end; p++)
        if (p->hp >= 0 && (p->leader || (short)p->role < 0))
            follower_count++;
    for (p = agents; p < agents_end; p++) {
        if (!p->kind)
            continue;
        frame_picked = 0;
        if (*(unsigned char *)&p->faction > 8) {
            if (p->vehicle || p->type == 0x16) {
                if (--p->tick_phase < 0)
                    p->tick_phase = 1;
            } else if (--p->tick_phase >= 0)
                continue;
        }
        if (p->tick_phase >= 0) {
            double_speed = 0;
            step_mul = 2;
        } else {
            double_speed = 1;
            step_mul = 4;
            p->tick_phase = 1;
        }
        cursor = *(int32_t *)&p->x;
        TerrainReaction(p);
        if ((int32_t)p->role & 2)
            EaseStats(p);
        switch (p->type) {
        case 0:
            p->role &= ~0x800;
            BehIdle(p);
            break;
        case 1:
            p->role &= ~0x800;
            BehWalkRoute(p);
            break;
        case 2:
        case 3:
            cursor = *(int32_t *)&p->x;
            p->role &= ~0x800;
            BehWalk(p);
            break;
        case 4:
        case 5:
            cursor = *(int32_t *)&p->x;
            if (p->leader)
                p->role |= 0x800;
            else
                p->role &= ~0x800;
            Follower(p);
            break;
        case 6:
            p->role |= 0x800;
            Boarding(p);
            break;
        case 7:
            p->role &= ~0x800;
            BehLeaveVehicle(p);
            break;
        case 8:
            p->role &= ~0x800;
            BehRide(p);
            break;
        case 9:
            p->role &= ~0x800;
            BehJoinGroup(p);
            break;
        case 10:
            p->role &= ~0x800;
            BehPutAway(p);
            break;
        case 11:
            p->role &= ~0x800;
            BehNextGoal(p);
            break;
        case 12:
            p->role &= ~0x800;
            BehReachObject(p);
            break;
        case 13:
            p->role &= ~0x800;
            BehShotWait(p);
            break;
        case 14:
            cursor = *(int32_t *)&p->x;
            BehGoRoundLeft(p);
            break;
        case 15:
            cursor = *(int32_t *)&p->x;
            BehGoRoundRight(p);
            break;
        case 16:
            p->role &= ~0x800;
            BehNop10(p);
            break;
        case 0x14:
            p->role |= 0x800;
            BehHit(p);
            break;
        case 0x15:
            p->role |= 0x800;
            BehHitKnockback(p);
            break;
        case 0x12:
            p->role |= 0x800;
            BehBlastedAway(p);
            break;
        case 0x13:
            p->role |= 0x800;
            BehHitHard(p);
            break;
        case 0x11:
            p->role |= 0x800;
            BehHitAnim(p);
            break;
        case 0x16:
            p->role |= 0x800;
            BehKnockback(p);
            break;
        case 0x17:
            p->role |= 0x800;
            BehHurtRun(p);
            break;
        case 0x18:
            p->role &= ~0x800;
            BehDying(p);
            break;
        case 0x19:
            p->role &= ~0x800;
            BehDyingDestroy(p);
            break;
        case 0x1a:
            p->role &= ~0x800;
            BehCorpse(p);
            break;
        case 0x1b:
            p->role &= ~0x800;
            BehCorpseTimer(p);
            break;
        case 0x1c:
            p->role &= ~0x800;
            p->resume_type + p->dir;
            BehFire(p);
            break;
        case 0x1d:
            p->role &= ~0x800;
            BehWander(p);
            break;
        case 0x1e:
            cursor = *(int32_t *)&p->x;
            p->role |= 0x800;
            BehFollowLeader(p);
            break;
        case 0x1f:
            p->role |= 0x800;
            BehKeepClose(p);
            break;
        case 0x22:
            p->role |= 0x800;
            BehFaceWait(p);
            break;
        case 0x20:
            cursor = *(int32_t *)&p->x;
            p->role |= 0x800;
            Escort(p);
            p->type = NextBehaviour(p);
            break;
        case 0x21:
            p->role &= ~0x800;
            BehVanish(p);
            break;
        case 0x23:
            p->role &= ~0x800;
            BehRemove(p);
            break;
        case 0x24:
            p->role &= ~0x800;
            BehNop24(p);
            break;
        case 0x25:
            p->role &= ~0x800;
            BehNop25(p);
            break;
        case 0x26:
            p->role &= ~0x800;
            BehWaitClear(p);
            break;
        case 0x27:
            p->role &= ~0x800;
            BehPatrol(p);
            break;
        case 0x28:
            p->role &= ~0x800;
            BehLookRight(p);
            break;
        case 0x29:
            p->role &= ~0x800;
            BehSeekVehicle(p);
            break;
        case 0x2a:
            p->role &= ~0x800;
            BehIdleCountdown(p);
            break;
        case 0x2b:
            BehAnimNext(p);
            break;
        case 0x2c:
            BehAnimLoop(p);
            break;
        case 0x2d:
            BehUntilDead(p);
            break;
        case 0x2e:
            DATOGGLE(p->x, p->y);
            if (((struct obj *)((char *)objects + (uint32_t)p->timer))->hp < 0) {
                p->type = 0xd;
                p->timer = 10;
                p->flags &= ~0x1000;
            } else
                BehWander(p);
            break;
        }
        QueueReaction(p);
        p->x + p->y;
        if (*(unsigned char *)&p->reaction > 0)
            p->reaction--;
        if ((int32_t)p->role & 2 && HeldEmpty(p))
            p->reaction = 0;
        DTOGGLE(p->x, p->y);
        if (!frame_picked)
            PickAgentFrame(p);
    }
    double_speed = 0;
    step_mul = 2;
    for (p = agents, q = (struct draw_slot *)((char *)agent_draw + draw_buf_ofs); p < agents + 4; p++, q++) {
        p->faction = 8;
        if (p->dir != q->dir) {
            p->x &= 0xfff0;
            p->x |= 8;
            p->y &= 0xfff8;
            p->y |= 4;
        }
        if (p->held) {
            o = (struct obj *)(objects + p->held);
            if (o->type == 0x11 && o->hp < 0) {
                p->held = 0;
                p->reaction = 0;
            }
        }
        if (p->flags & 0x1000) {
            p->flags &= ~0x1000;
            if (p->type == 0x1d)
                p->type = 0;
            if (p->resume_type == 0x1d)
                p->resume_type = 0;
        }
    }
}
