#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "game.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "mission_result.h"
#include "map_screen.h"
#include "team.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "sound.h"
#include "system.h"

struct s44 { char pad[0x42]; short a; unsigned short b; short a1, b1; };

short EquipScreen(void)
{
    unsigned short wtype;
    short n;
    struct slot *slots;
    short y;
    char buf[44];

    SetupEquipScreen();
    screen_state = menu_focus = 0;
    screen_state_shown = -1;
    ApplyPalettes();
    a_latch = abort_flag = 0x7F;
    frame_ticks = 0;
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        EquipBackdrop();
        UploadBodyGfx();
        UploadWeaponIcon();
        BeginSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        if ((char)MoveMapCursor(2)) {
            switch (menu_focus) {
            case 0:
                screen_state = 0;
                break;
            case 1:
                list_count = screen_state = 0;
                break;
            case 2:
                screen_state = 3;
                list_count = 0;
                break;
            }
        }
        focus_bar = menu_focus ? 0 : 1;
        focus_info = 0;
        focus_list = menu_focus < 1 ? 0 : 1;
        y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        PrintMapTitle(txt_equip[language]);
        TickGameDate(frame_time);
        if (research.state == 1)
            ResetResearch();
        PrintDate(0x108, 9, 0x20);
        PrintCash();
        SelectAgentInput();
        slots = (struct slot *)team_rec[0].roster[squad[sel_agent]].weapons;
        switch (screen_state) {
        case 0:
            slot_sel = -1;
            SelectListInput();
            ListWeapons();
            if (focus_list)
                DrawIconFrame(0xCA, 0x1E, 0x74, 0x90);
            if (focus_list) {
                sprintf(buf, "%s b", txt_sell[language]);
                PrintPromptLow(txt_select[language], buf, 1);
            }
            y = list_sel > 0 ? 1 : 0;
            screen_state = ButtonChoice(0, y, 0, 0);
            break;
        case 1:
            wtype = NthResearched(0x14, list_sel, 0);
            PrintShopInfo(2, wtype);
            if (sel_agent_ok && (char)BuyWeapon(wtype, sel_agent, 1)) {
                screen_state = ButtonChoice(2, 1, 2, 0);
                PrintPromptLow(txt_purchase[language], txt_cancel[language], 0);
            } else {
                screen_state = ButtonChoice(1, 1, 1, 0);
                PrintPromptLow(0L, txt_cancel[language], 0);
            }
            break;
        case 2:
            wtype = NthResearched(0x14, list_sel, 0);
            PrintShopInfo(2, wtype);
            if (!sel_agent_ok || !(char)BuyWeapon(wtype, sel_agent, 1))
                screen_state = 1;
            else {
                PrintPromptLow(txt_purchase[language], txt_cancel[language], 0);
                screen_state = ButtonChoice(2, 1, 2, 0);
                if (screen_state == 1)
                    BuyWeapon(wtype, sel_agent, 0);
            }
            break;
        case 3:
            slot_sel = wtype = list_sel - 1;
            SelectListInput();
            ListCarriedWeapons(slots);
            if (focus_list)
                DrawIconFrame(0xCA, 0x1E, 0x74, 0x90);
            if (focus_list) {
                sprintf(buf, "a %s", txt_purchase[language]);
                if (!slots->type)
                    PrintPromptLow(0L, buf, 1);
                else
                    PrintPromptLow(txt_select[language], buf, 1);
            }
            y = sel_agent_ok && slot_sel >= 0 && slots[slot_sel].type ? 4 : 3;
            screen_state = ButtonChoice(3, y, 3, 3);
            break;
        case 4:
            if ((slot_sel = wtype = list_sel - 1) >= 0)
                PrintShopInfo(2, slots[wtype].type);
            if (!sel_agent_ok || slot_sel < 0 || !slots[slot_sel].type)
                screen_state = 3;
            else
                screen_state = ButtonChoice(5, 4, 5, 3);
            break;
        case 5:
            slot_sel = wtype = list_sel - 1;
            NthResearched(0x14, list_sel, 0);
            if (slot_sel >= 0)
                PrintShopInfo(2, slots[slot_sel].type);
            if (!sel_agent_ok || slot_sel < 0 || !slots[slot_sel].type)
                screen_state = 3;
            else {
                PrintPromptLow(txt_sell[language], txt_cancel[language], 0);
                screen_state = ButtonChoice(5, 4, 3, 3);
                if (screen_state == 4) {
                    screen_state = 3;
                    wtype = slots[slot_sel].type;
                    y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                    funds += weapon_table[wtype - 1].cost;
                    y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                    if (weapon_uses_ammo[wtype]) {
                        n = slots[slot_sel].ammo;
                        if (n > max_ammo[wtype])
                            n = max_ammo[wtype];
                        funds -= (max_ammo[wtype] - (int32_t)n) * ammo_cost[wtype];
                    }
                    RemoveSlot(slots, slot_sel);
                }
            }
            break;
        }
        if (screen_state_shown != screen_state) {
            FlushDma();
            continue;
        }
        if (sel_agent_ok) {
            PrintHeading(team_rec[0].roster[squad[sel_agent]].name, 0);
            PrintModNames(team_rec[0].roster[squad[sel_agent]].mods);
            DrawWeaponSlots(team_rec[0].roster[squad[sel_agent]].weapons);
        }
        StubB1DA();
        DrawAgentPanels();
        MissionSelectIcons();
        LinkSprites();
        OverlayMap();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        OverlayUpload();
        FlushDma();
        UploadPlane(0);
        WaitVBlankAll();
        UploadPlane(1);
        DrawSelAgentFrame();
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
        if ((btn_a || btn_b || btn_c || *(char *)&abort_flag >= 0 || !can_start) && (a_latch >= 0 || btn_b || btn_c || abort_flag || menu_focus || strategy_sel == cur_screen))
            continue;
        break;
    }
    if (*(char *)&abort_flag < 0)
        strategy_sel = 7;
}

