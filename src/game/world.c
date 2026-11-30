#include "syn.h"
#include "mission_load.h"
#include "stubs.h"
#include "mission.h"
#include "game.h"
#include "agent_anim.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "title.h"
#include "attract.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "hit.h"
#include "maths.h"
#include "move.h"
#include "scenery.h"
#include "scroll.h"
#include "sound.h"
#include "system.h"
#include "util.h"

short PickHudObjective(void)
{
    short i;
    struct obj *o;
    short vz_;

    hud_near = hud_pointer = -1;
    if (!game_flags == 1)
        return;
    for (i = 0; i < 8; i++) {
        if (!objectives[i].done) {
            hud_pointer = objective_pointers[objectives[i].kind];
            switch (objectives[i].kind) {
            case 16:
                *(int32_t *)&objective_pos = *(int32_t *)&(&objectives[0])[i].x;
                if (DistanceSq(focus_obj->x - objective_pos.x, focus_obj->y - objective_pos.y) < 0x100000L) {
                    hud_near = 2;
                    hud_pointer = -1;
                }
                return;
            case 1:
            case 2:
            case 3:
            case 5:
            case 14:
            case 15:
            case 17:
                ATOGGLE(focus_obj->x, focus_obj->y);
                o = (struct obj *)((intptr_t)objects + objectives[i].id);
                ATOGGLE(focus_obj->x, focus_obj->y);
                DATOGGLE(objective_pos.x, objective_pos.y);
                objective_pos = *(struct pt *)&o->x;

                if (DistanceSq(focus_obj->x - objective_pos.x, focus_obj->y - objective_pos.y) < 0x100000L) {
                    ATOGGLE(focus_obj->x, focus_obj->y);
                    hud_near = hud_pointer;
                    hud_pointer = -1;
                }
                return;
            case 10:
            case 11:
            case 18:
            case 19:
                if ((short)objective_pos.x < 0) {
                    hud_pointer = -1;
                    return;
                }
                if (DistanceSq(focus_obj->x - objective_pos.x, focus_obj->y - objective_pos.y) < 0x100000L) {
                    hud_near = hud_pointer;
                    hud_pointer = -1;
                }
                return;
            }
            break;
        }
    }
}

short SetMessage(char *s)
{
    char *dst;
    short len, start, i;

    if (s == message_last)
        return;
    message_last = s;
    message_dirty = 1;
    dst = message_buf;
    len = strlen(s);
    start = (30 - len) / 2;
    len += start;
    for (i = 0; i < 30; i++, dst++)
        if (i < start || i >= len)
            *dst = 32;
        else
            *dst = *s++;
    msg_time = 0;
}

void ShowCompleteMessage(void)
{
    int32_t u;

    if (clock.b8)
        SetMessage(txt_mission_complete[language]);
    else {
        u = (&language)[1] - (&language)[0];
        SetMessage(txt_press_start[language]);
    }
}

void ShowFailedMessage(void)
{
    int32_t u;

    if (clock.b8)
        SetMessage(txt_mission_failed[language]);
    else {
        u = (&language)[1] - (&language)[0];
        SetMessage(txt_press_start[language]);
    }
}

asm("\t.byte\t0x00,0x00");

/* Port: the training hint, with the keyboard key in place of the pad combination (controls.c actions). */
static char *training_text(void)
{
    static const char *keys[11] = {0, 0, 0, 0, "G", "G", "T", "Q", "R", "E", "DEL"};
    static char buf[48];
    char *s = training_texts[training_step][language];
    if (!keys[training_step])
        return s;
    snprintf(buf, sizeof buf, "%s%s", keys[training_step], strchr(s, ' '));
    return buf;
}

short TrainingMessages(void)
{
    int32_t unused;

    if (!training_timer)
        return;
    if (training_timer < 0) {
        training_timer += frame_time;
        if (training_timer < 0)
            return;
        training_timer = 2000;
    } else {
        training_timer -= frame_time;
        if (training_timer <= 0) {
            training_timer = -2000;
            training_step++;
            if (training_step >= 11)
                training_timer = 0;
            return;
        }
    }
    if (!hud_msg) {
        if (training_timer < 800 || clock.b6)
            SetMessage(training_text());
        else
            SetMessage("");
        hud_msg = -1;
    }
}

void PickMessage(void)
{
    short time;
    short i, n;

    if (hud_msg > 0) {
        if (two_players)
            hud_msg = 0;
        else {
            time = (&hud_msg_times[0])[hud_msg];
            if (!msg_time || time) {
                SetMessage(hud_texts[hud_msg][language]);
                (&hud_msg)[2] = (&hud_msg)[0];
                msg_time = time;
                return;
            }
        }
    }
    if (msg_time) {
        (&hud_msg)[0] = (&hud_msg)[2];
        msg_time -= frame_time;
        if (msg_time < 0)
            msg_time = 0;
        return;
    }
    if (hud_msg < 0)
        return;
    n = 0;
    if (!(game_flags & 0xE)) {
        i = 0;
        do {
            if (!objectives[i].done) {
                switch (objectives[i].kind) {
                case 0:
                    break;
                case 5:
                    SetMessage(txt_take_weapon[language]);
                    n = 1;
                    break;
                case 14:
                    SetMessage(txt_destroy_car[language]);
                    n = 1;
                    break;
                case 15:
                    SetMessage(txt_use_car[language]);
                    n = 1;
                    break;
                case 16:
                    SetMessage(txt_evacuate[language]);
                    n = 1;
                    break;
                case 1:
                    SetMessage(txt_persuade[language]);
                    n = 1;
                    break;
                case 3:
                    SetMessage(txt_protect[language]);
                    n = 1;
                    break;
                case 2:
                    SetMessage(txt_assassinate[language]);
                    n = 1;
                    break;
                case 10:
                    SetMessage(txt_destroy_enforcers[language]);
                    n = 1;
                    break;
                case 11:
                    SetMessage(txt_eliminate_agents[language]);
                    n = 1;
                    break;
                case 17:
                    SetMessage(txt_take_object[language]);
                    n = 1;
                    break;
                case 18:
                    SetMessage(txt_eliminate_guards[language]);
                    n = 1;
                    break;
                case 19:
                    SetMessage(txt_eliminate_civilians[language]);
                    n = 1;
                    break;
                }
                if (n) {
                    if (!(objective_msg == (int32_t)i)) {
                        ram_A9F8 = 16;
                        objective_msg = i;
                    }
                    return;
                }
            }
            i++;
        } while (i < 8);
    } else {
        if (game_flags & 2)
            ShowCompleteMessage();
        if (game_flags & 4)
            ShowFailedMessage();
    }
}

void SwitchMissionMusic(void)
{
    unsigned short s;

    if (game_flags & 6)
        return;
    if (combat_music) {
        s = 2;
        if ((combat_music -= frame_time) < 0)
            combat_music = 0;
    } else
        s = 3;
    if (cur_track != s)
        PlayMusic(s);
}

