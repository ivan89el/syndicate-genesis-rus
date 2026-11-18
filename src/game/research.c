#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "title.h"
#include "attract.h"
#include "map_screen.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "system.h"
#include "util.h"
#include "mission_result.h"
#include "maths.h"

#include "mission_load.h"
#include "mission.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "title.h"
#include "attract.h"
#include "map_screen.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "system.h"
#include "util.h"

short ResearchScreen(void)
{
    short vz_;
    short y;
    short sel;
    unsigned char old;
    char changed;
    char *s;
    char buf[40];

    SetupResearchScreen();
    menu_focus = 0;
    screen_state = 1;
    list_count = 0;
    ApplyPalettes();
    a_latch = abort_flag = 0x7f;
    frame_ticks = 0;
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        ResetSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        changed = 0;
        if ((!research_mode || research_funds == -1) && menu_focus == 1) {
            switch (research_mode) {
            case 2:
                menu_focus = 2;
                break;
            case 1:
                menu_focus = 3;
                break;
            default:
                menu_focus = 0;
            }
            changed = 1;
        }
        if (research_mode && research_funds != -1 && menu_focus > 1)
        {
            changed = 1;
            menu_focus = changed;
        }
        old = menu_focus;
        if (changed || (char)MoveMapCursor(3)) {
            switch (menu_focus) {
            case 0:
                break;
            case 1:
                if (!research_mode || research_funds == -1) {
                    if (old < menu_focus)
                        menu_focus++;
                    if (old > menu_focus)
                        menu_focus--;
                }
                break;
            case 2:
                if (research_mode && research_funds != -1) {
                    menu_focus = 1;
                    break;
                }
                screen_state = 1;
                list_count = 0;
                break;
            case 3:
                if (research_mode && research_funds != -1) {
                    menu_focus = 1;
                    break;
                }
                screen_state = 2;
                list_count = 0;
                break;
            }
        }
        focus_bar = menu_focus ? 0 : 1;
        focus_info = menu_focus != 1 ? 0 : 1;
        focus_list = menu_focus < 2 ? 0 : 1;
        y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        PrintMapTitle(txt_research[language]);
        y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        TickGameDate(frame_time);
        if (research.state == 1)
            ResetResearch();
        PrintDate(0x108, 9, 0x20);
        PrintCash();
        SelectListInput();
        ResearchFundingInput();
        sel = NthResearchable(screen_state, list_sel) - 1;
        ResearchSelectInput(screen_state, sel);
        if (focus_info && research_mode) {
            if (research_mode == 2) {
                sprintf(buf, "MAX: %d", weapon_table[sel].research * research_max_mult[0] * 24);
            } else {
                y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                sprintf(buf, "MAX: %d", (uint32_t)mod_table[sel].research * research_max_mult[0] * 24);
            }
            y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
            vz_ = (&menu_focus)[1] - (&menu_focus)[0];
            PrintAt(0xe6, 0x94, 0x20, buf);
            if (research_mode == 2) {
                sprintf(buf, "MIN: %d", weapon_table[sel].research * 24);
            } else {
                sprintf(buf, "MIN: %d", mod_table[sel].research * 24);
            }
            PrintAt(0xe6, 0xa0, 0x20, buf);
        }
        DrawResearchInfo();
        if (focus_bar) {
            if (research_mode && research_funds != -1) {
                s = txt_funding[language];
                PrintAt((0x43 - strlen(s) * 8) / 2 + 0xe3, 0x2e, 0x38, s);
                y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                sprintf(buf, "%d", (int32_t)research_cost * research_rates[research_funds] * 24);
                PrintAt((0x43 - strlen(buf) * 8) / 2 + 0xe3, 0x38, 0x38, buf);
            } else
                ListResearchable();
        }
        y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        if (focus_list) {
            if (research_mode) {
                if (btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock && research_funds == -1)
                    research_funds = 0;
                if (!btn_a && !btn_b && btn_c && !abort_flag && !pad_lock)
                    research_funds = -1;
            }
            if (screen_state == 1) {
                sprintf(buf, "%s b", txt_mods[language]);
                DrawButtonIcon(1);
            } else {
                sprintf(buf, "a %s", txt_equip[language]);
                DrawButtonIcon(2);
            }
            PrintPrompt(txt_select[language], buf, 1);
            ListResearchable();
            if (menu_focus >= 1)
                DrawIconFrame(0xca, 0x1e, 0x74, 0x90);
            if (sel > -1) {
                if ((!research.state || research.state == 3) && research.kind == (screen_state == 1 ? 2 : 1) && research_id == sel && focus_list)
                    y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                    ;
                if (screen_state == 1) {
                    sprintf(buf, "MAX: %d", weapon_table[sel].research * research_max_mult[0] * 24);
                } else {
                    y = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
                    sprintf(buf, "MAX: %d", (uint32_t)mod_table[sel].research * research_max_mult[0] * 24);
                }
                PrintAt(0xe6, 0x94, 0x20, buf);
                if (screen_state == 1) {
                    sprintf(buf, "MIN: %d", weapon_table[sel].research * 24);
                } else {
                    sprintf(buf, "MIN: %d", mod_table[sel].research * 24);
                }
                PrintAt(0xe6, 0xa0, 0x20, buf);
            }
        }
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
        UploadPlane(1);
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
        if (!btn_a && !btn_b && !btn_c && *(char *)&abort_flag < 0 && can_start
            || *(char *)&a_latch < 0 && !btn_b && !btn_c && !abort_flag && !menu_focus && strategy_sel != cur_screen) {
            if (*(char *)&abort_flag < 0)
                strategy_sel = 7;
            return;
        }
    }
}

