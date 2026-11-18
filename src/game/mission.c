#include "syn.h"
#include "mission_load.h"
#include "main.h"
#include "mission.h"
#include "game.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "map_screen.h"
#include "equip.h"
#include "research.h"
#include "maths.h"
#include "util.h"

void InitWalkPhases(void)
{
    struct obj *p;

    for (p = agents; p < agents + 128; p++)
        p->tick_phase = (p - agents) & 1;
}

short ResetMissionResults(void)
{
    unsigned short i;

    mission_score = 0;
    civilian_kills = 0;
    enforcer_kills = 0;
    guard_kills = 0;
    other_kills = 0;
    enemy_kills = 0;
    spare_kills = 0;
    friendly_kills = 0;
    game_flags = 1;
    persuaded = 0;
    shots_hit = 0;
    shots_fired = 0;
    mission_time = 0;
    new_agents = 0;
    ram_B5E6 = 1;
    ram_B5D8 = 1;
    ram_B5C8 = 1;
    objective_msg = 0;
    ram_A9F8 = 16;
    ram_AC52 = 7;
    i = 0;
    ram_A9DE = i;
    do {
        ram_B600[i] = 0;
        i++;
    } while (i < 8);
    sel_count = 0;
    MemClear(sel_list, 0x208L);
}

short ClearSpareAgent(void)
{
    short i;
    uint16_t j;

    i = 18;
    team_rec[0].roster[i].squad = 0;
    team_rec[0].roster[i].mods = 0;
    team_rec[0].roster[i].status = -1;
    team_rec[0].roster[i].name = -1;
    for (j = 0; j < 8; j++) {
        team_rec[0].roster[i].weapons[j].ammo = 0;
        team_rec[0].roster[i].weapons[j].type = 0;
    }
}

short GameSetup(void)
{
    unsigned short c, slot, j;
    char unused[4];

    c = 0;
    do {
        syndicates[c].team = c;
        syndicates[c].op = 0;
        syndicates[c].a6 = rng_seed;
        syndicates[c].aA = 0;
        syndicates[c].arg0 = 0;
        syndicates[c].arg1 = 0;
        syndicates[c].arg2 = 0;
        if (c == 0) {
            team_rec[c].b13 = 0;
            team_rec[c].control = 1;
        } else {
            team_rec[c].b13 = 0;
            team_rec[c].control = 2;
        }
        team_rec[c].colour = team_rec[c].b12 = c;
        team_rec[c].day_ticks = 0;
        team_rec[c].day = 1;
        team_rec[c].year = 0x55;
        if (cheat_funds)
            team_rec[c].cash = 100000000L;
        else
            team_rec[c].cash = 30000L;
        team_rec[c].wE = 0;
        team_rec[c].sel_agent = 0;
        team_rec[c].first_agent = c * 8;
        team_rec[c].b13 = 0;
        team_rec[c].name[0] = 0;
        slot = 0;
        do {
            if (slot < 8) {
                team_rec[c].roster[slot].mods = slot & 1;
                team_rec[c].roster[slot].status = 0x10;
                team_rec[c].roster[slot].name = FreeAgentName();
            } else {
                team_rec[c].roster[slot].mods = 0;
                team_rec[c].roster[slot].status = -1;
                team_rec[c].roster[slot].name = -1;
            }
            if (slot < 4) {
                team_rec[c].roster[slot].squad = slot + 1;
                squad[slot] = slot;
            } else
                team_rec[c].roster[slot].squad = 0;
            {
                j = 0;
            jl:
                team_rec[c].roster[slot].weapons[j].ammo = 0;
                team_rec[c].roster[slot].weapons[j].type = 0;
                j++;
                if (j < 8) goto jl;
            }
            if (slot < 8) {
                team_rec[c].roster[slot].weapons[0].type = 2;
                ((char *)&cheat_funds)[0] + ((char *)&cheat_funds)[1];
                team_rec[c].roster[slot].weapons[0].ammo = pistol_ammo;
            }
            slot++;
        } while (slot < 0x13);
        c++;
    } while (c < 1);
    c = 0;
    do {
        if (debug_own_all && c)
            territories[c].owner = 0;
        else
            territories[c].owner = Random(7) + 1;
        territories[(short)c].unrest = 0;
        territories[c].population = ((unsigned short)Random(20) + 40L) * 1000000;
        territories[c].tax = 0x1e;
        territories[c].new_tax = 0x1e;
        c++;
    } while (c != 0x32);
    c = 0;
    do {
        if (cheat_funds)
            mod_research[c] = 0x960;
        else
            mod_research[c] = mod_research_init[c];
        c++;
    } while (c < 0x12);
    c = 0;
    do {
        if (cheat_funds) {
            if (weapon_table[(short)c].name == 0xfe)
                continue;
            ((short *)weapon_research)[c] = 0x960;
        } else {
            ((char *)&cheat_funds)[0] + ((char *)&cheat_funds)[1];
            ((short *)weapon_research)[c] = (&weapon_research_init[0])[c];
        }
        weapon_avail[c] = weapon_avail_init[c];
    } while (++c < 0x14);
    MemClear(&research, 0x1ecL);
    research_funds = -1;
    research.state = 2;
}

