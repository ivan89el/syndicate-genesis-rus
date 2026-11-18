#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "gfx.h"
#include "maths.h"

short PrintPrompt(char *a_txt, char *c_txt, short plain)
{
    char buf[40];

    if (!a_txt && !c_txt)
        return;
    if ((a_txt && !clock.b8) || !c_txt)
        sprintf(buf, "A:%s", a_txt);
    else if (plain)
        sprintf(buf, "%s", c_txt);
    else
        sprintf(buf, "C:%s", c_txt);
    PrintAt((110 - strlen(buf) * 8) / 2 + 0xce, 0x88, 0x30, buf);
}

short DrawAgentPanels(void)
{
    unsigned short i;
    uint16_t agent;
    short y;

    for (i = 0; i < 4; i++) {
        agent = squad[i];
        if (team_rec[0].roster[agent].status >= 0) {
            DrawAgentMods(i, team_rec[0].roster[agent].mods);
            y = team_rec[0].roster[agent].mods + team_rec[0].roster[agent].w6;
            DrawAgentWeapons(i, (char *)((struct agent_rec *)team_rec + agent) + 0x42);
        } else
            ClearAgentPanel(i);
    }
}

short DrawAgentMods(short panel, uint16_t mods)
{
    uint16_t lvl;

    lvl = mods & 0x60;
    if (lvl)
        DrawChestMod(panel, lvl >> 5);
    lvl = mods & 0x18;
    if (lvl)
        DrawArmsMod(panel, lvl >> 3);
    lvl = mods & 6;
    if (lvl)
        DrawLegsMod(panel, lvl >> 1);
    lvl = mods & 0x180;
    if (lvl)
        DrawHeartMod(panel, lvl >> 7);
    lvl = mods & 0x1800;
    if (lvl)
        {
        lvl >>= 11;
        DrawEyesMod(panel, lvl);
    }
    mods &= 0x600;
    if (mods)
        {
        mods >>= 9;
        DrawBrainMod(panel, mods);
    }
}

void DrawAgentWeapons(short panel, struct slot *slots)
{
    int32_t unused;
    uint16_t i;

    for (i = 0; i < 8; i++)
        DrawPanelWeapon(panel, i, (short)slots[i].type);
}

short PrintHeading(unsigned char name, char right)
{
    char *s;
    uint16_t x;

    s = agent_names[name];
    if (!right) {
        TextColor(8, 1);
        PrintAt((11 - strlen(s)) / 2 + 4, 4, 8, s);
    } else {
        x = (110 - strlen(s) * 8) / 2;
        TextColor(8, 1);
        PrintAt((short)((x + 0xceL) / 8), 4, 8, s);
    }
}

short PrintModNames(uint16_t pmods)
{
    uint16_t mods = pmods;
    uint16_t lvl;

    (&body_shown)[1] = (mods & 1) ? 1 : 0;
    if ((&body_shown)[1] != (&body_shown)[0])
        return;
    ClearModDisplay();
    lvl = mods & 0x1800;
    if (lvl) {
        lvl >>= 11;
        PrintAt(0x7a, 0x3a, 0x20, mod_names[lvl + 11][language]);
        ShowEyesMod(lvl);
    }
    lvl = mods & 0x600;
    if (lvl) {
        lvl >>= 9;
        PrintAt(0x7a, 0x2d, 0x20, mod_names[lvl + 14][language]);
        ShowBrainMod(lvl);
    }
    lvl = mods & 6;
    if (lvl) {
        lvl >>= 1;
        PrintAt(0x7a, 0x6e, 0x20, mod_names[lvl - 1][language]);
        ShowLegsMod(lvl);
    }
    lvl = mods & 0x18;
    if (lvl) {
        lvl >>= 3;
        PrintAt(0x7a, 0x61, 0x20, mod_names[lvl + 2][language]);
        ShowArmsMod(lvl);
    }
    lvl = mods & 0x60;
    if (lvl) {
        lvl >>= 5;
        PrintAt(0x7a, 0x54, 0x20, mod_names[lvl + 5][language]);
        ShowChestMod(lvl);
    }
    mods &= 0x180;
    if (mods) {
        mods >>= 7;
        PrintAt(0x7a, 0x47, 0x20, mod_names[mods + 8][language]);
        ShowHeartMod(mods);
    }
}