short ResearchFundingInput(void)
{
    if (menu_focus != 1) return;
    if (!research_mode) return;
    if (!btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock) {
        switch (pad_dir) {
        case 0:
            pad_lock = 0xff;
            if (research_funds != -1) {
                if (++*(&research_funds) == 10)
                    research_funds = 9;
            } else
                research_funds = 0;
            break;
        case 4:
            pad_lock = 0xff;
            if (research_funds > 0 && --research_funds < 0)
                research_funds = -1;
            break;
        }
    }
    if (!btn_a && !btn_b && btn_c && !abort_flag && !pad_lock)
        research_funds = -1;
}

short ResearchSelectInput(short kind, short id)
{
    if (menu_focus < 2) return;
    if (id < 0) return;
    if (btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock)
        StartResearch(kind, id, 0);
}

short StartResearch(short kind, short id, unsigned char force)
{
    unsigned short i, j;

    if (id < 0)
        return 0;
    if (!research.state && research.kind == (kind == 1 ? 2 : 1) && research.id == id)
        return 1;
    if (!((!research.state || research.state == 3) && research.funding != -1)) {
        if (force)
            return 1;
    research.state = 0;
    research.id = id;
    research.funding = 0;
    if (kind == 1) {
        research.kind = 2;
        research.cost = weapon_table[id].research;
        for (i = 0; i < 10; i++)
            for (j = 0; j < 24; j++)
                research.graph[i][j] = 0;
        research.graph[0][0] = weapon_research[research.id];
    } else {
        research.kind = 1;
        research.cost = mod_table[id].research;
        for (i = 0; i < 10; i++)
            for (j = 0; j < 24; j++)
                research.graph[i][j] = 0;
        research.graph[0][0] = mod_research[research.id];
    }
        return 1;
    }
    return 0;
}

short DrawResearchInfo(void)
{
    unsigned short s;
    unsigned short ny;
    unsigned short y;
    unsigned short color;
    unsigned short nx;
    unsigned short gy;
    unsigned short i;
    unsigned short j;
    short last;
    register unsigned short px;
    char *text;
    char buf[40];
    char name[40];
    int32_t unused;

    if (research_mode) {
        if (focus_info) {
            s = research_mode == 2 ? 1 : 2;
            if (research.state == 3 || research_funds == -1)
                s = -s;
            DrawButtonIcon(s);
            color = clock.b7 && focus_info ? 0x38 : 0x30;
            text = txt_funding[language];
            PrintAt((0x43 - strlen(text) * 8) / 2 + 0xe3, 0x2e, 0x30, text);
            sprintf(buf, "%d", (int32_t)research_cost * research_rates[research_funds] * 24);
            PrintAt((0x43 - strlen(buf) * 8) / 2 + 0xe3, 0x38, 0x30, buf);
            text = txt_funding_up[language];
            y = 0x72;
            s = (0x37 - strlen(text) * 4) / 2 + 0xe3;
            PrintAt(s, y, 0x30, "c");
            PrintAt(s + 12L, y, 0x20, text);
            text = txt_funding_down[language];
            y = 0x7a;
            s = (0x37 - strlen(text) * 4) / 2 + 0xe3;
            PrintAt(s, y, 0x30, "d");
            PrintAt(s + 12L, y, 0x20, text);
            PrintPrompt(0L, txt_cancel[language], 0);
        }
        mod_table[research_id].name + mod_table[research_id].name;
        if (research_mode == 1)
            strcpy(name, mod_names[mod_table[research_id].name][language]);
        else
            WeaponResearchName(research_id, name);
        color = research_funds != -1 ? 0x30 : 0x38;
        if (research_funds != -1)
            PrintAt(0x38, 0x1b, color, txt_researching[language]);
        PrintAt(0x38, 0x23, color, name);
        px = 0x36;
        y = 0x9b;
        if ((gy = last = research_graph[0][0]) != 0) {
            ny = 0x9b - (uint32_t)gy * 110 / 2400;
            DrawLine(px, y, px, ny, 8);
            y = ny;
        }
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 24; j++) {
                if (research_graph[i][j] == 0)
                    goto done;
                last = research_graph[i][j];
            }
            nx = (int32_t)((i + 1L) * 130) / 10 + 0x36;
            gy = 0x9b - (uint32_t)research_graph[i][23] * 110 / 2400;
            if (gy > y) {
                ny += ny - y;
                if (ny < 0x2d)
                    ny = 0x2d;
            } else
                ny = gy;
            DrawLine(px, y, nx, ny, 8);
            px = nx;
            y = ny;
            gy = last;
        }
    done:
        if (research_funds != -1 && last != 0x960)
            DrawLine(px, y, px + (0x960L - gy) / ((research_funds + 1) * 10) * 130 / 240, 0x2d, 10);
    }
}