void RecruitStub()
{
    char buf[8];
}

void SaveMissionAgents(short pteam)
{
    short team = pteam;
    unsigned char wtype;
    unsigned short i, n, k, id;
    struct obj *agent, *other;
    unsigned char saved[8];
    int32_t u;

    ClearSpareAgent();
    u = (&shots_hit)[1] - (&shots_hit)[0];
    i = 0;
    do {
        if (team_rec[team].roster[i].squad) {
            u = (&shots_hit)[1] - (&shots_hit)[0];
            agent = agents + (team_rec[team].first_agent + team_rec[team].roster[i].squad) - 1;
            id = (uint16_t)((intptr_t)agent - (intptr_t)objects);
            if (game_flags & 2) {
                for (other = agents; other < agents + 128; other++) {
                    if (other->leader == id && !(other->flags & 0x10)) {
                        if ((int32_t)other->role & 1) {
                            team_rec[team].cash += 0x32;
                            other->leader = 0;
                            RecruitStub(other, team);
                            persuaded++;
                        } else if ((int32_t)other->role & 8) {
                            team_rec[team].cash += 0x96;
                            other->leader = 0;
                            RecruitStub(other, team);
                            persuaded++;
                        } else if ((int32_t)other->role & 4) {
                            team_rec[team].cash += 0x96;
                            other->leader = 0;
                            RecruitStub(other, team);
                            persuaded++;
                        } else if ((int32_t)other->role & 0x10) {
                            team_rec[team].cash += 0x12c;
                            other->leader = 0;
                            RecruitStub(other, team);
                            persuaded++;
                        } else if ((int32_t)other->role & 2) {
                            other->leader = 0;
                            persuaded++;
                            if (other->hp >= 0) {
                                n = 0;
                                do {
                                    if (team_rec[team].roster[n].name == 0xff) {
                                        new_agents++;
                                        team_rec[team].roster[n].mods = other->stats;
                                        team_rec[team].roster[n].status = 0x10;
                                        team_rec[team].roster[n].name = FreeAgentName();
                                        k = 0;
                                        do {
                                            team_rec[team].roster[n].weapons[k].type = 0;
                                            team_rec[team].roster[n].weapons[k].ammo = 0;
                                            k++;
                                        } while (k < 8);
                                        break;
                                    }
                                    n++;
                                } while (n < 0x12);
                            }
                            RecruitStub(other, team);
                        }
                    }
                }
            }
            if (agent->hp < 0) {
                team_rec[team].roster[i].w6 = 0;
                team_rec[team].roster[i].mods = 0;
                team_rec[team].roster[i].squad = 0;
                team_rec[team].roster[i].status = -1;
                team_rec[team].roster[i].name = -1;
                k = 0;
                do {
                    team_rec[team].roster[i].weapons[k].type = 0;
                    team_rec[team].roster[i].weapons[k].ammo = 0;
                    k++;
                } while (k < 8);
            } else {
                team_rec[team].roster[i].status = 0x10;
                team_rec[team].roster[i].mods = agent->stats;
                if (game_flags & 4) {
                    k = 0;
                    do {
                        other = (struct obj *)&team_rec[team].roster[i].weapons[k];
                        saved[k] = ((struct slot *)other)->type;
                        ((struct slot *)other)->type = 0;
                        ((struct slot *)other)->ammo = 0;
                        k++;
                    } while (k < 8);
                    k = agent->items;
                    n = 0;
                    while (k && n < 8) {
                        other = (struct obj *)((intptr_t)objects + k);
                        wtype = other->type;
                        if (wtype && wtype < 0x14) {
                            id = 0;
                            do {
                                if (saved[id] == wtype) {
                                    saved[id] = 0;
                                    break;
                                }
                                id++;
                            } while (id < 8);
                            if (id < 8) {
                                if (wtype == 0x11)
                                    team_rec[team].roster[i].weapons[n].ammo = max_ammo[wtype];
                                else
                                    team_rec[team].roster[i].weapons[n].ammo = other->hp;
                                team_rec[team].roster[i].weapons[n].type = wtype;
                                n++;
                            }
                        }
                        k = other->role;
                    }
                } else if (game_flags & 2) {
                    k = 0;
                    do {
                        other = (struct obj *)&team_rec[team].roster[i].weapons[k];
                        ((struct slot *)other)->type = 0;
                        ((struct slot *)other)->ammo = 0;
                        k++;
                    } while (k < 8);
                    k = agent->items;
                    n = 0;
                    while (k && n < 8) {
                        other = (struct obj *)((intptr_t)objects + k);
                        wtype = other->type;
                        if (wtype < 0x14) {
                            if (wtype == 0x11)
                                team_rec[team].roster[i].weapons[n].ammo = max_ammo[wtype];
                            else
                                team_rec[team].roster[i].weapons[n].ammo = other->hp;
                            team_rec[team].roster[i].weapons[n].type = wtype;
                            n++;
                        }
                        k = other->role;
                    }
                } else if (game_flags & 8)
                    ;
            }
        }
        i++;
    } while (i < 0x12);
    if (shots_hit > shots_fired)
        shots_hit = shots_fired;
    ClearSpareAgent();
}