short EquipBackdrop(void)
{
    if (screen_state >= 0 && screen_state_shown == screen_state) return;
    screen_state_shown = screen_state;
    switch (screen_state) {
    case 0:
    case 3: LoadPanelGfx(list_panel_gfx); break;
    case 1:
    case 2:
    case 4:
    case 5: LoadPanelGfx(info_panel_gfx); break;
    default: return;
    }
}

short ModsScreen(void)
{
    short mod;
    short y;

    SetupModsScreen();
    screen_state = menu_focus = 0;
    screen_state_shown = -1;
    ApplyPalettes();
    a_latch = abort_flag = 0x7F;
    frame_ticks = 0;
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        ModsBackdrop();
        UploadBodyGfx();
        UploadWeaponIcon();
        BeginSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        if ((char)MoveMapCursor(1))
            screen_state = 0;
        focus_bar = menu_focus ? 0 : 1;
        focus_info = 0;
        focus_list = menu_focus != 1 ? 0 : 1;
        if (!menu_focus)
            screen_state = 0;
        y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        PrintMapTitle(txt_mods[language]);
        TickGameDate(frame_time);
        if (research.state == 1)
            ResetResearch();
        PrintDate(0x108, 9, 0x20);
        PrintCash();
        SelectAgentInput();
        switch (screen_state) {
        case 0:
            SelectListInput();
            ListMods();
            if (focus_list) {
                DrawIconFrame(0xCA, 0x1E, 0x74, 0x90);
                PrintPromptLow(txt_select[language], 0L, 0);
            }
            if (list_sel > 0)
                screen_state = ButtonChoice(0, 1, 0, 0);
            break;
        case 1:
            mod = NthResearched(0x12, list_sel, 0);
            PrintShopInfo(1, mod);
            if (sel_agent_ok && (char)BuyMod(mod, sel_agent, 1)) {
                screen_state = ButtonChoice(2, 1, 2, 0);
                PrintPromptLow(txt_purchase[language], txt_cancel[language], 0);
            } else {
                screen_state = ButtonChoice(1, 1, 1, 0);
                PrintPromptLow(0L, txt_cancel[language], 0);
            }
            break;
        case 2:
            mod = NthResearched(0x12, list_sel, 0);
            PrintShopInfo(1, mod);
            if (!sel_agent_ok || !(char)BuyMod(mod, sel_agent, 1))
                screen_state = 1;
            else {
                PrintPromptLow(txt_purchase[language], txt_cancel[language], 0);
                screen_state = ButtonChoice(2, 1, 2, 0);
                if (screen_state == 1)
                    BuyMod(mod, sel_agent, 0);
            }
            break;
        }
        if (screen_state_shown != screen_state) {
            FlushDma();
            continue;
        }
        if (sel_agent_ok) {
            PrintHeading(team_rec[0].roster[squad[sel_agent]].name, 0);
            PrintModNames(team_rec[0].roster[squad[sel_agent]].mods);
            DrawWeaponSlots(team_rec[0].roster[squad[sel_agent]].weapons);
        }
        StubB1DA();
        DrawAgentPanels();
        MissionSelectIcons();
        LinkSprites();
        OverlayMap();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        OverlayUpload();
        FlushDma();
        UploadPlane(0);
        WaitVBlankAll();
        UploadPlane(1);
        DrawSelAgentFrame();
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
        if ((btn_a || btn_b || btn_c || *(char *)&abort_flag >= 0 || !can_start) && (a_latch >= 0 || btn_b || btn_c || abort_flag || menu_focus || strategy_sel == cur_screen))
            continue;
        break;
    }
    if (*(char *)&abort_flag < 0)
        strategy_sel = 7;
}