void PauseGame(void)
{
    int32_t saved_clock;
    unsigned short saved_ticks;
    short saved_vbl, saved_anim;
    short cx, cy;
    short nx, ny;
    short vz_;

    if (!(game_flags & 6) && *(char *)&abort_flag < 0 && !(PAD4 & 0xFFFFFFL) && panel_slots[0].portrait >= 0) {
        saved_clock = *(int32_t *)&clock;
        saved_ticks = frame_ticks;
        saved_vbl = vbl_count;
        saved_anim = anim_ticks;
        vbl_refresh = 0;
        *(char *)&abort_flag = 0x7F;
        if (music_on)
            PauseSound();
        ATOGGLE(((char *)&abort_flag)[0], ((char *)&abort_flag)[1]);
        SetMessage(txt_paused[language]);
        UploadMessage();
        cx = cam_x;
        cy = cam_y;
        while (*(char *)&abort_flag >= 0 && !(host_actions() & ACT_QUIT)) {
            *(int32_t *)&clock = saved_clock;
            frame_ticks = saved_ticks;
            vbl_count = saved_vbl;
            anim_ticks = saved_anim;
            nx = cam_x;
            ny = cam_y;
            if (pad_new & 8)
                nx += 4;
            if (pad_new & 4)
                nx -= 4;
            if (pad_new & 2)
                ny += 2;
            if (pad_new & 1)
                ny -= 2;
            ResetDmaQueue();
            ScrollToward(nx, ny, 0);
            c_latch = pad2_c_latch = -1;
            DrawSprites();
            WaitVBlank();
            RefreshVdp();
            EndSprites();
            FlushDma();
            FrameEnd();
        }
        if (PAD4 == -1 || host_actions() & ACT_QUIT) {
            game_flags |= 8;
            game_flags &= ~1;
        } else {
            do {
                *(int32_t *)&clock = saved_clock;
                frame_ticks = saved_ticks;
                vbl_count = saved_vbl;
                anim_ticks = saved_anim;
                ResetDmaQueue();
                ScrollToward(cx, cy, 0);
                c_latch = pad2_c_latch = -1;
                DrawSprites();
                WaitVBlank();
                RefreshVdp();
                EndSprites();
                FlushDma();
                FrameEnd();
            } while (scroll_busy);
            if (music_on)
                ResumeSound();
        }
        ScrollUpdate();
        *(int32_t *)&clock = saved_clock;
        frame_ticks = saved_ticks;
        vbl_count = saved_vbl;
        anim_ticks = saved_anim;
        *(char *)&abort_flag = 0x7F;
        pad_lock = pad2_lock = 0xFF;
        pad2_start_latch = start_latch = 0x7F7F7F7F;
    }
}

void RunPlayerCommands(void)
{
    PlayerCommand(0);
    PlayerCommand(1);
}

void InitPlayerSyndicate(void)
{
    int32_t a;

    ram_AEBA = 1;
    InitSyndicate(0);
}

void InitSyndicate(short i)
{
    short n = i;
    int32_t u;

    MemCopy(team_rec, &team_rec[n], 860L);
    u = (&cur_mission)[1] - (&cur_mission)[0];
    syndicates[n].arg0 = 0;
    syndicates[n].arg1 = 0;
    syndicates[n].arg2 = 0;
    syndicates[n].aA = 0;
    syndicates[n].a6 = 0;
    syndicates[n].team = n;
    syndicates[n].op = 1;
    team_rec[n].first_agent = n * 8;
    team_rec[n].mission = cur_mission;
}

short CanOrder(struct obj *p)
{
    if (p->leader)
        return 0;
    switch ((int32_t)p->type) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 14:
    case 15:
    case 28:
    case 31:
    case 38:
    case 44:
        return 1;
    case 1:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 29:
    case 30:
    case 32:
    case 33:
    case 34:
    case 35:
    case 37:
    case 39:
    case 43:
    case 45:
    case 46:
        return 0;
    }
}