void ResetSyndicatePersons(short team, short flags)
{
    unsigned short i, j;
    struct obj *agent;
    short used[8];

    for (i = 0; i < 8; i++)
        used[i] = 0;
    for (j = 0; j < 4; j++)
        for (i = 0; i < 8; i++)
            agent_items[j][i] = 0;
    for (i = 0; i < 4; i++) {
        if (team_rec[team].roster[squad[i]].squad == 0) {
            agent = agents + (team_rec[team].first_agent + (int32_t)i);
            agent->x + agent->y;
            agent->kind = 0;
            agent->type = 0;
            agent->faction = 0;
            agent->hp = -1;
            UnlinkObject(agent);
        }
    }
    for (j = 0; j < 18; j++) {
        if (team_rec[team].roster[j].squad) {
            team_rec[team].roster[j].name + team_rec[team].roster[j].squad;
            agent = agents + (team_rec[team].first_agent + team_rec[team].roster[j].squad) - 1;
            used[team_rec[team].roster[j].squad - 1] = 1;
            i = agent->items;
            while (i != 0) {
                struct obj *it;

                it = (struct obj *)((intptr_t)objects + i);
                i = it->role;
                FreeObject(it);
            }
            agent->items = 0;
            agent->stats = team_rec[team].roster[j].mods;
            team_rec[team].roster[j].name + team_rec[team].roster[j].squad;
            agent->hp = team_rec[team].roster[j].status;
            team_rec[team].roster[j].name + team_rec[team].roster[j].squad;
            agent->type = 0;
            agent->events = 0;
            agent->flags &= 0xff67;
            agent->role = flags | 0x400;
            SetLegSpeed(agent);
            for (i = 0; i < 8; i++)
                if (*(unsigned short *)&team_rec[team].roster[j].weapons[i].type > 0)
                    agent_items[j][i] = SpawnWeapon(agent, team_rec[team].roster[j].weapons[i].type, team_rec[team].roster[j].weapons[i].ammo);
        }
    }
}