short DrawWeaponSlots(struct slot *slots)
{
    unsigned short i, wtype;
    short bar, ammo;

    if (body_wanted != body_shown)
        return;
    for (i = 0; i < 8; i++) {
        wtype = slots[i].type;
        if (weapon_uses_ammo[wtype]) {
            bar = ((short *)max_ammo)[wtype] + 1;
            ammo = slots[i].ammo;
            if (ammo < 0 || bar <= 0)
                bar = 0;
            else {
                bar = (ammo + 1) * 12 / bar + 1;
                if (bar > 12)
                    bar = 12;
            }
        } else
            bar = 0;
        if (i == slot_sel && clock.b6)
            wtype = 0;
        DrawWeaponSlot(i, wtype);
    }
}

short DrawAgentRoster(void)
{
    unsigned short i;
    short y;
    unsigned short j;
    short color;
    char buf[40];

    list_count = 0x12;
    y = 0x39;
    i = 0;
    do {
        color = (i == list_sel - 1 && focus_list) ? 0x20 : 0x28;
        for (j = 0; j < 4; j++) {
            if (i == squad[j] && team_rec[0].roster[squad[j]].squad) {
                sprintf(buf, "%d", j + 1);
                PrintAt(0x12e, y, color, buf);
            }
        }
        if (team_rec[0].roster[i].status > -1)
            PrintAt(0xd8, y, color, agent_names[team_rec[0].roster[(short)i].name]);
        else
            PrintAt(0xd8, y, color, txt_empty[language]);
        y += 6;
        i++;
    } while (i < 0x12);
}

short ToggleSquadMember(unsigned char cryo, unsigned char slot)
{
    unsigned short i;

    if (!InSquad(cryo)) {
        if (team_rec[0].roster[cryo - 1].status > -1) {
            if (team_rec[0].roster[squad[slot]].squad)
                squad_size--;
            team_rec[0].roster[squad[slot]].squad = 0;
            squad[slot] = cryo - 1;
            team_rec[0].roster[squad[slot]].squad = slot + 1;
            squad_size++;
        }
    } else {
        i = 0;
        do {
            if (squad[i] == cryo - 1)
                break;
            i++;
        } while (i < 4);
        if (i == 4)
            return;
        squad[i] = 0x12;
        if (team_rec[0].roster[cryo - 1].squad)
            squad_size--;
        team_rec[0].roster[cryo - 1].squad = 0;
    }
}

short DrawAgentPortrait(unsigned char cryo)
{
    unsigned short slot;
    short female;
    unsigned short hash;
    intptr_t q;
    int32_t r;
    short vz_;
    char buf[44];

    {
        unsigned char *s;

        s = (unsigned char *)agent_names[team_rec[0].roster[cryo - 1].name];
        hash = 0;
        while (*s) {
            hash = (hash >> 12) + (hash << 4);
            hash += *s++;
        }
        female = ((int32_t)team_rec[0].roster[cryo - 1].mods & 1) ? 1 : 0;
        if (InSquad(cryo)) {
            slot = 0;
            do {
                if (squad[slot] == cryo - 1)
                    break;
                slot++;
            } while (slot < 4);
        } else
            slot = 4;
        DTOGGLE(female, hash);
        r = female; q = slot < 4 ? (int32_t)slot : -1L;
        DrawPortrait(female, hash, (short)q);
    }
}

short RefillAmmo(uint16_t pslot)
{
    unsigned short cost;
    uint16_t i;
    uint16_t slot = pslot;

    i = 0;
    do {
        if (team_rec[0].roster[squad[slot]].weapons[i].type != 0
            && team_rec[0].roster[squad[slot]].weapons[i].ammo < max_ammo[team_rec[0].roster[squad[slot]].weapons[i].type]
            && weapon_research[team_rec[0].roster[squad[slot]].weapons[i].type - 1] == 0x960) {
            cost = (max_ammo[team_rec[0].roster[squad[slot]].weapons[i].type] - (int32_t)team_rec[0].roster[squad[slot]].weapons[i].ammo) * ammo_cost[team_rec[0].roster[squad[slot]].weapons[i].type];
            if (cost <= funds) {
                funds -= cost;
                team_rec[0].roster[squad[slot]].weapons[i].ammo = max_ammo[team_rec[0].roster[squad[slot]].weapons[i].type];
            }
        }
        i++;
    } while (i < 8);
}