short ModsBackdrop(void)
{
    if (screen_state >= 0 && screen_state_shown == screen_state) return;
    screen_state_shown = screen_state;
    switch (screen_state) {
    case 0: LoadPanelGfx(list_panel_gfx); break;
    case 1:
    case 2: LoadPanelGfx(mod_panel_gfx); break;
    default: return;
    }
}

short FormatNumber(char *buf, unsigned short n)
{
    uint32_t place, digit;
    int32_t started;
    started = digit = 0;
    digit = n;
    place = 1000000L;
    do {
        digit = digit / place;
        if (digit != 0 || started) {
            started = 1;
            *buf++ = digit + 0x30;
            n -= digit * place;
        }
        place = place / 10;
        digit = n;
    } while (place > 1);
    *buf++ = digit + 0x30;
    *buf = 0;
}

int32_t DebriefScreen(void)
{
    unsigned char gj;
    unsigned char i;
    unsigned char j;
    unsigned char gi;
    char new_weapons;
    unsigned char k;
    unsigned short row;
    uint32_t pct;
    unsigned short x;
    char *s;
    unsigned char agents_used;
    unsigned char done;
    unsigned short indent;
    int32_t result;
    short vz_;
    char buf[263];

    done = 0; new_weapons = 0; result = new_weapons;
    indent = 1;

    ClearSpareAgent();
    ATOGGLE(weapon_research[i - 1], weapon_research[i]);
    agents_used = squad_size;
    i = 0;
    squad_size = i;
    do {
        if (team_rec[0].roster[squad[i]].squad && team_rec[0].roster[squad[i]].status > 0) {
            squad_size++;
            j = 0;
            do {
                if (team_rec[0].roster[squad[i]].weapons[j].type && (weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] == -1
                    || weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] < 0x960)) {
                    new_weapons = 1;
                    weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] = 0;
                    weapon_avail[(int32_t)((struct s44 *)&team_slots[squad[i]][j])->b - 1] = 0;
                    s = (char *)&team_slots[squad[i]][j]; ATOGGLE(weapon_research[i - 1], weapon_research[i]);
                    if ((int32_t)((struct s44 *)s)->b - 1 == research_id) {
                        ATOGGLE(weapon_research[i - 1], weapon_research[i]);
                        gi = 0;
                        do {
                            gj = 0;
                            do {
                                if (!research_graph[gi][gj]) {
                                    if (!gi && !gj)
                                        research.graph[0][0] = 600;
                                    else if (gj) {
                                        ATOGGLE(weapon_research[i - 1], weapon_research[i]);
                                        research.graph[gi][gj] = research.graph[gi][gj - 1] + 600;
                                        ATOGGLE(weapon_research[i - 1], weapon_research[i]);
                                    }
                                    else
                                        research.graph[gi][gj] = research.graph[gi][-1] + 600;
                                    if (research_graph[gi][gj] >= 0x960) {
                                        weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] = 0x960;
                                        if (weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks
                                            && weapon_research[weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks] == -1)
                                            weapon_research[weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks] = 0;
                                        ResetResearch();
                                    }
                                    goto out;
                                }
                                gj++;
                            } while (gj < 24);
                            gi++;
                        } while (gi < 10);
                    } else if (weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] <= 0) {
                        if (weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] >= 0)
                            weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] += 600;
                        else
                            weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] = 600;
                        if (weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] >= 0x960) {
                            weapon_research[team_rec[0].roster[squad[i]].weapons[j].type - 1] = 0x960;
                            if (weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks
                                && weapon_research[weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks] == -1)
                                weapon_research[weapon_table[team_rec[0].roster[squad[i]].weapons[j].type - 1].unlocks] = 0;
                        }
                    }
                out:
                    team_rec[0].roster[squad[i]].weapons[j].type = 0;
                    team_rec[0].roster[squad[i]].weapons[j].ammo = 0;
                    j--;
                    k = 0;
                    do {
                        if (!team_rec[0].roster[squad[i]].weapons[k].type) {
                            team_rec[0].roster[squad[i]].weapons[k].type = team_rec[0].roster[squad[i]].weapons[k + 1].type;
                            team_rec[0].roster[squad[i]].weapons[k].ammo = team_rec[0].roster[squad[i]].weapons[k + 1].ammo;
                            team_rec[0].roster[squad[i]].weapons[k + 1].type = 0;
                            team_rec[0].roster[squad[i]].weapons[k + 1].ammo = 0;
                        }
                        k++;
                    } while (k < 7);
                }
                j++;
            } while (j < 8);
        } else
            team_rec[0].roster[squad[i]].squad = 0;
        i++;
    } while (i < 4);
    vz_ = (*(uint32_t *)&mission_time % 72000) & 0;
    ClearSpareAgent();
    CompactRoster();
    EncodePasscode();
    if (!(*(unsigned char *)&game_flags & 6))
        FadeOut();
    StopMusic();
    SetupBriefScreen();
    menu_focus = 0;
    focus_bar = 0xff;
    ApplyPalettes();
    abort_flag = 0x7f;
    a_latch = 0x7f;
    frame_ticks = 0;
    while (!done) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        ResetSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        PrintMapTitle(txt_mission_debriefing[language]);
        TextColor(8, 1);
        s = txt_mission_statistics[language];
        PrintAt(((0x1f - strlen(s)) / 2 + 3) * 8, 0x23, 0x30, s);
        row = 6;
        if (*(unsigned char *)&game_flags & 2) {
            PrintAt((int32_t)indent + 0x84, row, 8, txt_mission_status[language]);
            PrintAt(0x99, row, 8, txt_completed[language]);
        } else if (*(unsigned char *)&game_flags & 8) {
            PrintAt((int32_t)indent + 0x84, row, 8, txt_mission_status[language]);
            PrintAt(0x99, row, 8, txt_abandoned[language]);
        } else if (*(unsigned char *)&game_flags & 4) {
            PrintAt((int32_t)indent + 0x84, row, 8, txt_mission_status[language]);
            if (language != 2)
                PrintAt(0x9a, row, 8, txt_failed[language]);
            else
                PrintAt(0x98, row, 8, txt_failed[language]);
        }
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_agents_used[language]);
        FormatNumber(buf, (unsigned short)(uint32_t)agents_used);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_new_agents_gained[language]);
        FormatNumber(buf, (unsigned short)(pct = *(unsigned char *)&new_agents));
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_enemy_agents_killed[language]);
        FormatNumber(buf, enemy_kills);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_civilians_killed[language]);
        FormatNumber(buf, civilian_kills);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_enforcers_killed[language]);
        FormatNumber(buf, enforcer_kills);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_guards_killed[language]);
        FormatNumber(buf, guard_kills);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_people_persuaded[language]);
        FormatNumber(buf, *(unsigned char *)&persuaded);
        PrintAt(0x9f, row, 8, buf);
        row++;
        PrintAt((int32_t)indent + 0x84, row, 8, txt_hit_accuracy[language]);
        DTOGGLE(research.state, research.kind);
        if (shots_fired) {

            if (shots_hit) {
                DATOGGLE(weapon_research[row - 1], weapon_research[row]);
                pct = shots_hit * 100 / shots_fired;
            }
            else
                pct = 0;
            ATOGGLE(weapon_research[row - 1], weapon_research[row]);
            FormatNumber(buf, (unsigned short)pct);
            strcat(buf, ";");
            PrintAt(0x9f, row, 8, buf);
        } else
            PrintAt((int32_t)(short)(n_a_offset[language] >> 3) + 0x80, row, 8, txt_n_a[language]);
        row++;
        row++;
        if (research.state == 1) {
            switch (research.kind) {
            case 1:
                sprintf(buf, "%s %s %s", txt_research_on[language], mod_names[mod_table[research_id].name][language], txt_completed[language]);
                break;
            case 2:
                sprintf(buf, "%s %s %s", txt_research_on[language], weapon_names[weapon_table[research_id].name][language], txt_completed[language]);
                break;
            }
            PrintAt((0xf8 - strlen(buf) * 4) / 2 + 0x18, (int32_t)row * 8, 0x20, buf);
        }
        row++;
        if (new_weapons) {
            PrintAt(0x84, row, 8, txt_new_weaponry[language]);
            PrintAt(0x84, (int32_t)row + 1, 8, txt_to_research_dept[language]);
        }
        row += 2;
        for (k = 0; k < 50; k++)
            if (!territories[k].owner)
                break;
        if (k < 50 && !(*(unsigned char *)&game_flags & 0x10)) {
            s = txt_passcode[language];
            x = (0x20 - strlen(s) - strlen(passcode)) / 2 + 3;
            PrintAt((int32_t)x + 0x80, row, 8, s);
            Print(8, passcode);
        }
        DrawAgentPanels();
        if (!(*(unsigned char *)&game_flags & 0x10))
            MissionSelectIcons();
        LinkSprites();
        OverlayMap();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        OverlayUpload();
        FlushDma();
        UploadPlane(0);
        UploadPlane(1);
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
        if (!btn_a && !btn_b && !btn_c && *(char *)&abort_flag < 0 && can_start
            || a_latch < 0 && !btn_b && !btn_c && !abort_flag && strategy_sel != cur_screen) {
            if (*(char *)&abort_flag < 0)
                strategy_sel = 7;
            done = 1;
        }
    }
    if (research.state == 1)
        ResetResearch();
    territories[mission_territory].population -= (civilian_kills + enforcer_kills + guard_kills + other_kills + *(unsigned char *)&spare_kills) * 100;
    StopMusic();
    return result;
}