struct item *SpawnWeapon(struct obj *owner, unsigned short wtype, short ammo)
{
    struct item *w;

    w = AllocItem(owner->x, owner->y);
    if (w) {
        w->shown_frame = -1;
        w->type = wtype;
        w->dir = 0;
        w->ammo = ammo;
        w->frame_base = 0;
        w->sprite = (wtype != 17 ? wtype : 13L) * 4;
        AttachItem(w, owner);
    }
    return w;
}

void ClearMissionRam(void)
{
    MemClear(&rng_seed, mission_ram_end - (char *)&rng_seed);
}

void StubF604(void)
{
}

short FindPoolEnds(void)
{
    struct obj *p;
    struct vehicle *q;
    struct static_obj *r;

    agents_end = (struct obj *)vehicles;
    vehicles_end = (struct vehicle *)statics;
    statics_end = (struct static_obj *)items;
    for (p = agents + 127; p >= agents; p--) {
        if (p->kind)
            break;
        agents_end = p;
    }
    for (q = (struct vehicle *)vehicles + 31; q >= (struct vehicle *)vehicles; q--) {
        if (q->kind)
            break;
        vehicles_end = q;
    }
    for (r = (struct static_obj *)statics + 31; r >= (struct static_obj *)statics; r--) {
        if (r->kind)
            break;
        statics_end = r;
    }
}

short ResetMissionState(void)
{
    char buf[28];

    ram_A9FC = 0;
    ram_B2F2 = ram_B5CC + 6;
    ram_B376 = ram_B5F8 = ram_B38C = 0;
    FindPoolEnds();
    wind_dir = wind_speed = 16;
    ram_A862 = 20;
    ram_A860 = 0xD48;
    ram_A865 = 1;
    ram_A866 = 40;
    ram_A867 = 10;
    wind_dx = (sin_table[wind_dir] * wind_speed) >> 8;
    wind_dy = (cos_table[wind_dir] * wind_speed) >> 8;
}

void StartMission(short mission)
{
    char buf[8];

    cur_mission = mission;
    LoadMission(cur_mission);
    ResetMissionState();
    InitWalkPhases();
}

struct effect *AllocEffect(short x, short y)
{
    struct effect *p;

    for (p = effect_pool; p < effect_pool + 64; p++)
        if (!p->kind) {
            p->kind = 3;
            p->x = x;
            p->y = y;
            p->flags = 0;
            p->anim = 0;
            p->shown_frame = -1;
            LinkObject(p, p->x, p->y);
            return p;
        }
    return 0;
}

struct item *AllocItem(short x, short y)
{
    struct item *p;

    for (p = items; p < items + 128; p++)
        if (!p->kind || p->kind >= 6) {
            MemClear(p, sizeof(struct item));
            p->kind = 4;
            p->x = x;
            p->y = y;
            LinkObject(p, p->x, p->y);
            return p;
        }
    return 0;
}

struct item *AllocItemRec(void)
{
    struct item *p;

    for (p = items; p < items + 128; p++)
        if (!p->kind || p->kind >= 6) {
            MemClear(p, sizeof(struct item));
            return p;
        }
    return 0;
}
