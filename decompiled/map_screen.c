#include "syn.h"
#include "main.h"
#include "mission.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "mission_result.h"
#include "map_screen.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "system.h"

int MapScreen()
{
    short vz_;
    unsigned char j;
    unsigned char tick;
    short x;
    unsigned char first;
    unsigned short tries;
    char buf[48];
    long u;

    ram_B5F8 = ram_B38C = tick = 0;
    InitMapDisplay();
    menu_focus = 0;
    UploadPlane(1);
    first = 1;
    a_latch = abort_flag = 0x7f;
    frame_ticks = 0;
    RefreshMapIcons();
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        ResetSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        MoveMapCursor(1);
        focus_bar = menu_focus == 0;
        focus_info = 0;
        focus_list = menu_focus == 1;
        u = (&cur_screen)[1] - (&cur_screen)[0];
        PrintMapTitle(txt_map[language]);
        x--;
        tick++;
        if (TickGameDate(frame_time)) {
            if (research.state == 1)
                ResetResearch();
            j = 0;
            do {
                if (terr_taken[j] < 0x32) {
                    ATOGGLE(((char *)&language)[0], ((char *)&language)[1]);
                    terr_colors[(vz_ = *(&syndicate_colors[territories[tick].owner] - ((unsigned char *)territories)[x]), (char *)syndicate_colors + ((unsigned char *)territories)[x], terr_map[terr_taken[j]].country)] = syndicate_colors[territories[terr_taken[j]].owner];
                    u = (&cur_screen)[1] - (&cur_screen)[0];
                }
                terr_taken[j] = 0xff;
                j++;
            } while (j < 8);
        }
        PrintDate(0x108, 9, 0x20);
        UpdateMapIcons(map_sel, tick);
        if (ram_A99C && debug_capture) {
            territories[map_sel].owner = 0;
            RefreshMapIcons();
        }
        UploadMapIcons();
        PrintTerritoryInfo(map_sel);
        UploadTerritoryIcon(map_sel);
        DrawLine(terr_pos[terr_map[map_sel].pos][0] + 0xbL, terr_pos[terr_map[map_sel].pos][1] + 9L, terr_map[map_sel].x + 3L, terr_map[map_sel].y + 1L, ((*(unsigned long *)&clock >> 5) & 3) + 7);
        QueueSprite(terr_pos[terr_map[map_sel].pos][0] + 3L, terr_pos[terr_map[map_sel].pos][1] + 1L);
        MissionSelectIcons();
        if (focus_list)
            DrawIconFrame(0xfa, 0x1e, 0x44, 0x90);
        LinkSprites();
        OverlayMap();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        OverlayUpload();
        FlushDma();
        UploadPlane(0);
        if (first) {
            first = 0;
            ApplyPalettes();
        }
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
        if (!btn_a && b_latch < 0 && !btn_c && !abort_flag && pad_dir == -1) {
            pad_lock = 0xff;
            b_latch = 0x7f;
            tries = 0;
            do {
                map_sel++;
                if (map_sel >= 0x32)
                    map_sel = 0;
                if ((char)MissionAvailable(map_sel))
                    break;
            } while (++tries < 0x32);
        } else if (btn_b)
            b_latch = 0x7f;
        if (!btn_a && btn_b && !btn_c && !abort_flag && !pad_lock)
            map_sel = ((unsigned long)PickDirTargetAt((char *)terr_map + (int)(map_sel * 16), terr_map, 0x10, 0x32) - (unsigned long)terr_map) >> 4;
        if ((!btn_a && !btn_b && !btn_c && *(char *)&abort_flag < 0 && can_start) ||
            (a_latch < 0 && !(&btn_b)[0] && !(&btn_b)[1] && !abort_flag && !menu_focus && strategy_sel != cur_screen)) {
            if (*(char *)&abort_flag < 0)
                strategy_sel = 7;
            cur_mission = terr_map[map_sel].mission;
            mission_territory = map_sel;
            return 0;
        }
        if (!btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock && !territories[map_sel].owner &&
            territories[map_sel].unrest != 0xff && menu_focus == 1) {
            switch (pad_dir) {
            case 0:
                AdjustTerritoryTax(5, map_sel);
                pad_lock = 0xff;
                break;
            case 4:
                AdjustTerritoryTax(-5, map_sel);
                pad_lock = 0xff;
                break;
            }
        }
    }
}

int RefreshMapIcons()
{
    unsigned char i, color;

    i = 0;
    do {
        color = syndicate_colors[territories[i].owner];
        terr_colors[terr_map[i].country] = color;
        i++;
    } while (i != 0x32);
}