void PlayerCommand(short pteam)
{
    int32_t qblast;
    short team;
    struct syndicate *cmd;
    struct team_record *rec;
    struct obj *p;
    struct obj *q;
    int32_t i;
    struct obj *o;
    short j;
    int32_t blast;
    int32_t k;
    short speed;
    unsigned short x0, y0, x1, y1;
    short u0;
    short tx, ty, ox, dy, oy, dx;
    unsigned char dv;
    unsigned short squad_n;
    char u1[4];
    team = pteam;
    squad_n = squad_max;
    cmd = &syndicates[team];
    rec = &team_rec[team];
    switch (cmd->op) {
    case 0:
        break;
    case 2:
    case 0x22:
        if (!team) {
            game_flags |= 8;
            game_flags &= ~1;
        }
        break;
    case 0x18:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (CanOrder(p))
            p->type = 0;
        p->resume_type = 0;
        break;
    case 0x38:
        for (k = 0; k < squad_n; k++) {
            p = agents + (rec->first_agent + k);
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                if (p->type != 0x1c && CanOrder(p))
                    p->type = 0;
                p->resume_type = 0;
            }
        }
        break;
    case 0x1b:
    case 0x3b:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->type == 0x1c) {
            p->type = 2;
            if (p->ipa[0].level < 0x80)
                p->ipa[0].level = 0x80;
        }
        if (!p->type) {
            if (CanOrder(p))
                p->type = 2;
            p->resume_type = 2;
        }
        p->target_x = cmd->arg0;
        p->target_y = cmd->arg1;
        if ((uint16_t)(p->target_x - map_min_x) >= (uint16_t)map_max_x) {
            if (p->target_x < map_min_x)
                p->target_x = map_min_x;
            else
                p->target_x = map_max_x - 1;
        }
        if ((uint16_t)(p->target_y - map_min_y) >= (uint16_t)map_max_y) {
            if (p->target_y < map_min_y)
                p->target_y = map_min_y;
            else
                p->target_y = map_max_y - 1;
        }
        break;
    case 3:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->type == 0x1c) {
            p->type = 2;
            p->resume_type = 2;
            if (p->ipa[0].level < 0x80)
                p->ipa[0].level = 0x80;
        }
        if (CanStandAt(((short *)cmd)[0], ((short *)cmd)[1])) {
            if (!p->type) {
                if (CanOrder(p))
                    p->type = 2;
                p->resume_type = 2;
            }
            p->target_x = cmd->arg0;
            p->target_y = cmd->arg1;
            if ((uint16_t)(p->target_x - map_min_x) >= (uint16_t)map_max_x) {
                if (p->target_x < map_min_x)
                    p->target_x = map_min_x;
                else
                    p->target_x = map_max_x - 1;
            }
            if ((uint16_t)(p->target_y - map_min_y) >= (uint16_t)map_max_y) {
                if (p->target_y < map_min_y)
                    p->target_y = map_min_y;
                else
                    p->target_y = map_max_y - 1;
            }
            if (*(int32_t *)&p->x == *(int32_t *)&p->target_x)
                p->flags &= 0x7fff;
        }
        break;
    case 0x23:

        q = agents + (rec->sel_agent + rec->first_agent);
        if (cmd->arg0 != q->x || cmd->arg1 != q->y) {
            speed = WalkSpeed(q, q->top_speed) * 2;
            dx = SinScaled(speed, q->dir);
            dy = CosScaled(speed, q->dir);
        } else {
            dy = 0;
            dx = 0;
        }
        if (!CanStandAt(((short *)cmd)[0], ((short *)cmd)[1])) {
            dy = 0;
            dx = 0;
            cmd->arg0 = q->x;
            cmd->arg1 = q->y;
        }
        ox = q->x;
        oy = q->y;
        if (q->vehicle) {
            tx = cmd->arg0 = ox;
            ty = cmd->arg1 = oy;
        } else {
            cmd->arg0 -= rec->sel_agent & 2 ? 0x80 : -0x80;
            cmd->arg1 -= rec->sel_agent & 1 ? 0x80 : -0x80;
            tx = ox - (rec->sel_agent & 2 ? 0x80 : -0x80);
            ty = oy - (rec->sel_agent & 1 ? 0x80 : -0x80);
        }
        for (k = 0; k < squad_n; k++) {
            p = agents + (rec->first_agent + k);
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                if (q->vehicle) {
                    x0 = cmd->arg0;
                    y0 = cmd->arg1;
                    x1 = tx;
                    y1 = ty;
                } else {
                    x0 = cmd->arg0 + (k & 2 ? 0x80 : -0x80);
                    y0 = cmd->arg1 + (k & 1 ? 0x80 : -0x80);
                    x1 = tx + (k & 2 ? 0x80 : -0x80);
                    y1 = ty + (k & 1 ? 0x80 : -0x80);
                }
                if (!CanStandAt(x0, y0)) {
                    x0 = ox;
                    y0 = oy;
                }
                if (!p->type) {
                    if (CanOrder(p))
                        p->type = 2;
                    p->resume_type = 2;
                }
                p->target_x = x0;
                p->target_y = y0;
                if (p == q && p->type == 0x1c) {
                    p->type = 2;
                    p->resume_type = 2;
                    if (p->ipa[0].level < 0x80)
                        p->ipa[0].level = 0x80;
                }
                if (p->resume_type == 2 && p->x == x1 && p->y == y1) {
                    p->flags |= 0x8000;
                    p->dir = q->dir;
                } else {
                    p->target_x = x1 + dx;
                    p->target_y = y1 + dy;
                }
                if ((uint16_t)(p->target_x - map_min_x) >= (uint16_t)map_max_x) {
                    p->flags |= 0x8000;
                    if (p->target_x < map_min_x)
                        p->target_x = map_min_x;
                    else
                        p->target_x = map_max_x - 1;
                }
                if ((uint16_t)(p->target_y - 0x140) >= (uint16_t)map_max_y) {
                    p->flags |= 0x8000;
                    if (p->target_y < 0x140)
                        p->target_y = 0x140;
                    else
                        p->target_y = map_max_y - 1;
                }
                if (p->vehicle && p->vehicle != q->vehicle) {
                    p->type = 7;
                    p->resume_type = 7;
                    p->flags &= ~8;
                }
            }
            if (*(int32_t *)&p->x == *(int32_t *)&p->target_x)
                p->flags &= 0x7fff;
        }
        break;
    case 0x3a:
        for (k = 0; k < squad_n; k++) {
            p = agents + (rec->first_agent + k);
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0) {
                if (CanOrder(p))
                    p->type = 2;
                p->resume_type = 2;
                p->target_x = (cmd->arg0 & 0xff00) + ((k & 2) * 2 - 1 << 9) + ((k & 2) << 7) + 0x40;
                p->target_y = (cmd->arg1 & 0xff00) + ((k & 1) * 2 - 1 << 9) + ((k & 1) << 7) + 0x40;
            }
        }
        break;
    case 4:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (CanOrder(p))
            p->type = 4;
        p->resume_type = 4;
        p->timer = cmd->arg0;
        break;
    case 0x24:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                if (CanOrder(p))
                    p->type = 4;
                p->resume_type = 4;
                p->timer = cmd->arg0;
            }
        break;
    case 5:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (CanOrder(p))
            p->type = 5;
        if (CountItems(p) < 8)
            p->resume_type = 9;
        else
            p->resume_type = p->type;
        p->timer = cmd->arg0;
        break;
    case 0x25:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                if (CanOrder(p))
                    p->type = 5;
                if (CountItems(p) < 8)
                    p->resume_type = 9;
                else
                    p->resume_type = p->type;
                p->timer = cmd->arg0;
            }
        break;
    case 6:
    case 0x26:
        rec->sel_agent = cmd->arg0;
        break;
    case 7:
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        p = agents + (rec->sel_agent + rec->first_agent);
        o = (struct obj *)((intptr_t)objects + cmd->arg0);
        { short vz_; DTOGGLE(cmd->arg2, cmd->a6); }
         p->held = (intptr_t)o - (intptr_t)objects;
        p->reaction = 0;
        break;
    case 0x27:
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;

        p = agents + (rec->sel_agent + rec->first_agent);

        q = (struct obj *)(objects + cmd->arg0);
        { short vz_; DTOGGLE(cmd->arg2, cmd->a6); }

        p->held = (intptr_t)q - (intptr_t)objects;
        p->reaction = 0;
        for (p = agents + rec->first_agent, j = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, j += 4)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400
                && p != agents + (rec->sel_agent + rec->first_agent) && p->hp >= 0) {
                panel_words[j] = -1;
                {
                    struct obj *w;
                    w = (struct obj *)((intptr_t)objects + (unsigned short)ChooseWeapon(p, 0, q->type));
                    if (w->type == q->type)
                        p->held = (intptr_t)w - (intptr_t)objects;
                }
                p->reaction = 0;
            }
        break;
    case 8:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (!p->vehicle) {
            p->target_x = p->x;
            p->target_y = p->y;
        }
        if (p->held) {
            o = (struct obj *)((intptr_t)objects + p->held);
            if (o->hp < 0)
                p->held = ChooseWeapon(p, 0, o->type);
        } else
            PickWeapon(p, 0);
        if (p->held) {
            o = (struct obj *)((intptr_t)objects + p->held);
            if (CanOrder(p) && o->hp >= 0)
                AimAt(p, cmd->arg0, cmd->arg1);
        }
        FollowersAimAt(p, cmd);
        break;
    case 0x28:
        { short vz_; DTOGGLE(cmd->arg2, cmd->a6); }
        for (q = agents + rec->first_agent; q < agents + (rec->first_agent + (int32_t)squad_n); q++) {
            if (q->hp < 0)
                continue;
            if (q->type == 0x1c && q != agents + (rec->sel_agent + rec->first_agent))
                continue;
            { short vz_; DTOGGLE(cmd->arg2, cmd->a6); }
            if (!q->vehicle) {
                q->target_x = q->x;
                q->target_y = q->y;
            }
            if (q->held) {
                p = (struct obj *)(objects + q->held);
                if (p->hp < 0)
                    q->held = ChooseWeapon(q, 0, p->type);
            } else
                PickWeapon(q, 0);
            if (q->held) {
                p = (struct obj *)(objects + q->held);
                if ((int32_t)q->role & 0x400 && p->hp >= 0 && CanOrder(q))
                    AimAt(q, cmd->arg0, cmd->arg1);
            }
            FollowersAimAt(q, cmd);
        }
        break;
    case 9:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (CanOrder(p))
            p->type = 5;
        p->resume_type = 6;
        p->timer = cmd->arg0;
        cmd->arg2 + cmd->a6;
        PickAgentFrame(p);
        break;
    case 0x29:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0) {
                cmd->arg2 + cmd->a6;
                if (CanOrder(p))
                    p->type = 5;
                p->resume_type = 6;
                p->timer = cmd->arg0;
                PickAgentFrame(p);
            }
        break;
    case 10:
    case 0x2a:
        cmd->arg2 + cmd->a6;
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        cmd->arg2 + cmd->a6;
        p = agents + (rec->sel_agent + rec->first_agent);
        if (CanOrder(p)) {
            p->held = cmd->arg0;
            p->type = 10;
            p->resume_type = 10;
            p->timer = cmd->arg0;
            p->reaction = 0;
            PickAgentFrame(p);
        }
        break;
    case 11:
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        p = agents + (rec->sel_agent + rec->first_agent);
        p->held = 0;
        p->reaction = 0;
        break;
    case 0x2b:
        for (p = agents + rec->first_agent, j = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, j += 4)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0) {
                panel_words[j] = -1;
                p->held = 0;
                p->reaction = 0;
            }
        break;
    case 0x19:
        p = agents + (rec->sel_agent + rec->first_agent);
        p->x + p->y;
        if (p->vehicle) {
            p->type = 7;
            p->resume_type = 7;
            p->flags &= ~8;
        }
        break;
    case 0x39:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                p->type = 7;
                p->resume_type = 7;
                p->flags &= ~8;
            }
        break;
    case 0x14:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 0x10)
            break;
        if (cmd->arg0 != 0xffff)
            p->ipa[0].level = cmd->arg0;
        if (cmd->arg1 != 0xffff)
            p->ipa[1].level = cmd->arg1;
        if (cmd->arg2 != -1)
            p->ipa[2].level = cmd->arg2;
        break;
    case 0x34:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0 && !(p->flags & 0x10)) {
                if (cmd->arg0 != 0xffff)
                    p->ipa[0].level = cmd->arg0;
                if (cmd->arg1 != 0xffff)
                    p->ipa[1].level = cmd->arg1;
                if (cmd->arg2 != -1)
                    p->ipa[2].level = cmd->arg2;
            }
        break;
    case 12:
        p = agents + ((int32_t)cmd->arg0 + rec->first_agent);
        if (!(p->flags & 0x10))
            p->ipa[0].level = cmd->arg1;
        break;
    case 0x2c:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0 && !(p->flags & 0x10))
                p->ipa[0].level = cmd->arg1;
        break;
    case 13:
        p = agents + ((int32_t)cmd->arg0 + rec->first_agent);
        if (!(p->flags & 0x10))
            p->ipa[1].level = cmd->arg1;
        break;
    case 0x2d:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0 && !(p->flags & 0x10))
                p->ipa[1].level = cmd->arg1;
        break;
    case 14:
        p = agents + ((int32_t)cmd->arg0 + rec->first_agent);
        if (!(p->flags & 0x10))
            p->ipa[2].level = cmd->arg1;
        break;
    case 0x2e:
        for (p = agents + rec->first_agent; p < agents + (rec->first_agent + (int32_t)squad_n); p++)
            if ((p->type != 0x1c || p == agents + (rec->sel_agent + rec->first_agent)) && (int32_t)p->role & 0x400 && p->hp >= 0 && !(p->flags & 0x10))
                p->ipa[2].level = cmd->arg1;
        break;
    case 15:
        cmd->arg2 + cmd->a6;
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        cmd->arg2 + cmd->a6;
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 8 || p->vehicle)
            break;
        p->type = 0x1c;
        p->resume_type = 0x1c;
        p->count = -1;
        p->held = PickWeapon(p, 0);
        p->ipa[0].level = 0x3f;
        p->ipa[1].level = 0xff;
        p->ipa[2].level = 0xff;
        break;
    case 0x2f:
        for (p = agents + rec->first_agent, j = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, j += 4)
            if ((int32_t)p->role & 0x400 && p->hp >= 0 && !p->vehicle) {
                panel_words[j] = -1;
                if (!(p->flags & 8) && !p->type) {
                    p->type = 0x1c;
                    p->resume_type = 0x1c;
                    p->count = -1;
                    p->held = PickWeapon(p, 0);
                    p->ipa[0].level = 0x3f;
                    p->ipa[1].level = 0xff;
                    p->ipa[2].level = 0xff;
                }
            }
        break;
    case 0x1c:
        cmd->arg2 + cmd->a6;
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        p = agents + (rec->sel_agent + rec->first_agent);
        j = p->held;
        if (CanOrder(p))
            p->type = 0;
        p->resume_type = 0;
        p->held = 0;
        p->reaction = 0;
        if (!j)
            {
                char dv = p->ipa[0].level == 0x80 && p->ipa[1].level == 0x80 && p->ipa[2].level == 0x80 ? 0 : 0x80;
                p->ipa[0].level = dv;
                p->ipa[1].level = dv;
                p->ipa[2].level = dv;
            }
        break;
    case 0x3c:
        p = agents + (rec->sel_agent + rec->first_agent);
        j = p->held;
        dv = p->ipa[0].level == 0x80 && p->ipa[1].level == 0x80 && p->ipa[2].level == 0x80 ? 0 : 0x80;
        for (p = agents + rec->first_agent, x0 = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, x0 += 4)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                panel_words[x0] = -1;
                if (CanOrder(p))
                    p->type = 0;
                p->resume_type = 0;
                p->held = 0;
                p->reaction = 0;
                if (!j) {
                    p->ipa[0].level = dv;
                    p->ipa[1].level = dv;
                    p->ipa[2].level = dv;
                }
            }
        break;
    case 0x10:
        cmd->arg2 + cmd->a6;
        if (cur_mission == 0x33) {
            game_flags |= 8;
            game_flags &= ~1;
        }
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 0x10)
            break;
        if (!(blast = (p->stats & 0x60L) >> 5))
            break;
        if (p->hp < 0)
            break;
        p->held = 0;
        p->reaction = 0;
        for (j = p->vehicle; j; j = o->u.item.prev) {
            o = (struct obj *)((intptr_t)objects + (unsigned short)j);
            if (o->kind == 2) {
                o->hp = -10;
                break;
            }
        }
        p->hp = -1;
        p->flags |= 0x18;
        DropAllItems(p);
        p->type = 0x23;
        p->resume_type = 0x23;
        for (k = 0; k < blast * 2; k++) {
            SoundStub(0x16, 0x7f);
            dv = Random(0xff);
            StartEffect(p->x, p->y, dv, 0, 0, Random(9) + 1); /* the long pushed: owner = its high word 0, type = Random + 1 */
            if (o = AllocEffect(SinScaled(Random((short)(blast << 8)), Random(0xff)) + p->x, CosScaled(Random((short)(blast << 8)), Random(0xff)) + p->y)) {
                o->type = 10;
                o->role = (intptr_t)p - (intptr_t)objects;
            }
            if (o = AllocEffect(SinScaled(Random((short)(blast << 8)), Random(0xff)) + p->x, CosScaled(Random((short)(blast << 8)), Random(0xff)) + p->y)) {
                o->type = 7;
                o->role = (intptr_t)p - (intptr_t)objects;
            }
        }
        break;
    case 0x30:
        if (cur_mission == 0x33) {
            game_flags |= 8;
            game_flags &= ~1;
        }
        for (q = agents + rec->first_agent; q < agents + (rec->first_agent + (int32_t)squad_n); q++)
            if ((int32_t)q->role & 0x400 && q->hp >= 0 && !(q->flags & 0x10) && (qblast = (q->stats & 0x60L) >> 5) && q->hp >= 0) {
                q->held = 0;
                q->reaction = 0;
                q->hp = -1;
                q->flags |= 0x18;
                DropAllItems(q);
                q->type = 0x23;
                q->resume_type = 0x23;
                for (i = 0; i < qblast * 2; i++) {
                     SoundStub(0x16, 0x7f);
                    dv = Random(0xff);
                    StartEffect(SinScaled(0xa0, dv) + q->x, CosScaled(0xa0, dv) + q->y, dv, 0, 0, Random(9) + 1);
                    if (p = AllocEffect(SinScaled(Random((short)(qblast << 8)), Random(0xff)) + q->x, CosScaled(Random((short)(qblast << 8)), Random(0xff)) + q->y)) {
                        p->type = 10;
                        p->role = (intptr_t)q - (intptr_t)objects;
                    }
                    if (p = AllocEffect(SinScaled(Random((short)(qblast << 8)), Random(0xff)) + q->x, CosScaled(Random((short)(qblast << 8)), Random(0xff)) + q->y)) {
                        p->type = 7;
                        p->role = (intptr_t)q - (intptr_t)objects;
                    }
                }
            }
        break;
    case 0x11:
        cmd->arg2 + cmd->a6;
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        cmd->arg2 + cmd->a6;
        p = agents + (rec->sel_agent + rec->first_agent);
        p->held = PickWeapon(p, 0);
        p->ipa[0].level = 0xff;
        p->ipa[1].level = 0xff;
        p->ipa[2].level = 0xff;
        break;
    case 0x31:
        for (p = agents + rec->first_agent, j = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, j += 4)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                panel_words[j] = -1;
                p->held = PickWeapon(p, 0);
                p->ipa[0].level = 0xff;
                p->ipa[1].level = 0xff;
                p->ipa[2].level = 0xff;
                if (p->type == 0x1c || p->resume_type == 0x1c) {
                    p->type = 0;
                    p->resume_type = 0;
                }
            }
        break;
    case 0x16:
        cmd->arg2 + cmd->a6;
        panel_slots[rec->sel_agent + rec->first_agent].weapon = -1;
        cmd->arg2 + cmd->a6;
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 8)
            break;
        p->held = ChooseWeapon(p, 0, cmd->arg0);
        break;
    case 0x36:
        for (p = agents + rec->first_agent, j = 2; p < agents + (rec->first_agent + (int32_t)squad_n); p++, j += 4)
            if ((int32_t)p->role & 0x400 && p->hp >= 0) {
                { short vz_; DATOGGLE(cmd->arg2, cmd->a6); }
                q = (struct obj *)((char *)objects + (uint32_t)p->held);
                if (q >= (struct obj *)items && q->hp < 0 && p->type != 10) {
                    panel_words[j] = -1;
                    p->held = ChooseWeapon(p, 0, q->type);
                }
            }
        break;
    case 0x12:
    case 0x32:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 8)
            break;
        p->type = 0x1f;
        p->resume_type = 0x1f;
        p->target = cmd->arg0;
        p->timer = cmd->arg1;
        break;
    case 0x13:
    case 0x33:
        p = agents + (rec->sel_agent + rec->first_agent);
        if (p->flags & 8)
            break;
        p->type = 0x20;
        p->resume_type = 0x20;
        p->target = cmd->arg0;
        p->timer = cmd->arg1;
        break;
    case 0x17:
    case 0x37:
        ResetSyndicatePersons(team, 2);
        break;
    }
    cmd->op = 0;
}