char AdvanceResearch(void)
{
    unsigned char result, i, j;

    result = 2;
    if (research_mode) {
        if (research_funds != -1) {
            if (team_rec[0].cash >= research.cost * (uint32_t)research_rates[research.funding]) {
                funds -= research.cost * (uint32_t)research_rates[research.funding];
result = 0; for (i = 0; i < 10; i++) {
                    for (j = 0; j < 24; j++)
                        if (!research_graph[i][j]) {
                            result++;
                            break;
                        }
                    if (result)
                        break;
                }
                if (i == 0 && j == 0)
                    research.graph[i][j] = (research_funds + 1) * 10;
                else if (i >= 9 && j >= 23) {
                    i = 9;
                    j = 23;
                    research_graph[i][j] = 0x960;
                } else if (j)
                    research_graph[i][j] = research.graph[i][j - 1] + (research_funds + 1) * 10;
                else
                    research_graph[i][j] = research.graph[i][-1] + (research_funds + 1) * 10;
                result = 0;
                switch (research_mode) {
                case 1:
                    mod_research[research.id] = research.graph[i][j];
                    break;
                case 2:
                    weapon_research[research.id] = research.graph[i][j];
                    break;
                }
                if (research_graph[i][j] >= 0x960) {
                    research_graph[i][j] = 0x960;
                    result = 1;
                    switch (research_mode) {
                    case 1:

                        mod_research[research.id] = 0x960;
                        if (mod_table[research_id].unlocks)
                            if (mod_research[mod_table[research_id].unlocks] == -1)
                                mod_research[mod_table[research_id].unlocks] = 0;
                        break;
                    case 2:

                        weapon_research[research.id] = 0x960;
                        if (weapon_table[research_id].unlocks)
                            if (weapon_research[weapon_table[research_id].unlocks] == -1)
                                weapon_research[weapon_table[research_id].unlocks] = 0;
                        break;
                    }
                }
            } else
                result = 3;
        } else
            result = 0;
    }
    return result;
}

short ResetResearch(void)
{
    unsigned char i, j;

    research.state = 2;
    research_mode = 0;
    research_id = 0;
    research_funds = -1;
    research_cost = 0;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 24; j++)
            research_graph[i][j] = 0;
    }
}

short WeaponResearchName(unsigned char wtype, char *dst)
{
    if (!weapon_avail[wtype]) {
        if (weapon_table[wtype].name == 0xe)
            weapon_table[wtype].name = 0x10;
        strcpy(dst, weapon_names[weapon_table[wtype].name][language]);
    } else {
        switch (weapon_avail[wtype]) {
        case 1: strcpy(dst, txt_automatic[language]); break;
        case 2: strcpy(dst, txt_heavy[language]); break;
        case 3: strcpy(dst, txt_assault[language]); break;
        case 4: strcpy(dst, txt_miscellaneous[language]); break;
        }
    }
}
