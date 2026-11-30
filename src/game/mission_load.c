#include "syn.h"
#include "mission_load.h"
#include "game.h"
#include "agent_anim.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "title.h"
#include "attract.h"
#include "map_screen.h"
#include "equip.h"
#include "gfx.h"
#include "maths.h"
#include "util.h"

void InitGameVars(void)
{
    ram_AC52 = 7;
    ram_AE9E = 0x80;
    ram_B5E6 = 1;
    ram_B5DA = 0x280;
    ram_A99E = 0x190;
    ram_B5E8 = 0x140;
    ram_B5EC = 0xc8;
    ram_B37A = ram_B0D2 = 1;
    ram_B5BA = 0;
    squad_size = 4;
    language = 0;
    map_sel = 9;
}

void SpawnFromList(unsigned char *rec, unsigned short stride, unsigned short count, unsigned short key, intptr_t dst, unsigned short dst_stride, short (*fn)())
{
    short i;
    unsigned char owner;

    for (i = 0; i < count; i++, rec += stride) {
        owner = rec[key];
        if (owner) {
            ((struct obj *)dst)->x = rec[0] * 256 + 0x80;
            ((struct obj *)dst)->y = rec[1] * 256 + 0x80;
            ((struct obj *)dst)->faction = owner * 4;
            (*fn)(rec, dst);
        }
        dst += dst_stride;
    }
}

short InitPerson(unsigned char *rec, struct obj *o)
{
    unsigned short ptype;
    uint16_t idx;
    unsigned char drug;
    unsigned short stats;

    ptype = rec[2] - 1;
    if (o < agents + 4)
        ptype = 1;
    else if (ptype == 1) {
        ptype = 7;
        o->faction = (ptype + 1) * 4;
    }
    o->kind = 1;
    switch (ptype + 1L) {
    case 2:
        o->type = 0;
        break;
    case 1:
        o->route = o->route_start = (short)route_list - (short)objects;
        o->type = 1;
        break;
    default:
        o->flags |= 0x1000;
        o->type = 0x1d;
        break;
    }
    o->dir = ptype == 1 ? 0 : (uint32_t)((intptr_t)o - (intptr_t)agents) / 88 << 8 >> 7;
    o->frame_base = person_types[ptype].frame_base;
    o->shown_frame = -1;
    o->role = person_types[ptype].role;
    idx = rec[4] - 1;
    o->hp = ptype == 1 ? 16 : person_hp[idx];
    o->ipa[0].lag = 0x80;
    o->ipa[0].base = 0x80;
    o->ipa[0].level = 0x80;
    o->ipa[1].lag = 0x80;
    o->ipa[1].base = 0x80;
    o->ipa[1].level = 0x80;
    o->ipa[2].lag = 0x80;
    o->ipa[2].base = 0x80;
    o->ipa[2].level = 0x80;
    idx = rec[6] - 1;
    drug = ptype == 1 ? 0 : person_drug[idx];
    if ((o->ipa[0].dose = drug) && (o->role & 0x100CL) && drug > 0x80)
        drug = 0x80;
    o->ipa[1].dose = drug;
    o->ipa[2].dose = drug;
    stats = person_types[ptype].stats;
    stats |= (rec[3] - 1) << 5;
    o->stats = ptype == 1 ? 0L : stats;
    EaseStats(o);
    SetLegSpeed(o);
    if ((int32_t)o->role & 1)
        o->base_speed = o->top_speed = o->top_speed * 9 / 10;
    return 1;
}

short InitItem(unsigned char *rec, struct item *it)
{
    short itype;

    itype = rec[2] - 1;
    it->kind = 4;
    it->frame_base = 0;
    it->shown_frame = -1;
    it->type = item_types[itype];
    if ((it->ammo = max_ammo[it->type]) < 0)
        it->ammo = 0;
    it->flip = Random(0x100);
    return 1;
}

short InitObject(unsigned char *rec, struct item *p)
{
    struct item *it;
    short otype;

    if (rec[2] == 10) {
        for (it = items; it->kind; it++)
            ;
        if (it >= (struct item *)effect_pool)
            return 0;
        it->kind = 4;
        it->type = 0x14;
        it->sprite = 0x38;
        it->x = p->x;
        it->y = p->y;
        it->frame_base = 0;
        it->shown_frame = -1;
        it->ammo = 0;
        rec[3] = (uint32_t)((intptr_t)it - (intptr_t)items) / 34;
        return p->type = p->kind = 0;
    }
    if (rec[2] == 8 || rec[2] == 9) {
        switch (TILE_AT(p->y >> 8, (p->x >> 8))) {
        case 0x17:
        case 0x19:
            rec[2] = 8;
            p->sprite = 0x20;
            break;
        case 0x16:
        case 0x18:
            rec[2] = 9;
            p->sprite = 0x24;
            break;
        }
        p->link = (char *)&((struct static_obj *)statics)[rec[3]] - objects;
    }
    &items[1];
    if (rec[2] == 11)
        p->link = (short)(char *)&((struct static_obj *)statics)[rec[3]] - (short)objects;
    otype = rec[2] - 1;
    p->kind = 5;
    p->ammo = object_types[otype].hp;
    p->frame_base = object_types[otype].frame_base;
    p->shown_frame = -1;
    p->type = object_types[otype].type;
    p->flags |= object_types[otype].flags;
    return 1;
}