void SimulateWorld(void)
{
    WindDrift();
    AnimateBackdrop();
    AgentBehavior();
    AnimateBackdrop();
    UpdateItems();
    AnimateBackdrop();
    UpdateEffects();
    AnimateBackdrop();
    UpdateStatics();
    AnimateBackdrop();
    UpdateVehicles();
}

void FreeObject(struct obj *p)
{
    UnlinkObject(p);
    p->kind = 0;
    p->type = 0;
    p->flags = 0x90;
    p->hp = -1;
}

short AnimNext(struct obj *p)
{
    p->anim = *(short *)((char *)anims + 6 + p->anim * 8);
    return *((char *)anims + 5 + p->anim * 8) & 1;
}

short AnimStep(struct obj *pp)
{
    struct obj *p = pp;
    struct anim *a;
    unsigned short h;
    a = &anims[p->anim];
    if (p->faction == 8 && (game_frame & 1) && p->speed < 40) {
        h = p->held;
        if (h && ((struct obj *)((intptr_t)objects + (int32_t)h))->type == 17)
            return AnimNext(p);
        return a->flags & 1;
    }
    p->anim = a->next;
    return ((char *)anims)[5 + p->anim * 8] & 1;
}

short WindDrift(void)
{
    short u;
    wind_dir = Random(9) + wind_dir - 2;
    u = (&wind_speed)[1] - (&wind_speed)[0];
    wind_dx = (sin_table[wind_dir] * wind_speed) >> 8;
    wind_dy = (cos_table[wind_dir] * wind_speed) >> 8;
}