short ListResearchable(void)
{
    short i, y, c;
    char buf[40];

    i = 0;
    list_count = i;
    y = 0x2C;
    if (screen_state == 2) {
        for (i = 0; mod_table[i].name != 0xFF; i++) {
            if (mod_research[i] >= 0 && mod_research[i] < 0x960) {
                list_count++;
                c = list_count == list_sel && focus_list ? 0x20 : 0x28;
                PrintAt(0xD8, y, c, mod_names[mod_table[i].name][language]);
                y += 7;
            }
        }
    } else {
        while (weapon_table[i].name != 0xFF) {
            if (weapon_table[i].name == 0xFE) {
                i++;
                continue;
            }
            if (weapon_research[i] >= 0 && weapon_research[i] < 0x960) {
                WeaponResearchName(i, buf);
                list_count++;
                c = list_count == list_sel && focus_list ? 0x20 : 0x28;
                PrintAt(0xD8, y, c, buf);
                y += 7;
            }
            i++;
        }
    }
}

short NthResearchable(short kind, short n)
{
    if (n <= 0)
        return 0;
    if (kind == 1)
        return NthResearched(0x14, n, 1);
    else
        return NthResearched(0x12, n, 1);
}

asm("\t.byte\t0x00,0x00");

short PasscodeScreen(char quick)
{
    register unsigned short i;
    unsigned short j;
    short t;
    char *s;
    char buf[40];

    passcode_valid = 0;
    ((char *)&pass_cx)[0] + ((char *)&pass_cx)[1];
    if (quick) {
        while (vscroll_b != 0) {
            vscroll_b += vscroll_b < 0 ? 1 : -1;
            WaitVBlank();
            RefreshVdp();
            FrameEnd();
        }
    } else
        ScreenMenu2();
    MenuBox(1, 8, 0x26, 0xe);
    s = txt_enter_passcode[language];
    TextFlags(0x18, 0x70);
    PrintAt((20 - strlen(s)) * 2 / 2, 8, 0x18, s);
    TextColor(8, 2);
    TextFlags(8, 0x70);
    TextAt(0xc, 0xb);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            PutChar(8, pass_chars[(short)(i * 8 + j)]);
            PutChar(8, 0x20);
        }
        PutChar(8, 0xd);
        PutChar(8, 0xd);
    }
    pass_cx = pass_cy = 0;
    pass_char = pass_chars[(short)(pass_cy * 8 + pass_cx)];
    vscroll_b = passcode[0] = 0;
    WaitVBlank();
    RefreshVdp();
    UploadPlane(0);
    UploadPlane(1);
    FrameEnd();
    if (quick)
        WaitVBlankAll();
    else
        FadeIn();
    abort_flag = 0x7f;
    pass_wait[0] = 1;
    frame_ticks = 0;
    t = 12000;
    do {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        ResetSprites();
        ResetDmaQueue();
        FillRect(1, 0xb, 0x26, 0xb, 0x8000);
        if (!PAD4 && pad_dir == -1)
            pass_wait[0] = 0;
        if (!pass_wait[0]) {
            if (!(char)PassMoveCursor())
                PassEditInput();
        } else
            t = 12000;
        pass_char = pass_chars[(short)(pass_cy * 8 + pass_cx)];
        TextColor(8, 2);
        TextFlags(8, 0x70);
        TextAt(0xc, 0xb);
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 8; j++) {
                PutChar(8, pass_chars[(short)(i * 8 + j)]);
                PutChar(8, 0x20);
            }
            PutChar(8, 0xd);
            PutChar(8, 0xd);
        }
        if (abort_flag != 0xff) {
            TextColor(8, 1);
            TextFlags(8, 0x70);
            TextAt(pass_cx * 2L + 0xc, pass_cy * 2L + 0xb);
            PutChar(8, *(unsigned char *)&pass_char);
            PassDrawCursor(pass_cx * 2L + 0xc, pass_cy * 2L + 0xb);
        }
        TextColor(8, abort_flag != 0xff ? 1 : 2);
        TextFlags(8, 0x70);
        s = txt_passcode[language];
        PrintAt((20 - strlen(s)) / 2, 0x13, 8, s);
        TextColor(8, 2);
        TextFlags(8, 0x70);
        Print(8, passcode);
        TextColor(8, 1);
        TextFlags(8, 0x70);
        for (j = strlen(passcode); j < 20; j++)
            PutChar(8, 0x2e);
        if (abort_flag == 0xff) {
            pass_wait[0] = 1;
            if ((char)CheckCheats()) {
                t = -1;
                break;
            }
            if ((char)ParsePasscode())
                break;
            s = txt_invalid_passcode[language];
            if (!strcmp(passcode, "ZZKJ"))
                s = "NICE TRY...";
            TextColor(8, clock.b6 ? 1 : 2);
            TextFlags(8, 0x70);
            PrintAt((40 - strlen(s)) / 2, 0x15, 8, s);
        } else {
            TextColor(8, 2);
            TextFlags(8, 0x70);
            sprintf(buf, "A:%s    C:%s", txt_select[language], txt_delete[language]);
            PrintAt((40 - strlen(buf)) / 2, 0x15, 8, buf);
        }
        LinkSprites();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        FlushDma();
        UploadPlane(0);
        UploadPlane(1);
        FrameEnd();
        if (pad_dir == -1)
            pad_lock = 0;
        t -= frame_time;
    } while (t > 0);
    BeginSprites();
    LinkSprites();
    EndSprites();
    if (t <= 0)
        return 0;
    FadeOut();
    return 1;
}

