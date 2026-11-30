#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "game.h"
#include "world.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "title.h"
#include "attract.h"
#include "map_screen.h"
#include "brief.h"
#include "team.h"
#include "equip.h"
#include "research.h"
#include "agent_panel.h"
#include "controls.h"
#include "gfx.h"
#include "hit.h"
#include "maths.h"
#include "move.h"
#include "panel.h"
#include "scenery.h"
#include "screens.h"
#include "scroll.h"
#include "sound.h"
#include "system.h"
#include "save.h"

short InfoScreen(unsigned short kind)
{
    unsigned char wait_key;
    short timeout;
    char *text;

    timeout = 2000;
    switch (kind) {
    case 1:
        text = txt_info_complete[language];
        ScreenBriefA();
        wait_key = 1;
        break;
    case 2:
        text = txt_info_failed[language];
        ScreenBriefB();
        wait_key = 1;
        break;
    case 3:
        text = txt_new_empire[language];
        ScreenBriefA();
        wait_key = 0;
        timeout = 1000;
        break;
    case 4:
        text = ((char **)hud_texts)[language];
        ScreenBriefB();
        wait_key = 0;
        break;
    }
    TextColor(0x18, 1);
    PrintAt(20 - strlen(text), 0xc, 0x18, text);
    UploadPlane(0);
    UploadPlane(1);
    FadeIn();
    abort_flag = 0x7f;
    do {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        WaitVBlankAll();
        timeout -= frame_time;
    } while (timeout > 0 && (!wait_key || abort_flag != 0xff));
    if (kind == 3)
        ScrollText(credits_text);
    if (!wait_key)
        FadeOut();
}

unsigned char AttractStart(void)
{
    Attract(0);
}

short Attract(char live)
{
    char unused[4];
    uint32_t warmup;
    unsigned short i;
    unsigned char saved_players;
    unsigned char last_start;
    short (*input)();
    short saved_seed;
    int32_t saved_clock;
    struct agent_rec *rec;

    input = PlayDemoInput;
    saved_players = two_players;
    two_players = 0;
    saved_seed = rng_seed;
    rng_seed = 0;
    GameSetup();
    cur_mission = 0x34;
    StartMission(cur_mission);

    i = 0;
loop:
    {
        rec = &team_rec[0].roster[i];
        rec->mods = ((unsigned char)i & 1) + 0x1FFE;
        {
            unsigned short j;

            for (j = 0; j < 8; j++) {
                rec->weapons[j].type = *(demo_weapons + j);
                rec->weapons[j].ammo = max_ammo[demo_weapons[j]];
            }
        }
    }
    if (++i < 0x12)
        goto loop;
    ResetMissionResults();
    InitPlayerSyndicate();
    SetupMissionScreen();
    InitSceneryScripts(scenery_id);
    RebuildGrid();
    ResetSyndicatePersons(0, 2);
    PickUpCellItems();
    ResetControls();
    SetScroll(((agents[0].x >> 8) - 10) * 2, ((agents[0].y >> 8) - 12) * 2);
    ChooseCamera();
    ScrollToward(view_x, view_y, 0);
    RefreshVdp();
    demo_pos = 0;
    last_start = 0;
    music_on = 1;
    combat_music = 0;
    FadeIn();
    PlayMusic(3);
    if (!is_pal)
        while (ntsc_cycle)
            WaitVBlankAll();

    warmup = 0;
    game_frame = warmup;
    vbl_count = warmup;
    anim_ticks = warmup;
    frame_ticks = warmup;
    saved_clock = *(int32_t *)&clock;
    *(int32_t *)&clock = warmup;
    while (game_flags & 1) {
        frame_ticks -= (frame_time = frame_ticks);
        vbl_last = vbl_count;
        vbl_count -= vbl_last;
        SwitchMissionMusic();
        ResetDmaQueue();
        ClearSoundRequests();
        AdvanceScenery((*(unsigned short *)&frame_time + 1L) / 2);
        if (!live)
            abort_flag = last_start;
        if (warmup) {
            if (!(char)(*input)())
                ReadControls();
            else
                game_flags &= ~1;
        }
        last_start = abort_flag;
        LatchPadState();
        AdvanceScenery((*(unsigned short *)&frame_time + 1L) / 2);
        RunPlayerCommands();
        SimulateWorld();
        RunTriggers();
        if (game_flags & 1)
            CheckObjectives();
        AnimateBackdrop();
        ChooseCamera();
        ScrollToward(view_x, view_y, 1);
        DrawSprites();
        AnimateBackdrop();
        PickHudObjective();
        UpdateScanner(focus_obj->x / 256, focus_obj->y / 256);
        PickMessage();
        UploadMessage();
        AnimateBackdrop();
        game_frame++;
        PlayQueuedSound();
        while (*(unsigned short *)&vbl_count < *(unsigned short *)&frame_wait - 1L)
            host_frame();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        FlushDma();
        FrameEnd();
        if (scroll_busy) {
            unsigned char b;

            b = frame_ticks;
            do {
                ResetDmaQueue();
                ScrollToward(view_x, view_y, 0);
                DrawSprites();
                if (is_pal)
                    UpdateScanner(focus_obj->x / 256, focus_obj->y / 256);
                WaitVBlank();
                RefreshVdp();
                EndSprites();
                FlushDma();
                FrameEnd();
            } while (scroll_busy);
            frame_ticks = b;
        }
        {
            short vz_;

            vz_ = saved_players;
        }
        ScrollUpdate();
        if (warmup < 3)
            warmup++;
        if (!live && *(char *)&abort_flag < 0)
            break;
    }
    StopMusic();
    two_players = saved_players;
    rng_seed = saved_seed;
    *(int32_t *)&clock += saved_clock;
    FadeOut();
    return (game_flags & 1) ? 1 : 0;
}