void CursorAddScroll(void)
{
    cursor_x += scroll_dx;
    cursor_y += scroll_dy;
}

short UnlinkObject(struct obj *p)
{
    unsigned short *cell;
    struct obj *o, *q;
    short vz_;

    if (p->flags & 4) {
        cell = (unsigned short *)&grid[((p->y & 0x7F00) >> 3) * 3 + (p->x >> 8)];
        if (p->prev) {
            o = (struct obj *)((intptr_t)objects + p->prev);
            DTOGGLE(p->x, o->x);
            o->next = p->next;
        } else
            *cell = p->next;
        if (p->next) {
            q = (struct obj *)((intptr_t)objects + p->next);
            q->prev = p->prev;
        }
        p->flags &= ~4;
    }
}

short LinkObject(struct obj *p, uint16_t x, uint16_t y)
{
    unsigned short id;
    short *cell;
    struct obj *o;

    if (x >= 0x6000)
        x = (short)x < 0 ? 0 : 0x5F80;
    if (y >= 0x6000)
        y = (short)y < 0 ? 0 : 0x5F80;
    if (!(p->flags & 4)) {
        cell = &grid[(short)((y & 0x7F00L) >> 3) * 3 + (x >> 8)];
        id = (uint16_t)((intptr_t)p - (intptr_t)objects);
        p->prev = 0;
        p->next = *cell;
        if (p->next)
            {
            o = (struct obj *)((intptr_t)objects + p->next);
            o->prev = id;
        }
        *cell = id;
        p->flags |= 4;
    }
    p->x = x;
    p->y = y;
}