void PassCursorX(short d)
{
    if (d < 0) {
        d = -d;
        if ((int32_t)pass_cx - d >= 0)
            pass_cx -= d;
        else
            pass_cx = 7;
    } else {
        if ((int32_t)pass_cx + d < 8)
            pass_cx += d;
        else
            pass_cx = 0;
    }
}

void PassCursorY(short d)
{
    if (d < 0) {
        d = -d;
        if ((int32_t)pass_cy - d >= 0)
            pass_cy -= d;
        else
            pass_cy = 3;
    } else {
        if ((int32_t)pass_cy + d < 4)
            pass_cy += d;
        else
            pass_cy = 0;
    }
}

short PassMoveCursor(void)
{
    switch (pad_dir) {
    case 0: PassCursorX(0); PassCursorY(-1); break;
    case 1: PassCursorX(1); PassCursorY(-1); break;
    case 2: PassCursorX(1); PassCursorY(0); break;
    case 3: PassCursorX(1); PassCursorY(1); break;
    case 4: PassCursorX(0); PassCursorY(1); break;
    case 5: PassCursorX(-1); PassCursorY(1); break;
    case 6: PassCursorX(-1); PassCursorY(0); break;
    case 7: PassCursorX(-1); PassCursorY(-1); break;
    default: return 0;
    }
    return pass_wait[0] = 1;
}

short PassEditInput(void)
{
    unsigned short len;
    len = strlen(passcode);
    if (btn_a && !btn_b && !btn_c && !abort_flag && len < 20) {
        passcode[len] = pass_char;
        passcode[(int32_t)len + 1] = 0;
        return pass_wait[0] = 1;
    }
    if (!btn_a && !btn_b && btn_c && !abort_flag && len) {
        pass_wait[(int32_t)len] = 0;
        return pass_wait[0] = 1;
    }
    return 0;
}