short PrintCash(void)
{
    char buf[40];
    uint16_t x;
    short y;

    sprintf(buf, "%d", funds);
    x = (110 - strlen(&buf[0]) * 8) / 2;
    y = ((char *)&funds)[0] + ((char *)&funds)[1];
    TextColor(8, (focus_info || focus_list) ? 1 : 2);
    PrintAt((short)((x + 0xceL) / 8), 4, 8, buf);
}

short NthResearched(unsigned short kind, short num, char flag)
{
    char left;
    unsigned short count;
    short i;

    count = 0;
    left = num - 1;
    if (left < kind) {
        switch (kind) {
        case 0x14:
            for (i = 0; left > -1; i++) {
                if (++count > kind)
                    break;
                if (!flag) {
                    if (weapon_research[i] == 0x960)
                        left--;
                } else if (weapon_research[i] >= 0 && weapon_research[i] < 0x960)
                    left--;
            }
            break;
        case 0x12:
            for (i = 0; left > -1; i++) {
                if (++count > kind)
                    break;
                if (!flag) {
                    if (mod_research[i] == 0x960)
                        left--;
                } else if (mod_research[i] >= 0 && mod_research[i] < 0x960)
                    left--;
            }
            break;
        }
        if (count > kind)
            count = 0;
    }
    return count;
}

short PrintShopInfo(unsigned char kind, unsigned char pid)
{
    register unsigned char id = pid;
    unsigned short y;
    char buf[40];
    short u;

    u = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];

    if (!id)
        return;
    if (kind == 2) {
        DrawWeaponIcon(id);
        sprintf(buf, "%s", weapon_names[weapon_table[id - 1].name][language]);
        y = (110 - strlen(buf) * 4) / 2;
        PrintAt(y + 0xCEL, 0x2c, 0x20, buf);
        y = 0x77;
        PrintAt(0xde, y, 0x20, txt_cost[language]);
        sprintf(buf, ":%d", weapon_table[id - 1].cost);
        PrintAt(0x106, y, 0x20, buf);
        y += 8;
        if (weapon_uses_ammo[id]) {
            PrintAt(0xde, y, 0x20, txt_ammo[language]);
            sprintf(buf, ":%d", weapon_table[id - 1].ammo + 1);
            PrintAt(0x106, y, 0x20, buf);
            y += 8;
        }
        PrintAt(0xde, y, 0x20, txt_range[language]);
        sprintf(buf, ":%d", weapon_table[id - 1].range);
        PrintAt(0x106, y, 0x20, buf);
        y += 8;
        if (weapon_uses_ammo[id]) {
            PrintAt(0xde, y, 0x20, txt_shot[language]);
            sprintf(buf, ":%d", weapon_table[id - 1].shot);
            PrintAt(0x106, y, 0x20, buf);
            y += 8;
        }
    } else {
        y = (110 - strlen(mod_names[mod_table[id - 1].name][language]) * 4) / 2;
        PrintAt(y + 0xCEL, 0x2c, 0x20, mod_names[mod_table[id - 1].name][language]);
        PrintAt(0xde, 0x38, 0x20, txt_cost[language]);
        sprintf(buf, ":%d", mod_table[id - 1].cost);
        PrintAt(0x106, 0x38, 0x20, buf);
        if (&mod_descriptions[mod_table[id - 1].desc]) {
            char *desc;
            TextCursor(0xd0, 0x46);
            u = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
            desc = mod_descriptions[mod_table[id - 1].desc][language];
            while (*desc) {
                desc = PrintWrap(0x20, desc, 0x1a);
                PutChar(0x20, 0xd);
                text_y--;
            }
        }
    }
}

short ListMods(void)
{
    short i, y, color;

    y = 44;
    i = 0;
    list_count = i;
    for (; mod_table[i].name != 0xff; i++) {
        if (mod_research[i] == 0x960) {
            list_count++;
            color = (list_count == list_sel && focus_list) ? 0x20 : 0x28;
            PrintAt(0xd8, y, color, mod_names[mod_table[i].name][language]);
            y += 6;
        }
    }
}