PrintTerritoryInfo(pterr)
unsigned char pterr;
{
    short vz_;
    char buf[40];
    char unused[4];
    char *text;
    unsigned char terr = pterr;
    text = country_names[terr_map[terr].country][language];
    TextCursor(0x100, 0x20);
    text = PrintWrap(0x20, text, 0xe);
    TextCursor(0x100, 0x28);
    if (*text)
        PrintWrap(0x20, text, 0xf);
    text = txt_pop[language];
    PrintAt(0xfe + (0x3e - strlen(text) * 8) / 2, 0x34, 0x30, text);
    ATOGGLE(((char *)&language)[0], ((char *)&language)[1]);
    sprintf(buf, "%ld", territories[terr].population);
    PrintAt(0xfe + (0x3e - strlen(buf) * 4) / 2, 0x40, 0x20, buf);
    text = txt_tax[language];
    if (!territories[terr].owner || territories[terr].unrest == 0xff) {
        PrintAt(0x100, 0x4c, 0x30, text);
        PrintTerritoryTax(terr);
        text = txt_stat[language];
        PrintAt(0xfe + (0x3e - strlen(text) * 8) / 2, 0x64, 0x30, text);
    } else {
        PrintAt(0x100, 0x4c, 0x30, text);
        PrintAt(0x11c, 0x58, 0x20, "??");
        PrintAt(0x126, 0x4c, 0x20, "??");
        if ((char)MissionAvailable(terr) == 1)
            ;
    }
    if (!territories[terr].owner || territories[terr].unrest == 0xff) {
        if (territories[terr].unrest < 0x2f)
            sprintf(buf, txt_very_happy[language]);
        else if (territories[terr].unrest < 0x5f)
            sprintf(buf, txt_happy[language]);
        else if (territories[terr].unrest < 0xa0)
            sprintf(buf, txt_content[language]);
        else if (territories[terr].unrest < 0xd1)
            sprintf(buf, txt_unhappy[language]);
        else if (territories[terr].unrest < 0xfe)
            sprintf(buf, txt_discontent[language]);
        else
            sprintf(buf, txt_rebellious[language]);
    } else
        sprintf(buf, "%s", team_rec[territories[terr].owner].name);
    PrintAt(0xfe + (0x3e - strlen(buf) * 4) / 2, 0x70, 0x20, buf);
}

int UpdateMapIcons(pterr, ptick)
unsigned char pterr, ptick;
{
    register unsigned char tick;
    unsigned char i;
    register unsigned char j;
    char color;
    unsigned char terr;
    long unused;
    short vz_;

    tick = ptick;
    terr = pterr;

    if (!territories[terr].owner && territories[terr].unrest != 0xff) {
        i = 0;
        do {
            if (terr_map[terr].next[i]) {
                color = syndicate_colors[territories[terr_map[terr].next[i] - 1].owner];
                if (tick & 8)
                    color = -color;
                if ((char)MissionAvailable(terr_map[terr].next[i] - 1))
                    terr_colors[terr_map[terr_map[terr].next[i] - 1].country] = color;
            }
            i++;
        } while (i != 8);
    }
    vz_ = player_colour;
    j = 0;
    do {
        if (territories[j].unrest == 0xff) {
            ((char *)&player_colour)[0] + ((char *)&player_colour)[1];
            color = syndicate_colors[player_colour];
            if (tick & 8)
                color = -color;
            terr_colors[terr_map[j].country] = color;
        }
        j++;
    } while (j != 0x32);
}

unsigned char MissionAvailable(pterr)
unsigned char pterr;
{
    unsigned char terr = pterr;
    unsigned char j, other, next;
    if (cheat_all_missions) return 1;
    if (territories[terr].owner || territories[terr].unrest == 0xff) {
        if ((terr_map[terr].mission == 1 && (territories[terr].owner || territories[terr].unrest == 0xff)) || territories[terr].unrest == 0xff) return 1;
        for (other = 0; other < 0x32; other++) {
            if (!territories[other].owner && territories[other].unrest != 0xff) {
                j = 0;
                do {
                    next = terr_map[other].next[j] - 1;
                    if (next == pterr) return 1;
                    j++;
                } while (j != 8);
            }
        }
    }
    return 0;
}

PrintTerritoryTax(pterr)
unsigned char pterr;
{
    char buf[40];
    short tax_color, arrow_color;
    long unused;
    unsigned char terr = pterr;
    tax_color = (clock.b7 && focus_list) ? 0x28 : 0x20;
    arrow_color = (clock.b7 && focus_list) ? 0x38 : 0x30;
    sprintf(buf, "%d", (int)((territories[terr].population / 1000000L * (long) territories[terr].new_tax * 14) / 10));
    PrintAt(0x126, 0x4c, 0x20, buf);
    sprintf(buf, "%d;", territories[terr].new_tax);
    PrintAt((3 - strlen(buf)) * 4 / 2 + 0x11a, 0x58, tax_color, buf);
    if (!territories[terr].owner && territories[terr].unrest != 0xff && focus_list) {
        PrintAt(0x106, 0x58, arrow_color, "c");
        PrintAt(0x12c, 0x58, arrow_color, "d");
    }
}

void AdjustTerritoryTax(delta, pterr)
char delta;
unsigned char pterr;
{
    char tax;
    unsigned char terr = pterr;

    tax = territories[terr].new_tax + delta;
    if (tax < 0)
        tax = 0;
    else if (tax > 100)
        tax = 100;
    territories[terr].new_tax = tax;
}

void Stub02052E()
{
}