void PutBits8(unsigned char *buf, unsigned short pos, unsigned short nn, unsigned short vv)
{
    unsigned short v;
    unsigned short i;
    unsigned char *b;
    unsigned short bit;
    unsigned short n;
    unsigned short k;
    unsigned short m;

    b = buf;
    v = vv;
    i = pos >> 3;
    bit = pos & 7;

    n = nn;
    v <<= (unsigned char)(16 - *&nn);
    while (n) {
        if (n + (int32_t)bit > 8) {
            k = 8 - bit;
            bit = v >> 16 - k;
            b[i++] |= bit;
            v <<= k;
            bit = 0;
            n -= k;
        } else {
            m = n;
            k = v >> 16 - m;
            k <<= (unsigned char)(8 - bit - m);
            b[i++] |= k;
            v <<= m;
            bit = 0;
            n -= m;
        }
    }
}

unsigned short GetBits(unsigned char *buf, unsigned short pos, unsigned short nn)
{
    unsigned short bit;
    unsigned short i;
    unsigned char *b;
    unsigned short n;
    unsigned short k;
    unsigned short m;
    unsigned short r;

    b = buf;
    r = 0;
    i = pos >> 3;
    bit = pos & 7;
    n = nn;

    while (n) {
        if (n + (int32_t)bit > 8) {
            k = 8 - bit;
            bit = 0xff >> 8 - k;
            bit &= b[i++];
            r <<= k;
            r |= bit;
            bit = 0;
            n -= k;
        } else {
            m = n;
            k = 0xff >> 8 - m;
            k <<= (unsigned char)(8 - bit - m);
            k &= b[i++];
            k >>= 8 - bit - m;
            r <<= m;
            r |= k;
            bit = 0;
            n -= m;
        }
    }
    return r;
}

void PutBits5(unsigned char *buf, unsigned short pos, unsigned short nn, unsigned short vv)
{
    unsigned short v;
    unsigned short i;
    unsigned char *b;
    unsigned short bit;
    unsigned short n;
    unsigned short k;
    unsigned short m;

    b = buf;
    v = vv;
    i = pos / 5;
    bit = pos % 5;

    n = nn;
    v <<= (unsigned char)(16 - *&nn);
    while (n) {
        if (n + (int32_t)bit > 5) {
            k = 5 - bit;
            bit = v >> 16 - k;
            b[i++] |= bit;
            v <<= k;
            bit = 0;
            n -= k;
        } else {
            m = n;
            k = v >> 16 - m;
            k <<= (unsigned char)(5 - bit - m);
            b[i++] |= k;
            v <<= m;
            bit = 0;
            n -= m;
        }
    }
}

unsigned short GetBits5(unsigned char *buf, unsigned short pos, unsigned short nn)
{
    unsigned short bit;
    unsigned short i;
    unsigned char *b;
    unsigned short n;
    unsigned short k;
    unsigned short m;
    unsigned short r;

    b = buf;
    r = 0;
    i = pos / 5;
    bit = pos % 5;
    n = nn;

    while (n) {
        if (n + (int32_t)bit > 5) {
            k = 5 - bit;
            bit = 0xff >> 8 - k;
            bit &= b[i++];
            r <<= k;
            r |= bit;
            bit = 0;
            n -= k;
        } else {
            m = n;
            k = 0xff >> 8 - m;
            k <<= (unsigned char)(5 - bit - m);
            k &= b[i++];
            k >>= 5 - bit - m;
            r <<= m;
            r |= k;
            bit = 0;
            n -= m;
        }
    }
    return r;
}