short ScanDiagPN(short x, short y)
{
    uint32_t vz_;
    unsigned short id;
    struct obj *q;
    struct obj *o;

    {
    unsigned short i;
    x -= 0x100;
    y += 0x100;
    for (i = 0; i < 6; ) {
        if ((uint16_t)x >= 0x6000 || (uint16_t)y >= 0x6000)
            return 0;
        for (id = grid[((y & 0x7F00) >> 3) * 3 + (x >> 8)]; id; id = o->next) {
            o = (struct obj *)((intptr_t)objects + id);
            if (o->kind == 2 && !o->route && o->role && o->dir == 0xE0) {
                q = (struct obj *)((intptr_t)objects + o->role);
                DATOGGLE(o->dir, o->kind);
                if (q->speed > 0)
                    return 1;
            }
        }
        i++;
        x += 0x100;
        y -= 0x100;
    }
    }
    return 0;
}

short ScanDiagNN(short x, short y)
{
    uint32_t vz_;
    unsigned short id;
    struct obj *q;
    struct obj *o;

    {
    unsigned short i;
    x += 0x100;
    y += 0x100;
    for (i = 0; i < 6; ) {
        if ((uint16_t)x >= 0x6000 || (uint16_t)y >= 0x6000)
            return 0;
        for (id = grid[((y & 0x7F00) >> 3) * 3 + (x >> 8)]; id; id = o->next) {
            o = (struct obj *)((intptr_t)objects + id);
            if (o->kind == 2 && !o->route && o->role && o->dir == 0x20) {
                q = (struct obj *)((intptr_t)objects + o->role);
                DATOGGLE(o->dir, o->kind);
                if (q->speed > 0)
                    return 1;
            }
        }
        i++;
        x -= 0x100;
        y -= 0x100;
    }
    }
    return 0;
}

short ScanDiagPP(short x, short y)
{
    uint32_t vz_;
    unsigned short id;
    struct obj *q;
    struct obj *o;

    {
    unsigned short i;
    x -= 0x100;
    y -= 0x100;
    for (i = 0; i < 6; ) {
        if ((uint16_t)x >= 0x6000 || (uint16_t)y >= 0x6000)
            return 0;
        for (id = grid[((y & 0x7F00) >> 3) * 3 + (x >> 8)]; id; id = o->next) {
            o = (struct obj *)((intptr_t)objects + id);
            if (o->kind == 2 && !o->route && o->role && o->dir == 0xA0) {
                q = (struct obj *)((intptr_t)objects + o->role);
                DATOGGLE(o->dir, o->kind);
                if (q->speed > 0)
                    return 1;
            }
        }
        i++;
        x += 0x100;
        y += 0x100;
    }
    }
    return 0;
}

short ScanDiagNP(short x, short y)
{
    uint32_t vz_;
    unsigned short id;
    struct obj *q;
    struct obj *o;

    {
    unsigned short i;
    x += 0x100;
    y -= 0x100;
    for (i = 0; i < 6; ) {
        if ((uint16_t)x >= 0x6000 || (uint16_t)y >= 0x6000)
            return 0;
        for (id = grid[((y & 0x7F00) >> 3) * 3 + (x >> 8)]; id; id = o->next) {
            o = (struct obj *)((intptr_t)objects + id);
            if (o->kind == 2 && !o->route && o->role && o->dir == 0xA0) {
                q = (struct obj *)((intptr_t)objects + o->role);
                DATOGGLE(o->dir, o->kind);
                if (q->speed > 0)
                    return 1;
            }
        }
        i++;
        x -= 0x100;
        y += 0x100;
    }
    }
    return 0;
}

short TileCrossed(short x, short y)
{
    switch (TILE_AT(y >> 8, (x >> 8))) {
    case 11:
    case 22:
        return ScanDiagPP(x, y);
    case 14:
    case 23:
        return ScanDiagNP(x, y);
    case 15:
    case 24:
        return ScanDiagNN(x, y);
    case 13:
    case 25:
        return ScanDiagPN(x, y);
    case 12:
    case 16:
        if (ScanDiagPP(x, y))
            return 1;
        if (ScanDiagNP(x, y))
            return 1;
        if (ScanDiagNN(x, y))
            return 1;
        if (ScanDiagPN(x, y))
            return 1;
    }
    return 0;
}

short TileWalkable(short x, short y)
{
    unsigned char t = TILE_AT(y >> 8, (x >> 8));

    if (t >= 11 && t <= 16 || t >= 25 && t <= 22)
        return 1;
    return 0;
}

short StepToward(short cur, short target)
{
    short diff;

    if ((diff = (unsigned char)cur - target) < 0) {
        if (diff < -32)
            cur += 32;
        else
            cur -= diff;
    } else if (diff > 0) {
        if (diff > 32)
            cur -= 32;
        else
            cur -= diff;
    }
    return cur;
}

struct obj *FindAtCursorAny(void)
{
    unsigned short id;
    struct obj *o;

    if ((uint16_t)probe_x < 0x6000) {
        if ((uint16_t)probe_y >= 0x6000)
            return 0;
        for (id = grid[((probe_y & 0x7F00) >> 3) * 3 + (probe_x >> 8)]; id; id = o->next) {
            o = (struct obj *)(objects + id);
            if (o->flags & 0x10)
                continue;
            if (o->flags & 0x80)
                continue;
            if (o->kind == 2 && !o->route || o->kind == 1)
                return o;
        }
    }
    return 0;
}

struct obj *FindAtCursor(void)
{
    unsigned short id;
    struct obj *o;

    if ((uint16_t)probe_x < 0x6000) {
        if ((uint16_t)probe_y >= 0x6000)
            return 0;
        for (id = grid[((probe_y & 0x7F00) >> 3) * 3 + (probe_x >> 8)]; id; id = o->next) {
            o = (struct obj *)(objects + id);
            if (o->flags & 0x10)
                continue;
            if (o->flags & 0x80)
                continue;
            if (o->kind == 2 && !o->route)
                return o;
        }
    }
    return 0;
}

short SlowBehind(struct obj *follower, struct obj *lead, uint16_t pgap)
{
    uint16_t gap = pgap;
    short vz_;

    if (!lead->role) {
        follower->speed = 0;
        return;
    }
    lead = (struct obj *)((intptr_t)objects + *(unsigned short *)&lead->role);
    DTOGGLE(lead->x, follower->x);
    if (lead->speed > gap) {
        follower->speed = lead->speed - gap;
        return;
    }
    follower->speed = 0;
}

void SlowDown(struct obj *p, uint16_t n)
{
    if (p->speed > n)
        p->speed = p->speed - n;
    else
        p->speed = 0;
}

short StepCursorCell(unsigned short d)
{
    switch (d) {
    case 0x20:
        probe_x += 256;
        probe_y += 256;
        break;
    case 0x60:
        probe_x += 256;
        probe_y -= 256;
        break;
    case 0xA0:
        probe_x -= 256;
        probe_y -= 256;
        break;
    case 0xE0:
        probe_x -= 256;
        probe_y += 256;
        break;
    default:
        probe_x += sin_table[d];
        probe_y += cos_table[d];
    }
}

short StepCursor(unsigned short d)
{
    switch (d) {
    case 0x20:
        probe_x += 140;
        probe_y += 140;
        break;
    case 0x60:
        probe_x += 140;
        probe_y -= 140;
        break;
    case 0xA0:
        probe_x -= 140;
        probe_y -= 140;
        break;
    case 0xE0:
        probe_x -= 140;
        probe_y += 140;
        break;
    default:
        probe_x += SinScaled(140, d);
        probe_y += CosScaled(140, d);
    }
}

