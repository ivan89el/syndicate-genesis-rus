#include "syn.h"
#include "mission_load.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "brief.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "map_icons.h"
#include "screens.h"
#include "system.h"

int BriefScreen()
{
    int t;
    unsigned long len;
    unsigned short x;
    unsigned short *packed;
    char *buf;
    char *text;

    SetupBriefScreen();
    t = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
    buf = objects;
    packed = brief_texts[language];
    len = *packed++;
    Unpack(packed, len, buf);
    text = (char *)((long)buf + ((unsigned short *)buf)[mission_idx]);
    menu_focus = 0;
    focus_bar = 0xff;
    TextColor(8, 1);
    x = (-strlen(text) + 31) / 2;
    text = PrintAt(x + 0x84L, 5, 8, text);
    TextAt(0x85, 5);
    PutChar(8, 0xd);
    while (*text) {
        PutChar(8, 0xd);
        text = PrintWrap(8, text, 0x1e);
    }
    ApplyPalettes();
    a_latch = abort_flag = 0x7f;
    frame_ticks = 0;
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (unsigned char)(frame_time = frame_ticks);
        vbl_count = 0;
        LatchPadState();
        ResetSprites();
        ResetDmaQueue();
        OverlayClear();
        ClearPlaneBuf(0);
        PrintMapTitle(txt_mission_brief[language]);
        TickGameDate(frame_time);
        if (research.state == 1)
            ResetResearch();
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
        if ((btn_a || btn_b || btn_c || *(char *)&abort_flag >= 0 || !can_start) && (a_latch >= 0 || btn_b || btn_c || abort_flag || strategy_sel == cur_screen))
            continue;
        break;
    }
    if (*(char *)&abort_flag < 0)
        strategy_sel = 7;
}