short EncodePasscode(void)
{
    unsigned short i, j, w, n, count;
    uint32_t total;
    short d;
    unsigned char buf2[13];

    MemClear(pass_bits, 11L);
    MemClear(buf2, 13L);
    MemClear(passcode, 20L);
    ((char *)&funds)[0] + ((char *)&funds)[1];
    count = 0;
    total = funds;
    for (i = 0; i < 18; i++) {
        if (team_rec[0].roster[i].status > 0) {
            count++;
            w = team_rec[0].roster[i].mods;
            if ((j = w & 6) != 0)
                total += mod_table[((int32_t)j >> 1) - 1].cost;
            if ((j = w & 0x18) != 0)
                total += mod_table[((int32_t)j >> 3) + 2].cost;
            if ((j = w & 0x60) != 0)
                total += mod_table[((int32_t)j >> 5) + 5].cost;
            if ((j = w & 0x180) != 0)
                total += mod_table[((int32_t)j >> 7) + 8].cost;
            if ((j = w & 0x1800) != 0)
                total += mod_table[((int32_t)j >> 11) + 11].cost;
            if ((j = w & 0x600) != 0)
                total += mod_table[((int32_t)j >> 9) + 14].cost;
            for (j = 0; j < 8; j++) {
                if ((w = team_rec[0].roster[i].weapons[j].type) != 0) {
                    total += weapon_table[w - 1].cost;
                    if (weapon_uses_ammo[w]) {
                        n = team_rec[0].roster[i].weapons[j].ammo;
                        if (n > max_ammo[w])
                            n = max_ammo[w];
                        total -= (max_ammo[w] - (int32_t)n) * ammo_cost[w];
                    }
                }
            }
        }
    }
    i = 0;
    j = total / 3000;
    if (j > 0x3fff)
        j = 0x3fff;
    PutBits8(pass_bits, i, 14, j);
    i += 14;
    if (count)
        count--;
    if (count > 15)
        count = 15;
    PutBits8(pass_bits, i, 4, count);
    i += 4;
    w = 0;
    j = 0;
    do {
        w <<= 1;
        if (weapon_research[pass_weapons[j] - 1] == 0x960)
            w |= 1;
    } while (++j < 8);
    mod_table[((int32_t)j >> 11) + 11].cost + mod_table[((int32_t)j >> 11) + 11].cost;
    PutBits8(pass_bits, i, 8, w);
    i += 8;
    w = 0;
    j = 0;
    do {
        if ((j + 0L) % 3) {
            w <<= 1;
            if (mod_research[j] == 0x960)
                w |= 1;
        }
    } while (++j < 18);
    PutBits8(pass_bits, i, 12, w);
    i += 12;
    j = i;
    for (w = 0; w < 50; i++, w++) {
        if (!territories[w].owner) {
            PutBits8(pass_bits, i, 1, 1);
            j = i;
        }
    }
    count = 0;
    i = 0;
    do {
        count *= 2;
        count += pass_bits[i];
    } while (++i < 11);
    while (count > 0x3ff)
        count -= 0x3ff;
    w = 0;
    n = 0;
    i = 0;
    while (i <= j && w <= j) {
        if (GetBits(pass_bits, i, 1)) {
            PutBits8(buf2, w, 3, (n + 1L) & 7);
            w += 3;
            n = 0;
        } else if (++n == 7) {
            PutBits8(buf2, w, 3, 0);
            w += 3;
            n = 0;
        }
        i++;
    }
    d = i - w;
    i = 0;
    PutBits5(passcode, i, 10, count);
    i += 10;
    if (d > 0) {
        PutBits5(passcode, i, 1, 1);
        i++;
        for (j = 0; j < (int32_t)(short)(w >> 3) + 0; j++) {
            PutBits5(passcode, i, 8, buf2[j]);
            i += 8;
        }
        if (w &= 7) {
            PutBits5(passcode, i, w, buf2[j] >> (8 - w));
            i += w;
        }
    } else {
        PutBits5(passcode, i, 1, 0);
        i++;
        for (j = 0; j < 11; j++) {
            PutBits5(passcode, i, 8, pass_bits[j]);
            i += 8;
        }
    }
    w = 19;
    do {
        if (passcode[w])
            break;
    } while (w-- != 0); /* Sierra: unsigned --w >= 0 = no borrow */
    w++;
    j = 0x16;
    for (i = 0; i < w; i++) {
        n = *(unsigned char *)&passcode[i];
        j ^= n;
        weapon_table[w - 1].cost + weapon_table[w - 1].cost;
        passcode[i] = pass_chars[(short)j];
        j = n;
    }
    passcode[i] = 0;
}

short ParsePasscode(void)
{
    unsigned char buf[35];
    unsigned short j;
    unsigned short c;
    unsigned short prev;
    unsigned short i;
    short vz_;

    ATOGGLE(((char *)&passcode_valid)[0], ((char *)&passcode_valid)[1]);
    MemClear(buf, 21L);
    MemClear(pass_bits, 11L);
    prev = 0x16;
    i = 0;
    while ((c = ((unsigned char *)passcode)[i]) != 0) {
        for (j = 0; j < 0x20 && pass_chars[j] != c; j++)
            ;
        j ^= prev;
        buf[i] = j;
        prev = j;
        i++;
    }
    if (!i) {
        passcode_valid = 0;
        return 1;
    }
    prev = i;
    j = 0;
    i = GetBits5(buf, j, 10);
    j += 10;
    if (GetBits5(buf, j++, 1)) {
        c = j;
        j = 0;
        do {
            if (prev = GetBits5(buf, c, 3)) {
                prev--;
                j += prev;
                if (j < 0x58)
                    PutBits8(pass_bits, j, 1, 1);
                j++;
            } else
                j += 7;
            c += 3;
        } while (j < 0x58);
    } else {
        for (c = 0; c < prev; c++) {
            pass_bits[c] = GetBits5(buf, j, 8);
            j += 8;
        }
    }
    c = 0;
    prev = 0;
    j = 0;
    do {
        c += c;
        c += pass_bits[j];
        prev |= pass_bits[j];
        j++;
    } while (j < 11);
    while (c > 0x3FF)
        c -= 0x3FF;
    if (prev && c == i)
        return passcode_valid = 1;
    return passcode_valid = 0;
}