void VehicleLookAhead(struct obj *o, struct obj *p, unsigned short n)
{
    int32_t save;
    unsigned char d0;
    unsigned char dir;
    short i;
    struct obj *q;
    short fail;
    short vz_;

    dir = o->dir;
    fail = -1;
    d0 = dir;
    i = 0;

    for (; i < n; i++) {
        dir = VehicleNextHeading(dir, o);
        if (d0 != dir && fail == -1)
            fail = i;
        StepCursorCell(dir);
        if (i < 3) {
            save = *(int32_t *)&probe_x;
            StepCursor((dir - 0x40) & 0xFF);
            q = FindAtCursor();
            *(int32_t *)&probe_x = save;
            if (!q) {
                StepCursor((dir + 0x40) & 0xFF);
                q = FindAtCursor();
                *(int32_t *)&probe_x = save;
                if (!q)
                    q = FindAtCursorAny();
            }
            if (q) {
                DTOGGLE(p->x, o->x);
                if (q->kind == 2) {
                    if (q != o) {
                        if (i < 1)
                            p->speed = 0;
                        else
                            SlowBehind(p, q, 0x10);
                        fail = 999;
                        break;
                    }
                } else if (p->faction == 8 && !((int32_t)p->role & 2)) {
                    if (i < 1)
                        p->speed = 0;
                    else
                        SlowDown(p, 0x20);
                    fail = 999;
                    break;
                }
            }
        }
    }
    if (p->faction == 8) {
        if (fail != 999) {
            p->speed += 8;
            if (p->speed > p->top_speed)
                p->speed = p->top_speed;
            return;
        }
    } else {
        for (; i < n; i++) {
            dir = VehicleNextHeading(dir, o);
            if (d0 != dir && fail == -1)
                fail = i;
            StepCursorCell(dir);
        }
        if (fail < n && fail >= 0) {
            SlowDown(p, 0x10);
            if (p->speed < p->top_speed / 2)
                p->speed = p->top_speed / 2;
        } else if (fail == -1) {
            p->speed += 4;
            if (p->speed > p->top_speed)
                p->speed = p->top_speed;
        }
    }
}

short DiagonalWallAhead(short x, short y, unsigned char dir)
{
    switch (dir) {
    case 0x20:
        if (TILE_AT((y + 0xC0) >> 8, ((x + 0xC0) >> 8)) == 0x18)
            return 1;
        break;
    case 0x60:
        if (TILE_AT((y - 0xC0) >> 8, ((x + 0xC0) >> 8)) == 0x17)
            return 1;
        break;
    case 0xA0:
        if (TILE_AT((y - 0xC0) >> 8, ((x - 0xC0) >> 8)) == 0x16)
            return 1;
        break;
    case 0xE0:
        if (TILE_AT((y + 0xC0) >> 8, ((x - 0xC0) >> 8)) == 0x19)
            return 1;
        break;
    }
    return 0;
}

short StandableAhead(short x, short y, unsigned char dir, unsigned short n)
{
    short m;

    if (n < 16)
        n = 16;
    m = (n + 1L) * 362 / 256;
    switch (dir) {
    case 0x20:
        x += m;
        y += m;
        break;
    case 0x60:
        x += m;
        y -= m;
        break;
    case 0xA0:
        x -= m;
        y -= m;
        break;
    case 0xE0:
        x -= m;
        y += m;
        break;
    default:
        n++;
        n *= 2;
        x += SinScaled(n, dir);
        y += CosScaled(n, dir);
        break;
    }
    switch (TILE_AT(y >> 8, (x >> 8))) {
    case 12:
    case 16:
    case 22:
    case 23:
    case 24:
    case 25:
        return 1;
    case 15:
        if ((x & 0xFF) > (y & 0xFF))
            return 0;
        return 1;
    case 14:
        if ((x & 0xFF) < 255 - (y & 0xFF))
            return 0;
        return 1;
    case 13:
        if ((x & 0xFF) > 255 - (y & 0xFF))
            return 0;
        return 1;
    case 11:
        if ((x & 0xFF) < (y & 0xFF))
            return 0;
        return 1;
    }
    return 0;
}

short StandableAt(void)
{
    switch (TILE_AT(cursor_y >> 8, (cursor_x >> 8))) {
    case 12:
    case 16:
    case 22:
    case 23:
    case 24:
    case 25:
        return 1;
    case 15:
        if ((cursor_x & 0xFF) > (cursor_y & 0xFF))
            return 0;
        return 1;
    case 14:
        if ((cursor_x & 0xFF) < 255 - (cursor_y & 0xFF))
            return 0;
        return 1;
    case 13:
        if ((cursor_x & 0xFF) > 255 - (cursor_y & 0xFF))
            return 0;
        return 1;
    case 11:
        if ((cursor_x & 0xFF) < (cursor_y & 0xFF))
            return 0;
        return 1;
    }
    return 0;
}

short VehicleHeading(unsigned char dir, struct obj *p)
{
    short vz_;
    unsigned char t;
    struct obj *o;

    t = (Angle(heading_x - probe_x, heading_y - probe_y) & 0xC0) + 0x20;
    o = (struct obj *)((intptr_t)objects + p->role);
    if (o->faction == 8) {
        if (StandableAhead(probe_x, probe_y, t, o->speed))
            return t;
        DATOGGLE(o->faction, o->speed);
        o->speed = 0;
        return t;
    }
    if (DiagonalWallAhead(probe_x, probe_y, t))
        return t;
    if (DiagonalWallAhead(probe_x, probe_y, dir))
        return dir;
    if (DiagonalWallAhead(probe_x, probe_y, ((dir - 0x40) & 0xFF)))
        return ((dir - 0x40) & 0xFF);
    if (DiagonalWallAhead(probe_x, probe_y, ((dir + 0x40) & 0xFF)))
        return ((dir + 0x40) & 0xFF);
    SlowDown(o, 0x40);
    if (o->speed < 0x20)
        o->speed = 0x20;
    switch (p->dir) {
    case 0x20:
        t = TILE_AT((p->y + 0x42) >> 8, ((p->x + 0x42) >> 8));
        break;
    case 0x60:
        t = TILE_AT((p->y - 0x42) >> 8, ((p->x + 0x42) >> 8));
        break;
    case 0xA0:
        t = TILE_AT((p->y - 0x42) >> 8, ((p->x - 0x42) >> 8));
        break;
    case 0xE0:
        t = TILE_AT((p->y + 0x42) >> 8, ((p->x - 0x42) >> 8));
        break;
    default:
        t = TILE_AT((p->y) >> 8, ((p->x) >> 8));
    }
    switch (t) {
    case 15:
    case 24:
        return 0x20;
    case 14:
    case 23:
        return 0x60;
    case 11:
    case 22:
        return 0xA0;
    case 13:
    case 25:
        return 0xE0;
    case 0:
        switch (p->dir) {
        case 0x20:
            return 0xE0;
        case 0x60:
            return 0x20;
        case 0xA0:
            return 0x60;
        case 0xE0:
            return 0xA0;
        }
    }
    return dir;
}