short PlayDemoInput(void)
{
    unsigned char in;

    in = demo_input[demo_pos];
    if (in == 0xff)
        return 1;
    if (in & 0x80) {
        if (!abort_flag)
            abort_flag = 0xff;
    } else
        abort_flag = 0;
    btn_a = (in & 0x40) ? -1 : 0;
    btn_b = (in & 0x20) ? -1 : 0;
    btn_c = (in & 0x10) ? -1 : 0;
    in &= 0xf;
    pad_dir = in;
    switch (in) {
    case 0: pad_new = 1; break;
    case 1: pad_new = 9; break;
    case 2: pad_new = 8; break;
    case 3: pad_new = 0xa; break;
    case 4: pad_new = 2; break;
    case 5: pad_new = 6; break;
    case 6: pad_new = 4; break;
    case 7: pad_new = 5; break;
    default:
        pad_new = 0;
        pad_dir = -1;
    }
    demo_pos++;
    return 0;
}

short TrainingScreen(void)
{
    unsigned char saved_players = two_players;
    unsigned char saved_ticks;
    short idle;
    short y;

    GameSetup();
    cur_mission = 0x33;
    StartMission(cur_mission);
    ResetMissionResults();
    InitPlayerSyndicate();
    SetupMissionScreen();
    InitSceneryScripts(scenery_id);
    RebuildGrid();
    ResetSyndicatePersons(0, 2);
    y = ((char *)&focus_obj)[0] + ((char *)&focus_obj)[1];
    {
        unsigned short i;

        i = 0;
        do {
            agents[i].stats = 8;
            i++;
        } while (i < 4);
    }
    PickUpCellItems();
    RandomizeTraining();
    ResetControls();
    SetScroll(((agents[0].x >> 8) - 10) * 2, ((agents[0].y >> 8) - 12) * 2);
    ChooseCamera();
    ScrollToward(view_x, view_y, 0);
    RefreshVdp();
    music_on = 1;
    combat_music = 0;
    FadeIn();
    PlayMusic(3);
    {
        uint32_t warmup = 0;

        game_frame = warmup;
        vbl_count = warmup;
        anim_ticks = warmup;
        frame_ticks = warmup;
        training_timer = 0xe890;
        training_step = warmup;
        idle = 6000;
        while (game_flags & 1) {
            frame_ticks -= (frame_time = frame_ticks);
            vbl_last = vbl_count;
            vbl_count -= vbl_last;
            SwitchMissionMusic();
            ResetDmaQueue();
            ClearSoundRequests();
            AdvanceScenery((*(unsigned short *)&frame_time + 1L) / 2);
            if (pad_dir >= 0 || PAD4 || pad2_dir >= 0 || pad2_start)
                idle = 6000;
            if (warmup)
                ReadControls();
            LatchPadState();
            AdvanceScenery((*(unsigned short *)&frame_time + 1L) / 2);
            RunPlayerCommands();
            SimulateWorld();
            RunTriggers();
            CheckObjectives();
            AnimateBackdrop();
            ChooseCamera();
            ScrollToward(view_x, view_y, 1);
            DrawSprites();
            AnimateBackdrop();
            PickHudObjective();
            UpdateScanner(focus_obj->x / 256, focus_obj->y / 256);
            TrainingMessages();
            PickMessage();
            UploadMessage();
            AnimateBackdrop();
            game_frame++;
            PlayQueuedSound();
            while (*(unsigned short *)&vbl_count < *(unsigned short *)&frame_wait - 1L)
                host_frame();
            WaitVBlank();
            RefreshVdp();
            EndSprites();
            FlushDma();
            FrameEnd();
            if (scroll_busy) {
                saved_ticks = frame_ticks;
                do {
                    ResetDmaQueue();
                    ScrollToward(view_x, view_y, 0);
                    DrawSprites();
                    if (is_pal)
                        UpdateScanner(focus_obj->x / 256, focus_obj->y / 256);
                    WaitVBlank();
                    RefreshVdp();
                    EndSprites();
                    FlushDma();
                    FrameEnd();
                } while (scroll_busy);
                frame_ticks = saved_ticks;
            }
            ScrollUpdate();
            if (warmup < 3)
                warmup++;
            idle -= frame_time;
            if (idle <= 0)
                break;
        }
    }
    StopMusic();
    two_players = saved_players;
    FadeOut();
    return (game_flags & 1) == 0;
}