void DecodePasscode(void)
{
    unsigned short pos;
    unsigned short j;
    unsigned short v;
    short t;
    int32_t unused;
    uint32_t m;
    short vz_;

    if (!passcode_valid)
        return;
    for (pos = 0; pos < 4; pos++)
        squad[pos] = 0x12;
    for (pos = 0; pos < 0x13; pos++) {
        team_rec[0].roster[pos].mods = 0;
        team_rec[0].roster[pos].status = -1;
        team_rec[0].roster[(short)pos].name = 0xFF;
        team_rec[0].roster[(short)pos].squad = 0;
        for (j = 0; j < 8; j++) {
            team_rec[0].roster[pos].weapons[j].ammo = 0;
            team_rec[0].roster[pos].weapons[j].type = 0;
        }
    }
    pos = 0;
    m = GetBits(pass_bits, pos, 14);
    pos += 14;
    funds = m * 3000;
    v = GetBits(pass_bits, pos, 4);
    pos += 4;
    for (j = 0; j < v + 1L; j++) {
        DTOGGLE(team_rec[0].roster[0].mods, team_rec[0].roster[0].status);
        team_rec[0].roster[j].mods = (unsigned char)j & 1;
        team_rec[0].roster[j].status = 0x10;
        team_rec[0].roster[(short)j].name = FreeAgentName();
        if (j < 4) {
            squad[j] = j;
            team_rec[0].roster[(short)j].squad = j + 1;
        } else
            team_rec[0].roster[(short)j].squad = 0;
        team_rec[0].roster[j].weapons[0].type = 2;
        ATOGGLE(((char *)&passcode_valid)[0], ((char *)&passcode_valid)[1]);
        team_rec[0].roster[j].weapons[0].ammo = pistol_ammo;
    }
    v = GetBits(pass_bits, pos, 8);
    pos += 8;
    for (j = 0; j < 8; j++) {
        if (v & 0x80) {
            t = pass_weapons[j] - 1;
            weapon_research[t] = 0x960;
            if (weapon_table[t].unlocks && weapon_research[weapon_table[t].unlocks] == -1)
                weapon_research[weapon_table[t].unlocks] = 0;
        }
        v += v;
    }
    v = GetBits(pass_bits, pos, 12);
    pos += 12;
    for (j = 0; j < 0x12; j++) {
        if ((j + 0L) % 3) {
            if (v & 0x800) {
                mod_research[j] = 0x960;
                if (mod_table[(short)j].unlocks && mod_research[mod_table[(short)j].unlocks] == -1)
                    mod_research[mod_table[(short)j].unlocks] = 0;
            }
            v += v;
        }
    }
    for (j = 0; j < 0x32; j++) {
        if (GetBits(pass_bits, pos, 1))
            territories[j].owner = 0;
        pos++;
    }
}

#include "mission_load.h"
#include "mission.h"
#include "squad_ui.h"
#include "mission_result.h"
#include "map_screen.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "maths.h"

short CheckCheats(void)
{
    unsigned short i, j;
    struct agent_rec *p;
    int32_t unused[2];
    cheat_funds = cheat_clock = cheat_all_missions = 0;
    if (!strcmp(passcode, "N1KEHAM")) {
        return cheat_all_missions = 1;
    } else if (!strcmp(passcode, "T1CK2000")) {
        return cheat_clock = 1;
    } else if (!strcmp(passcode, "R0B1999")) {
        cheat_funds = 1;
        funds = 100000000L;
        return 1;
    } else if (!strcmp(passcode, "TALK1NG9")) {
        cheat_funds = cheat_all_missions = 1;
        funds = 100000000L;
        for (i = 0; i < 18; i++)
            if (cheat_funds) mod_research[i] = 2400;
        for (i = 0; i < 20; i++)
            if (weapon_table[i].name != 0xfe) {
                weapon_research[i] = 2400;
                weapon_avail[i] = weapon_avail_init[i];
            }
        return 1;
    } else if (!strcmp(passcode, "HACKER5QVAD")) {
        cheat_funds = cheat_all_missions = 1;
        funds = 100000000L;
        for (i = 0; i < 18; i++)
            if (cheat_funds) mod_research[i] = 2400;
        for (i = 0; i < 20; i++)
            if (weapon_table[i].name != 0xfe) {
                weapon_research[i] = 2400;
                weapon_avail[i] = weapon_avail_init[i];
            }
        for (i = 0; i < 18; i++) {
            p = &team_rec[0].roster[i];
            p->name = FreeAgentName();
            p->status = 16;
            p->mods = (i & 1) + 0x1ffe;
            for (j = 0; j < 8; j++) {
                p->weapons[j].type = cheat_weapons[j];
                p->weapons[j].ammo = max_ammo[cheat_weapons[j]];
            }
        }
        return 1;
    }
    return 0;
}