short ListWeapons(void)
{
    short i, y, color;

    y = 44;
    i = 0;
    list_count = i;
    for (; weapon_table[i].name != 0xff; i++) {
        if (weapon_research[i] == 0x960) {
            list_count++;
            color = (list_count == list_sel && focus_list) ? 0x20 : 0x28;
            PrintAt(0xd8, y, color, weapon_names[mod_table[i].name][language]);
            y += 7;
        }
    }
}

short ListCarriedWeapons(struct slot *slots)
{
    uint16_t i;
    short wtype;
    short y, color;

    y = 45;
    i = 0;
    list_count = i;
    do {
        wtype = slots[i].type;
        if (!wtype)
            break;
        list_count++;
        color = (list_count == list_sel && focus_list) ? 0x20 : 0x28;
        PrintAt(0xd8, y, color, weapon_names[weapon_table[wtype - 1].name][language]);
        y += 7;
        i++;
    } while (i < 8);
    if (list_sel > list_count)
        list_sel = 0;
}

short BuyMod(unsigned char mod, unsigned char slot, unsigned char check_only)
{
    unsigned short cur;

    cur = ((char *)&funds)[0] + ((char *)&funds)[1];
    if (funds >= mod_table[mod - 1].cost && team_rec[0].roster[squad[slot]].status > -1) {
        if (mod < 4) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 6) >= mod * 2)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~6;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)(mod * 2);
        } else if (mod < 7) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 0x18) >= (mod - 3) << 3)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~0x18;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)((mod - 3) << 3);
        } else if (mod < 10) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 0x60) >= (mod - 6) << 5)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~0x60;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)((mod - 6) << 5);
        } else if (mod < 13) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 0x180) >= (mod - 9) << 7)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~0x180;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)((mod - 9) << 7);
        } else if (mod < 16) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 0x1800) >= (uint16_t)(mod - 12) << 11)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~0x1800;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)((mod - 12) << 11);
        } else if (mod < 19) {
            if ((cur = team_rec[0].roster[squad[slot]].mods & 0x600) >= (uint16_t)(mod - 15) << 9)
                return 0;
            if (check_only)
                return 1;
            team_rec[0].roster[squad[slot]].mods &= ~0x600;
            team_rec[0].roster[squad[slot]].mods |= (unsigned short)((mod - 15) << 9);
        } else
            goto out;
    out:
        if (!check_only)
            funds -= mod_table[mod - 1].cost;
        return 1;
    }
    return 0;
}

short BuyWeapon(unsigned char wtype, unsigned char slot, char check_only)
{
    unsigned char n;
    short y;

    y = ((char *)&funds)[0] + ((char *)&funds)[1];
    n = CountSquadWeapons(slot);
    if (funds >= weapon_table[wtype - 1].cost && n < 8 && team_rec[0].roster[squad[slot]].status > -1) {
        if (check_only)
            return 1;
        team_rec[0].roster[squad[slot]].weapons[n].type = wtype;
        team_rec[0].roster[squad[slot]].weapons[n].ammo = weapon_table[wtype - 1].ammo;
        funds -= weapon_table[wtype - 1].cost;
        n++;
        return 1;
    }
    return 0;
}

unsigned char CountSquadWeapons(unsigned char slot)
{
    unsigned char i, n;

    for (i = n = 0; i < 8; i++) {
        if (!team_rec[0].roster[squad[slot]].weapons[i].type)
            break;
        n++;
    }
    return n;
}

unsigned char CountAgentWeapons(unsigned char agent)
{
    unsigned char i, n;

    for (i = n = 0; i < 8; i++) {
        if (!team_rec[0].roster[agent].weapons[i].type)
            break;
        n++;
    }
    return n;
}

unsigned char InSquad(unsigned char cryo)
{
    unsigned char r, i;

    r = 0;
    for (i = 0; i < 4; i++)
        if (squad[i] == cryo - 1 && team_rec[0].roster[squad[i]].squad) {
            r = 1;
            break;
        }
    return r;
}

unsigned char FreeAgentName(void)
{
    unsigned char name, done, i;

    done = 0;
    name = Random(0x45);
    while (!done) {
        done = 1;
        for (i = 0; i < 0x12; i++)
            if (name == team_rec[0].roster[i].name) {
                name++;
                if (name >= 0x45)
                    name = 0;
                done = 0;
                break;
            }
    }
    return name;
}