short RandomizeTraining(void)
{
    unsigned short i;
    unsigned short mask;
    unsigned short set;
    unsigned short n;
    unsigned short len;
    int32_t unused;

    n = Random(5);
    mask = 0;
    while (n) {
        n--;
        set = Random(4);
        while ((int32_t)(1 << set) & mask)
            set = (set + 1L) % 4;
        mask |= 1 << set;
        for (i = 0; training_static_sets[set][i] >= 0; i++)
            FreeObject(training_static_sets[set][i] + (struct static_obj *)statics);
    }
    if (!mask)
        mask = 1;
    set = Random(4);
    while (!((int32_t)(1 << set) & mask))
        set = (set + 1L) % 4;
    for (i = 0; i < 4; i++)
        MoveObject(&agents[i], training_starts[set * 4 + i].x << 8, training_starts[set * 4 + i].y << 8);
    for (n = 0; n < 4; n++) {
        for (len = 0; training_agent_sets[n][len] >= 0; len++)
            ;
        if ((int32_t)(1 << n) & mask) {
            set = Random(len - 1L);
            while (set) {
                set--;
                i = Random(len);
                while (!agents[training_agent_sets[n][i]].kind)
                    i = (i + 1L) % len;
                DestroyAllItems(&agents[training_agent_sets[n][i]]);
                FreeObject(&agents[training_agent_sets[n][i]]);
            }
        } else {
            for (i = 0; i < len; i++) {
                DestroyAllItems(&agents[training_agent_sets[n][i]]);
                FreeObject(&agents[training_agent_sets[n][i]]);
            }
        }
    }
}

short StrategyScreens(void)
{
    unsigned short i;

    prev_screen = 0xff;
    sel_agent = 0;
    do {
        StopMusic();
        (&cur_screen)[0] = (&cur_screen)[1];
        abort_flag = 0x7f;
        switch (strategy_sel) {
        case 0:
            DebriefScreen();
            break;
        case 1:
            MapScreen();
            break;
        case 2:
            BriefScreen();
            break;
        case 3:
            TeamScreen();
            break;
        case 4:
            EquipScreen();
            break;
        case 5:
            ModsScreen();
            break;
        case 6:
            ResearchScreen();
            break;
        case 7:
            break;
        case 8:
            strategy_sel = (unsigned char)(prev_screen - 1) < 6 ? prev_screen : 1;
            SaveLoadScreen(1);
            break;
        default:
            strategy_sel = 1;
        }
        i = 0;
        squad_size = i;
        do {
            if (team_rec[0].roster[squad[i]].squad)
                squad_size++;
            i++;
        } while (i < 4);
        if (MissionAvailable(map_sel))
            StartMission(cur_mission);
        prev_screen = cur_screen;
    } while (strategy_sel != 7);
}