char TickGameDate(unsigned short ticks)
{
    unsigned char new_day = 0, hour, i;
    int32_t unused;
    short y;
    hour = day_ticks / 3000;
    if (hour != last_hour) {
        last_hour = hour;
        if (!research.state || research.state == 3)
            research.state = AdvanceResearch();
    }
    if (day_ticks >= 0x11940L) {
        new_day = 1;
        day_ticks -= 0x11940L;
        day++;
        last_hour = day_ticks / 3000;
        if (day > 0x16d) {
            day = 1;
            year++;
        }
        for (i = 0; i < 0x32; i++) {
            UpdateTerritoryValue(i);
            y = ((char *)&funds)[0] + ((char *)&funds)[1];
            funds += TerritoryIncome(i);
            territories[i].population += 500 - (int32_t)Random(1000);
        }
        ApplyMonthlyEvents();
    } else {
        if (cheat_clock) {
            day_ticks += (int32_t)ticks << 5;
            mission_time += (int32_t)ticks << 5;
        } else {
            day_ticks += ticks;
            mission_time += ticks;
        }
    }
    return new_day;
}

#define WW (territories[terr].unrest)

short UpdateTerritoryValue(unsigned char terr)
{
    unsigned char j;
    int32_t unused;
    if (!territories[terr].owner) {
        j = 0;
        do {
            if (terr_map[terr].next[j] && territories[terr_map[terr].next[j]].owner)
                WW += 2;
            j++;
        } while (j != 8);
    }
    WW += (territories[terr].tax - 30) / 2;
    if (WW > 30)
        WW -= 2;
    else if (WW < 30)
        WW += 2;
    if (WW < 0)
        WW = 0;
    else if (WW > 0xff)
        WW = 0xff;
}

int32_t TerritoryIncome(unsigned char terr)
{
    int32_t income = 0;
    if (!territories[terr].owner && territories[mission_territory].unrest < 160) {
        income = (territories[terr].population / 1000000L * territories[terr].tax * 14) / 10;
        territories[terr].tax = territories[terr].new_tax;
    }
    return income;
}

short ApplyMonthlyEvents(void)
{
    unsigned char synd, terr, n;
    char pick;
    unsigned char found;
    int32_t unused;
    for (synd = 1; synd < 8; synd++) {
        terr_taken[synd] = 0xff;
        if (!synd) continue;
        terr = CountOwnedTerritories(synd);
        if (terr == 0x32) break;
        if (terr == 0) continue;
        pick = terr;
        if (terr != 1)
            pick = Random(terr - 1) + 1;
        found = 0;
        while (!found) {
            terr = PickOwnedTerritory(pick, synd);
            n = 0;
            do {
                if (terr_map[terr].next[n] && territories[terr_map[terr].next[n] - 1].owner != synd) {
                    if (territories[terr_map[terr].next[n] - 1].owner && Random(100) < 50) {
                        territories[terr_map[terr].next[n] - 1].owner = synd;
                        terr_taken[synd] = terr;
                    }
                    found = 1;
                    break;
                }
                n++;
            } while (n < 8);
            if (!found) break;
        }
    }
}

unsigned char CountOwnedTerritories(char owner)
{
    unsigned char i, n;

    for (i = n = 0; i < 50; i++)
        if (terr_owner[i * 10] == owner)
            n++;
    return n;
}

char PickOwnedTerritory(char n, char owner)
{
    char terr;

    terr = -1;
    while (n) {
        if (++terr >= 50)
            terr = 0;
        if (terr_owner[terr * 10] == owner)
            n--;
    }
    return terr;
}

short PrintDate(short x, short y, short color)
{
    char buf[41];
    uint16_t hour;
    short t;

    hour = day_ticks / 3000;
    if (hour >= 24)
        hour = 23;
    sprintf(buf, "%02d:%02d:%dNC", hour, day, year);
    TextColor(8, 1);
    t = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
    PrintAt(x, y, color, buf);
}
