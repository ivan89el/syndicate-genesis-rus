#include "syn.h"
#include "mission_load.h"
#include "stubs.h"
#include "mission.h"
#include "game.h"
#include "world.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "mission_result.h"
#include "equip.h"
#include "research.h"
#include "controls.h"
#include "gfx.h"
#include "hit.h"
#include "maths.h"
#include "panel.h"
#include "scenery.h"
#include "screens.h"
#include "scroll.h"
#include "sound.h"
#include "system.h"
#include "util.h"

void DrawSprites(void)
{
    ResetSprites();
    DrawObjects();
    DrawTargetMarkers();
    FixedSprites();
    RefreshAgentPanel();
    LinkSprites();
    BlankSprites();
}

void PlayGame(char loaded)
{
    uint32_t warmup;
    unsigned short i;
    unsigned char saved_ticks;
    int32_t u1, u2, u3, u4;

    if (!loaded) {
        GameSetup();
        DecodePasscode();
        CheckCheats();
        strategy_sel = 1;
    }
    u1 = (&cur_screen)[1] - (&cur_screen)[0];
    while (!(game_flags & 0x10)) {
        if (!strategy_sel) {
            if (game_flags & 2)
                InfoScreen(1);
            if (game_flags & 4)
                InfoScreen(2);
            prev_screen = 0xff;
        }
        StrategyScreens();
        ResetMissionResults();
        InitPlayerSyndicate();
        i = 0;
        do {
            if (team_rec[0].roster[squad[i]].squad)
                RefillAmmo(i);
            i++;
        } while (i < 0x12);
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
        music_on = 1;
        combat_music = 0;
        FadeIn();
        PlayMusic(3);
        warmup = 0;
        game_frame = warmup;
        vbl_count = warmup;
        anim_ticks = warmup;
        frame_ticks = warmup;
        while (game_flags & 1) {
            frame_time = frame_ticks;
            frame_ticks -= frame_time;
            vbl_last = vbl_count;
            vbl_count -= vbl_last;
            SwitchMissionMusic();
            PauseGame();
            ResetDmaQueue();
            ClearSoundRequests();
            AdvanceScenery(((int32_t)*(unsigned short *)&frame_time + 1) / 2);
            if (warmup)
                ReadControls();
            LatchPadState();
            RunPlayerCommands();
            SimulateWorld();
            AdvanceScenery((int32_t)(short)(*(unsigned short *)&frame_time >> 1));
            RunTriggers();
            TickGameDate((int32_t)*(unsigned short *)&frame_time << 2);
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
            if (scroll_busy && !(game_flags & 8)) {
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
        }
        StopMusic();
        StubF604();
        SaveMissionAgents(0);
        ApplyMissionResult();
        strategy_sel = 0;
    }
    if (game_flags & 0x20)
        InfoScreen(3);
    if (game_flags & 0x40)
        InfoScreen(4);
}

void EventStub()
{
}

void MissionFailedB(void)
{
    if (!(game_flags & 4)) {
        ram_A9F8 = 16;
        game_flags &= ~2;
        game_flags |= 4;
        ram_AA04 = ram_A9E0;
        mission_over = 1;
        SoundStub(24, 127);
        if (music_on)
            PlayMusic(4);
    }
}

void MissionFailed(void)
{
    if (!(game_flags & 6)) {
        ram_A9F8 = 16;
        game_flags |= 4;
        ram_AA04 = ram_A9E0;
        mission_over = 1;
        SoundStub(24, 127);
        if (music_on)
            PlayMusic(4);
    }
}

short MissionComplete(void)
{
    if (!(game_flags & 6)) {
        ShowCompleteMessage();
        ram_A9F8 = 16;
        game_flags |= 2;
        ram_AA04 = ram_A9E0;
        SoundStub(23, 127);
        mission_over = 1;
        if (music_on)
            PlayMusic(1);
    }
}

short CheckObjectives(void)
{
    short vz_;
    uint32_t i;
    unsigned short dead;
    uint32_t pending;
    unsigned short count;
    int32_t cnt;
    uint32_t j;
    struct obj *p;
    char unused[16];

    dead = 0;
    count = 0;
    if (!(game_flags & 6)) {
        end_timer = 1000;
        for (p = agents; p < agents + 4; p++)
            if (p->kind) {
                count++;
                if (p->hp < 0)
                    dead++;
            }
        if (dead == count) {
            MissionFailed();
            return;
        }
        *(short *)&objective_pos = -1;
        i = 0;
        pending = 0;
        for (; i < 8; i++) {
            switch (objectives[i].kind) {
            case 0:
                objectives[i].done = 1;
                continue;
            case 1:
                p = (struct obj *)((intptr_t)objects + objectives[i].id);
                DTOGGLE(p->x, p->y);
                if (p->flags & 0x10) {
                    MissionFailed();
}
                if (pending)
                    continue;
                objectives[i].done = 0;
                DTOGGLE(p->x, p->y);
                p->role |= 0x20;
                if (!p->leader)
                    break;
                p = (struct obj *)((char *)objects + (uint32_t)p->leader);
                if (p->leader)
                    p = (struct obj *)((char *)objects + p->leader);
    DATOGGLE(p->x, p->y);
                if (p->leader < (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects)) {
    p->x + p->y;
                    objectives[i].done = 1;
p->x + p->y;
                    continue;
                }
                pending = 1;
                continue;
            case 2:
                p->x + p->y;
                if (pending || objectives[i].done)
                    continue;
                p = (struct obj *)((intptr_t)objects + objectives[i].id);
DATOGGLE(p->x, p->y);
                if (p->hp < 0 || p->leader && p->leader < (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects)) {
p->x + p->y;
                    objectives[i].done = 1;
p->x + p->y;
}
p->x + p->y;
                break;
            case 3:
                if (objectives[i].done)
                    continue;
                if (((struct obj *)((intptr_t)objects + (int32_t)(uint32_t)objectives[i].id))->flags & 0x10) {
                    MissionFailed();
}
                break;
            case 5:
            case 0x11:
                p = (struct obj *)((intptr_t)objects + objectives[i].id);
DTOGGLE(p->x, p->y);
                if (!p->kind) {
                    MissionFailed();
}
                if (pending)
                    continue;
                objectives[i].done = 0;
                if (!((struct item *)p)->owner)
                    break;
                p = (struct obj *)((intptr_t)objects + *(unsigned short *)&((struct item *)p)->owner);
                if (p->leader)
                    p = (struct obj *)((char *)objects + p->leader);
p->x + p->y;
                if (p->leader < (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects)) {
                    p->x + p->y;
                    objectives[i].done = 1;
                    continue;
                }
                pending = 1;
                continue;
            case 10:
                if (pending || objectives[i].done)
                    continue;
                for (p = agents + 4; p < agents_end; p++)
                    if (p->kind == 1 && (int32_t)p->role & 4 && !(p->flags & 0x10)
                        && (!p->leader || p->leader >= (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects))) {
                        DATOGGLE(p->x, p->y);
                        objective_pos = *(struct pt *)&p->x;
                        DTOGGLE(p->x, p->y);
                        break;
                    }
                if (p == agents_end) {
                    objectives[i].done = 1;
}
                break;
            case 11:
                if (pending || objectives[i].done)
                    continue;
                cnt = 0;
                for (p = agents + 4; p < agents_end; p++) {
                    pending = 0;
                    if (p->kind == 1 && (int32_t)p->role & 0x1000) {
                        DTOGGLE(p->x, p->y);
                        DTOGGLE(p->x, p->y);
                        if (p->leader && p->leader < (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects))
                            pending = 1;
                        p->x + p->y;
                        if (!(p->flags & 0x10) && !pending) {
                            cnt++;
                            objective_pos = *(struct pt *)&p->x;
                        }
                    }
                }
                if (!cnt) {
                    objectives[i].done = 1;
}
                break;
            case 14:
                if (pending || objectives[i].done)
                    continue;
                if (((struct obj *)((intptr_t)objects + (int32_t)(uint32_t)objectives[i].id))->flags & 0x10) {
                    objectives[i].done = 1;
}
                break;
            case 15:
                if (objectives[i].done)
                    continue;
                p = (struct obj *)((intptr_t)objects + (int32_t)(uint32_t)objectives[i].id);
                if (p->flags & 0x10) {
                    DTOGGLE(p->x, p->y);
                    MissionFailed();
}
                DTOGGLE(p->x, p->y);
                if (pending)
                    continue;
                if (p->role && p->role < (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects)) {
                    objectives[i].done = 1;
}
                break;
            case 16:
                if (pending)
                    break;
                cnt = 0;
                for (p = agents; p < agents + 4; p++)
                    if ((int32_t)p->role & 0x400 && !(p->flags & 0x10)
                        && DistanceSq(p->x - (int32_t)objectives[i].x, p->y - (int32_t)objectives[i].y) > 0x400000)
                        break;
                if (p == agents + 4)
                    cnt = 1;
                if (i >= 1)
                    for (j = 0; j < i; j++) {
                        switch (objectives[j].kind) {
                        case 1:
                            p = (struct obj *)((intptr_t)objects + (int32_t)(uint32_t)objectives[j].id);
                            if ((p->flags & 0x10) == 0)
                                goto dist;
                            break;
                        case 5:
                        case 0x11:
                            p = (struct obj *)((intptr_t)objects + (int32_t)(uint32_t)objectives[j].id);
                        dist:
                            if (DistanceSq(p->x - (int32_t)objectives[i].x, p->y - (int32_t)objectives[i].y) > 0x400000)
                                cnt = 0;
                            break;
                        case 0: case 2: case 3: case 4: case 6: case 7: case 8: case 9: case 0xa: case 0xb: case 0xc: case 0xd: case 0xe: case 0xf: case 0x10: case 0x12: case 0x13:
                            break;
                        }
                    }
                if (++cnt == 2) {
                    objectives[i].done = 1;
                    continue;
                }
                pending = 1;
                continue;
            case 0x12:
                if (pending || objectives[i].done)
                    continue;
                for (p = agents + 4; p < agents_end; p++)
                    if (p->kind == 1 && (int32_t)p->role & 8 && !(p->flags & 0x10)
                        && (!p->leader || p->leader >= (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects))) {
                        p->x + p->y;
                        objective_pos = *(struct pt *)&p->x;
                        break;
                    }
                if (p == agents_end) {
                    objectives[i].done = 1;
}
                break;
            case 0x13:
                if (pending || objectives[i].done)
                    continue;
                for (p = agents + 4; p < agents_end; p++)
                    if (p->kind == 1 && (int32_t)p->role & 1 && !(p->flags & 0x10)
                        && (!p->leader || p->leader >= (uint16_t)((intptr_t)(agents + 4) - (intptr_t)objects))) {
                        objective_pos = *(struct pt *)&p->x;
                        p->x + p->y;
                        break;
                    }
                if (p == agents_end) {
                    objectives[i].done = 1;
}
                p->x + p->y;
                p->x + p->y;
                break;
            case 4: case 6: case 7: case 8: case 9: case 12: case 13:
            default:
                continue;
            }
            pending = 1;
        }
        if (!pending)
            for (i = pending; i < 8; i++)
                if (objectives[i].done != 1)
                    pending = 1;
        if (!pending)
            MissionComplete();
    } else {
        for (p = agents; p < agents + 4; p++)
            if (p->kind) {
                count++;
                if (p->hp < 0)
                    dead++;
            }
        if (dead == count) {
            dead = 0;
            count = 0;
            for (; count < 18; count++)
                if (!team_rec[0].roster[(short)count].squad && team_rec[0].roster[count].status >= 0)
                    dead++;
            if (!dead)
                MissionFailedB();
        }
        if (game_flags & 6) {
            DTOGGLE(ram_7000.x, ram_7000.y);
            if (game_flags & 4)
                end_timer -= frame_time;
            if (PAD4 == 0xff000000 || end_timer <= 0) {
                *(char *)&abort_flag = 0x7f;
                game_flags &= ~1;
            }
        }
    }
}