short InitVehicle(unsigned char *rec, struct vehicle *p)
{
    short vtype;

    vtype = rec[2] - 1;
    p->kind = 2;
    p->hp = vehicle_types[vtype].hp;
    p->frame_base = 0;
    p->shown_frame = -1;
    p->type = vehicle_types[vtype].type;
    p->top_speed = vehicle_types[vtype].top_speed;
    switch (TILE_AT(p->y >> 8, (p->x >> 8))) {
    case 24:
        p->dir = 0x20;
        return 1;
    case 25:
        p->dir = 0xe0;
        return 1;
    case 23:
        p->dir = 0x60;
        return 1;
    case 22:
        p->dir = 0xa0;
        return 1;
    case 11: case 12: case 13: case 14: case 15: case 16:
        while (0) ;
        break;
    default:
        p->top_speed = 0;
        break;
    }
    p->dir = (((uint32_t)((intptr_t)p - (intptr_t)vehicles) / 40 & 3) * 64);
    return 1;
}

struct route_rec { unsigned char x, y; unsigned short arg; unsigned char op, person, seq; };

short InitRouteNode(struct route_rec *rec, struct route_node *node)
{
    uint16_t idx;
    unsigned short next;
    struct obj *o;

    node->b7 = 0;
    idx = rec->op - 1;
    node->x = rec->x * 2;
    node->y = rec->y * 2;
    if (rec->seq == 1) {
        o = (struct obj *)((intptr_t)agents + rec->person * 88);
        o->route = o->route_start = (intptr_t)node - (intptr_t)objects;
        o->type = 1;
        o->flags &= ~0x1000;
    }
    if (next = FindRouteNode(rec->person, rec->seq + 1))
        node->next = (short)route_nodes + next * 8 - (short)objects;
    else
        node->next = 0;
    node->op = route_ops[idx];
    idx = rec->arg; /* stored little-endian: the original swapped the bytes it read */
    switch (node->op) {
    case 1:
        break;
    case 2:
        node->arg = (short)vehicles + idx * 40 - (short)objects;
        break;
    case 4: case 12: case 13:
        node->arg = (short)agents + idx * 88 - (short)objects;
        break;
    case 5:
        node->arg = route_args[idx];
        break;
    case 6:
        node->arg = (short)agents + idx * 88 - (short)objects;
        break;
    case 11:
        if (idx <= 4)
            node->arg = 0;
        else
            node->arg = (short)agents + idx * 88 - (short)objects;
        break;
    }
    return 1;
}

short FindRouteNode(char person, char seq)
{
    struct route_key *p;
    uint16_t i;

    p = mission_ptr;
    for (i = 0; i < 0x100; i++, p++)
        if (p->person == person && p->seq == seq)
            return i;
    return 0;
}

struct trigger_rec { unsigned char x; unsigned char y; unsigned char kind; char n; };

void InitTimers(struct trigger_rec *src, unsigned short count, struct trigger_rec *dst)
{
    unsigned short i;
    unsigned short kind;
    char c;
    uint32_t ticks;

    for (i = 0; i < count; i++, src++, dst++) {
        kind = src->kind;
        dst->kind = kind;
        dst->x = src->x;
        dst->y = src->y;
        switch (kind) {
        case 3:
            if ((c = src->n) > 0) {
                dst->n = c;
                break;
            }
            dst->n = 0;
            break;
        case 4:
            ticks = src->n;
            ticks *= refresh_hz * 60L;
            if (ticks > 0xffff)
                ticks = 0xffff;
            *(unsigned short *)dst = ticks;
            dst->n = 0;
            break;
        }
    }
}

struct objective_rec { unsigned char x, y, id_lo, id_hi, kind, b5; };