short VehicleNextHeading(unsigned char dir, struct obj *p)
{
    short vz_;
    int32_t unused;
    struct obj *o = (struct obj *)((intptr_t)objects + p->role);

    if (o->faction == 8) {
        DTOGGLE(o->faction, o->speed);
        dir = (Angle(heading_x - probe_x, heading_y - probe_y) & 0xC0) + 0x20;
        if (StandableAhead(probe_x, probe_y, dir, o->speed))
            return dir;
        return dir;
    }
    if (DiagonalWallAhead(probe_x, probe_y, dir))
        return dir;
    if (DiagonalWallAhead(probe_x, probe_y, ((dir - 0x40) & 0xFF)))
        return ((dir - 0x40) & 0xFF);
    if (DiagonalWallAhead(probe_x, probe_y, ((dir + 0x40) & 0xFF)))
        return ((dir + 0x40) & 0xFF);
    return dir;
}

void MoveCursorSliding(unsigned short n, unsigned short dir)
{
    unsigned short m = n * 0xB5L >> 8;
    unsigned short cx = cursor_x & 0xFF00;
    unsigned short cy = cursor_y & 0xFF00;

    switch (dir) {
    case 0x20:
        cursor_x += m;
        if (TILE_AT((int32_t)cy >> 8, ((int32_t)cx >> 8)) == 0x18) {
            cursor_y = (cursor_y & 0xFF00) + (cursor_x & 0xFF);
            if ((cursor_x & 0xFF00L) != cx)
                cursor_y += 0x100;
        } else
            cursor_y += m;
        break;
    case 0xE0:
        cursor_x -= m;
        if (TILE_AT((int32_t)cy >> 8, ((int32_t)cx >> 8)) == 0x19) {
            cursor_y = (cursor_y & 0xFF00) + (~cursor_x & 0xFF);
            if ((cursor_x & 0xFF00L) != cx)
                cursor_y += 0x100;
        } else
            cursor_y += m;
        break;
    case 0x60:
        cursor_x += m;
        if (TILE_AT((int32_t)cy >> 8, ((int32_t)cx >> 8)) == 0x17) {
            cursor_y = (cursor_y & 0xFF00) + (~cursor_x & 0xFF);
            if ((cursor_x & 0xFF00L) != cx)
                cursor_y -= 0x100;
        } else
            cursor_y -= m;
        break;
    case 0xA0:
        cursor_x -= m;
        if (TILE_AT((int32_t)cy >> 8, ((int32_t)cx >> 8)) == 0x16) {
            cursor_y = (cursor_y & 0xFF00) + (cursor_x & 0xFF);
            if ((cursor_x & 0xFF00L) != cx)
                cursor_y -= 0x100;
        } else
            cursor_y -= m;
        break;
    }
}

void DriveVehicle(struct obj *pdriver, struct obj *pcar)
{
    struct obj *car;
    struct obj *driver;
    unsigned char heading;
    unsigned short vid;
    unsigned short id;
    short s;
    unsigned short r;
    int32_t unused;
    short vz_;

    driver = pdriver;
    car = pcar;
    if (car->route)
        return;
    if (!((struct vehicle *)car)->top_speed)
        return;
    if ((short)driver->flags < 0 && ((uint16_t)(cursor_x / 128 - view_cell_x - 2 + view_ex / 8) >= 0x24 + view_ex / 4 || (uint16_t)(cursor_y / 128 - view_cell_y - 2 + view_above / 4) >= 0x28 + (view_above + view_below - 48) / 4)) {
        driver->speed = 0;
        *(int32_t *)&cursor_x = *(int32_t *)&car->x;
        return;
    }
    *(int32_t *)&probe_x = *(int32_t *)&cursor_x;
    *(int32_t *)&heading_x = *(int32_t *)&driver->target_x;
    VehicleLookAhead(car, driver, 6);
    heading_x = (heading_x & 0xFF00) + 0x80;
    heading_y = (heading_y & 0xFF00) + 0x80;
    *(int32_t *)&probe_x = *(int32_t *)&cursor_x;
    heading = VehicleHeading(car->dir, car);
    if ((cursor_x & 0xFF) >= 0x28 && (cursor_x & 0xFF) < 0xD8)
        car->dir = heading;
    if (!((int32_t)driver->role & 2) && ((int32_t)*(unsigned short *)&car->events & 0x200)) {
        driver->speed = 0;
        car->events &= ~0x200;
    }
    if ((uint16_t)(cursor_x - heading_x + 0x100) <= 0x200 && (uint16_t)(cursor_y - heading_y + 0x100) <= 0x200
        && TILE_AT(cursor_y >> 8, (cursor_x >> 8)))
        GoalReached(driver);
    if (driver->speed > 0) {
        id = grid[((car->y & 0x7F00) >> 3) * 3 + (car->x >> 8)];
        if (driver->faction == 8) {
            car->dir = heading;
            MoveCursorDir(driver->speed, car->dir);
        } else
            MoveCursorSliding(driver->speed, car->dir);
        if (driver->speed >= 0x40) {
            s = cursor_x - probe_x;
            if (s < 0)
                s = -s;
            s += 4;
            s &= 0xFFE0;
            probe_x += 4;
            probe_x &= 0xFFE0;
            probe_y += 4;
            probe_y &= 0xFFE0;
            if (cursor_x > probe_x)
                probe_x += s;
            else
                probe_x -= s;
            if (cursor_y > probe_y)
                probe_y += s;
            else
                probe_y -= s;
        }
        if ((short)driver->flags < 0 && ((uint16_t)(cursor_x / 128 - view_cell_x - 2 + view_ex / 8) >= 0x24 + view_ex / 4 || (uint16_t)(cursor_y / 128 - view_cell_y - 2 + view_above / 4) >= 0x28 + (view_above + view_below - 48) / 4)) {
            driver->speed = 0;
            *(int32_t *)&cursor_x = *(int32_t *)&car->x;
            return;
        }
        if (!StandableAt()) {
            driver->speed = 0;
            *(int32_t *)&cursor_x = *(int32_t *)&car->x;
        }
        MoveObject(car, cursor_x, cursor_y);
        vid = (uint16_t)((intptr_t)car - (intptr_t)objects);
        while (id) {
            driver = (struct obj *)(objects + id);
            id = driver->next;
            switch (driver->kind) {
            case 1:
                r = driver->vehicle;
                DTOGGLE(driver->x, driver->y);
                while (r) {
                    car = (struct obj *)objects;
                    car = (struct obj *)((char *)car + (uint32_t)r);
                    if (car->kind == 2)
                        break;
                    r = car->vehicle;
                }
                driver->faction + driver->flags;
                break;
            case 4:
                DTOGGLE(driver->x, driver->y);
                if (!(r = driver->u.item.owner))
                    continue;
                r = ((struct obj *)((intptr_t)objects + r))->vehicle;
                while (r) {
                    car = (struct obj *)objects;
                    car = (struct obj *)((char *)car + (uint32_t)r);
                    if (car->kind == 2)
                        break;
                    r = car->vehicle;
                }
                break;
            default:
                continue;
            }
            if (r == vid)
                MoveObject(driver, cursor_x, cursor_y);
        }
    }
}
