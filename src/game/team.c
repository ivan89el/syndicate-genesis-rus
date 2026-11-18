#include "syn.h"
#include "mission.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "team.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "system.h"

short TeamScreen(void)
{
    short cryo;
    short i, j;
    struct slot *cryo_slots;
    struct slot *agent_slots;
    char **prompt;
    short y;
    char buf[42];

    SetupTeamScreen();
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
        if (screen_state_shown == screen_state) {
            UploadBodyGfx();
            UploadPortraitGfx();
        }
        TeamBackdrop();
        UploadWeaponIcon();
        ResetSprites();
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
        PrintMapTitle(txt_team[language]);
        TickGameDate(frame_time);
        if (research.state == 1)
            ResetResearch();
        PrintDate(0x108, 9, 0x20);
        PrintCash();
        SelectAgentInput();
        cryo = list_sel;
        cryo_slots = team_rec[0].roster[cryo - 1].weapons;
        if (team_rec[0].roster[cryo - 1].status > -1)
            agent_slots = (struct slot *)team_rec[0].roster[squad[sel_agent]].weapons;
        else
            agent_slots = 0;
        switch (screen_state) {
        case 0:
            slot_sel = -1;
            SelectListInput();
            DrawAgentRoster();
            if (!focus_list || clock.b8)
                PrintAt((0x6e - strlen(txt_cryo_stasis[language]) * 4) / 2 + 0xce, 0x2c, focus_list ? 0x20 : 0x28, txt_cryo_stasis[language]);
            else {
                sprintf(buf, "A:%s", txt_select[language]);
                PrintAt((0x6e - strlen(buf) * 8) / 2 + 0xce, 0x2c, 0x30, buf);
            }
            y = team_rec[0].roster[cryo - 1].status > -1 ? 1 : 0;
            {
                short k;

                k = 0;
                if (screen_state = ButtonChoice(k, y, k, k))
                    portrait_shown = body_shown = -1;
            }
            if (focus_list)
                DrawIconFrame(0xCA, 0x1E, 0x74, 0x90);
            break;
        case 1:
            DrawAgentPortrait(cryo);
            if (team_rec[0].roster[cryo - 1].status > -1)
                screen_state = ButtonChoice(2, 1, 1, 0);
            else
                screen_state = ButtonChoice(1, 1, 1, 0);
            if (!screen_state)
                portrait_shown = body_shown = -1;
            break;
        case 2:
            DrawAgentPortrait(cryo);
            if (InSquad(cryo))
                prompt = txt_deselect;
            else if (squad[sel_agent] >= 0x12)
                prompt = txt_select;
            else
                prompt = txt_replace;
            prompt = (char **)prompt[language];
            PrintPromptLow(prompt, txt_cancel[language], 0);
            screen_state = ButtonChoice(2, 0, 2, 0);
            if (screen_state != 2) {
                if (btn_a)
                    ToggleSquadMember(cryo, sel_agent);
                if (btn_c)
                    portrait_shown = body_shown = -1;
            }
            break;
        case 3:
            if (!cryo_slots->type) {
                slot_sel = -1;
                screen_state = 0;
                break;
            }
            if (slot_sel < 0 || !cryo_slots[slot_sel].type)
                slot_sel = 0;
            SelectSlotInput(cryo_slots);
            PrintShopInfo(2, cryo_slots[slot_sel].type);
            if (!team_rec[0].roster[squad[sel_agent]].squad || cryo_slots == agent_slots || (unsigned short)CountSlots(agent_slots) >= 8)
                screen_state = ButtonChoice(3, 3, 3, 0);
            else {
                PrintAt((0x6e - strlen(txt_transfer[language]) * 8) / 2 + 0xce, 0xa0, clock.b7 ? 0x30 : 0x38, txt_transfer[language]);
                screen_state = ButtonChoice(4, 3, 4, 0);
            }
            break;
        case 4:
            SelectSlotInput(cryo_slots);
            PrintShopInfo(2, cryo_slots[slot_sel].type);
            PrintAt((0x6e - strlen(txt_transfer[language]) * 8) / 2 + 0xce, 0xa0, clock.b7 ? 0x30 : 0x38, txt_transfer[language]);
            screen_state = ButtonChoice(4, 3, 4, 0);
            if (screen_state == 3) {
                i = cryo_slots[slot_sel].type;
                j = cryo_slots[slot_sel].ammo;
                AddSlot(agent_slots, i, j);
                RemoveSlot(cryo_slots, slot_sel);
                if (!cryo_slots[slot_sel].type)
                    slot_sel--;
            }
            break;
        }
        if (screen_state_shown != screen_state) {
            FlushDma();
            continue;
        }
        if (!screen_state) {
            if (sel_agent_ok) {
                PrintHeading(team_rec[0].roster[squad[sel_agent]].name, 0);
                PrintModNames(team_rec[0].roster[squad[sel_agent]].mods);
                DrawWeaponSlots(team_rec[0].roster[squad[sel_agent]].weapons);
            }
        } else if (team_rec[0].roster[cryo - 1].status > -1) {
            PrintHeading(team_rec[0].roster[cryo - 1].name, 0);
            PrintModNames(team_rec[0].roster[cryo - 1].mods);
            DrawWeaponSlots((char *)((struct agent_rec *)team_rec + cryo) + 0x1A);
        }
        StubB1DA();
        DrawAgentPanels();
        MissionSelectIcons();
        LinkSprites();
        BlankSprites();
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

short TeamBackdrop(void)
{
    if (screen_state >= 0 && screen_state_shown == screen_state) return;
    screen_state_shown = screen_state;
    switch (screen_state) {
    case 0: LoadPanelGfx(roster_panel_gfx); break;
    case 1:
    case 2: LoadPanelGfx(portrait_panel_gfx); break;
    case 3:
    case 4: LoadPanelGfx(info_panel_gfx); break;
    default: return;
    }
}