void InitObjectives(struct objective_rec *rec, unsigned short count, struct goal *objv)
{
    unsigned short i;
    uint16_t idx;
    struct obj *o;

    for (i = 0; i < count; i++, rec++, objv++) {
        objv->done = 0;
        if (!rec->kind) /* (unsigned)(kind - 1) < 0: Sierra tested the borrow */
            continue;
        idx = rec->kind - 1;
        objv->kind = objective_kinds[idx];
        objv->x = rec->x * 256 + 0x80;
        objv->y = rec->y * 256 + 0x80;
        idx = (rec->id_hi << 8) + rec->id_lo;
        switch (objv->kind) {
        case 1:
            o = agents;
            o = (struct obj *)((intptr_t)o + (uint32_t)idx * 88);
            o->role |= 0x8000;
            objv->id = (char *)o - objects;
            break;
        case 2: case 3:
            objv->id = (short)agents + idx * 88 - (short)objects;
            break;
        case 5:
            objv->id = (short)items + idx * 34 - (short)objects;
            break;
        case 14: case 15:
            objv->id = (short)vehicles + idx * 40 - (short)objects;
            break;
        case 17:
            if ((idx = ((struct static_rec *)(intptr_t)&static_recs[(uint32_t)idx])->item) == 0)
                objv->kind = 0;
            else
                objv->id = (short)items + idx * 34 - (short)objects;
            break;
        case 10: case 11: case 16: case 18: case 19:
            objv->id = 0;
            break;
        }
    }
}

void LoadMission(uint16_t pmission)
{
    uint16_t mission = pmission;
    struct mapdesc *desc;
    short pal;

    desc = (struct mapdesc *)((int32_t)(short)(mission * 24) + (char *)map_descs);
    if (mission == 51 && !strcmp("MAPDATA", dev_map_magic))
        desc = (struct mapdesc *)dev_map_desc;
    map_tiles = desc->a;
    map_packed = desc->b;
    map_blocks = desc->c;
    tile_map = desc->d;
    mission_packed = desc->e;
    map_palette = desc->f;
    scenery_id = desc->g;
    if (mission == 51) {
        pal = Random(8) + 1;
        if (pal == 3)
            pal++;
        map_palette = pal;
    }
    mission_idx = mission - 1L;
    MemClear(effect_pool, 0x700L);
    MemClear(agents, 0x2c00L);
    MemClear(items, 0x1100L);
    MemClear(statics, 0x340L);
    MemClear(vehicles, 0x500L);
    MemClear(triggers, 0x80L);
    MemClear(route_nodes, 0x800L);
    MemClear(objectives, 0x60L);
    &objectives[1];
    Unpack(rom + map_packed + 2, ROM16(map_packed), map_buf);
    mission_ptr = UnpackToBuffer(rom + mission_packed + 2, ROM16(mission_packed));
    cam_min_y = scroll_min_y = cam_min_x = scroll_min_x = 0;
    scroll_max_x = 0x98;
    cam_max_x = 0x4c0;
    scroll_max_y = 0x94;
    cam_max_y = 0x250;
    map_min_y = map_min_x = 0x70;
    map_max_y = map_max_x = 0x5f90L;
    mission_ptr = (struct route_key *)((char *)mission_ptr + 4);
    SpawnFromList(mission_ptr, 7, 0x80, 2, agents, 0x58, InitPerson);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x380);
    SpawnFromList(mission_ptr, 4, 0x80, 2, items, 0x22, InitItem);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x200);
    static_recs = (struct static_rec *)mission_ptr;
    SpawnFromList(mission_ptr, 4, 0x20, 2, statics, 0x1a, InitObject);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x80);
    SpawnFromList(mission_ptr, 4, 0x20, 2, vehicles, 0x28, InitVehicle);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x80);
    InitTimers(mission_ptr, 0x20, triggers);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x80);
    SpawnFromList(mission_ptr, 8, 0x100, 4, route_nodes, 8, InitRouteNode);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x800);
    ram_A7DA = 0xb;
    ram_A7D6 = 0;
    InitObjectives(mission_ptr, 8, objectives);
    mission_ptr = (struct route_key *)((char *)mission_ptr + 0x30);
}

void LinkPool(intptr_t pool, unsigned short stride, uint16_t n)
{
    uint16_t i;

    for (i = 0; i < n; i++, pool += stride)
        if (((struct obj *)pool)->kind)
            LinkObject((struct obj *)pool, ((struct obj *)pool)->x, ((struct obj *)pool)->y);
}

void RebuildGrid(void)
{
    int32_t unused;
    MemClear(&grid[-192], 0x4B00L);
    LinkPool(statics, 26, 32);
    LinkPool(items, 34, 128);
    LinkPool(agents, 88, 128);
    LinkPool(vehicles, 40, 32);
}

void PickUpCellItems(void)
{
    struct obj *person;
    struct obj *it;
    struct obj *last;
    unsigned short id;
    uint32_t weight;
    intptr_t q;
    struct obj *prev;

    for (person = agents; person < (struct obj *)vehicles; person++) {
        if (person->kind == 1) {
            for (id = grid[((person->y & 0x7F00) >> 3) * 3 + (person->x >> 8)]; id; id = it->next) {
                it = (struct obj *)(objects + id);
                if (it->kind == 4 && !it->u.item.owner) {
                    id = 0;
                    it->role = id;
                    if (person->items) {
                        id++;
                        q = (intptr_t)objects + person->items;
                        last = (struct obj *)q;
                        while (last->role) {
                            prev = last;
                            last = (struct obj *)(objects + prev->role);
                            id++;
                        }
                        if (id < 8) {
                            it->u.item.prev = (intptr_t)last - (intptr_t)objects;
                            last->role = (intptr_t)it - (intptr_t)objects;
                        }
                    } else {
                        it->u.item.prev = (intptr_t)person - (intptr_t)objects;
                        person->items = (intptr_t)it - (intptr_t)objects;
                    }
                    if (id < 8) {
                        it->flags |= 0x80;
                        it->u.item.owner = (intptr_t)person - (intptr_t)objects;
                    }
                }
            }
            if ((int32_t)person->role & 0x1000) {
                weight = CarriedWeight(person);
                if (weight > 1000 && !(person->stats & 0x18L))
                    person->stats |= 8;
                if (weight > 3000 && !(person->stats & 6L))
                    person->stats |= 2;
                SetLegSpeed(person);
            }
        }
    }
}

void ChooseCamera(void)
{
    struct obj *p1 = focus_obj;
    struct obj *p2;
    short ax, ay, bx, by, visible;

    if (two_players) {
        p2 = focus_obj2;
        if (p2->hp < 0) {
            view_x = (p1->x >> 4) - 160;
            view_y = (p1->y >> 5) - 96;
            return;
        }
        if (p1->hp < 0) {
            view_x = (p2->x >> 4) - 160;
            view_y = (p2->y >> 5) - 96;
            return;
        } else {
            ax = (p1->x >> 4) - 160;
            ay = (p1->y >> 5) - 96;
            bx = (p2->x >> 4) - 160;
            by = (p2->y >> 5) - 96;
            visible = (uint16_t)(ax - cam_x + 160 + view_ex) <= 480 + 2 * view_ex && (uint16_t)(ay - cam_y + 88 + view_above) <= 264 + view_above + view_below - 48 ? 1 : 0;
            visible += (uint16_t)(bx - cam_x + 160 + view_ex) <= 480 + 2 * view_ex && (uint16_t)(by - cam_y + 88 + view_above) <= 264 + view_above + view_below - 48 ? 2 : 0;
            switch (visible) {
            case 0:
                if ((int32_t)Distance((int32_t)ax - cam_x, (int32_t)ay - cam_y) <= (int32_t)Distance((int32_t)bx - cam_x, (int32_t)by - cam_y)) {
                    view_x = ax;
                    view_y = ay;
                } else {
                    view_x = bx;
                    view_y = by;
                }
                return;
            case 1:
                view_x = ax;
                view_y = ay;
                return;
            case 2:
                view_x = bx;
                view_y = by;
                return;
            case 3:
                ax += bx;
                ax /= 2;
                view_x = ax;
                ay += by;
                ay /= 2;
                view_y = ay;
                return;
            }
        }
        return;
    }
    view_x = (p1->x >> 4) - 160;
    view_y = (p1->y >> 5) - 96;
}

void SetLegSpeed(struct obj *p)
{
    switch ((p->stats & 6L) >> 1) {
    case 0:
        p->top_speed = 43;
        p->base_speed = 43;
        break;
    case 1:
        p->top_speed = 50;
        p->base_speed = 50;
        break;
    case 2:
        p->top_speed = 57;
        p->base_speed = 57;
        break;
    case 3:
        p->top_speed = 64;
        p->base_speed = 64;
        break;
    }
}

short CompactRoster(void)
{
    unsigned short i, j, k;

    for (i = 0; i < 4; i++)
        if (team_rec[0].roster[squad[i]].status < 0)
            squad[i] = 18;
    for (i = 0; i < 4; i++) {
        if (team_rec[0].roster[i].status < 0) {
            for (j = i + 1; j < 18; j++)
                if (team_rec[0].roster[j].status >= 0)
                    break;
            if (j >= 18)
                return;
            MemCopy(&team_rec[0].roster[j], &team_rec[0].roster[i], (19L - j) * 40);
            j -= i;
            &team_rec[0].roster[i - 1];
            for (k = 19 - j; k < 18; k++)
                MemCopy(&team_rec[0].roster[18], &team_rec[0].roster[k], 40L);
            for (k = 0; k < 4; k++)
                if (squad[k] < 18 && squad[k] > i)
                    squad[k] -= j;
        }
    }
}
