#include "syn.h"
#include "stubs.h"
#include "mission.h"
#include "game.h"
#include "world.h"
#include "behaviour.h"
#include "items.h"
#include "effects_input.h"
#include "squad_ui.h"
#include "attract.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "hit.h"
#include "maths.h"
#include "move.h"

int SpawnEffects(x, y, owner)
short x, y, owner;
{
    struct effect *p;

    for (p = effect_pool; p < effect_pool + 64; p++) {
        if (p->kind == 0) {
            p->kind = 3;
            p->x = x;
            p->y = y;
            p->flags = 0;
            p->anim = 0;
            p->shown_frame = -1;
            LinkObject(p, p->x, p->y);
            p->type = 0x29;
            p->owner = owner;
        }
    }
}

void UpdateEffects()
{
    struct effect *spawn;
    struct effect *p;
    short i, j;
    unsigned long radius;
    short anim;
    short x, y;
    char blk;
    unsigned char angle;
    long unused;
    short vz_;

    free_effects = 0x20;
    for (p = game_frame & 1 ? effect_pool : effect_pool + 1; p < effect_pool + 64; p += 2) {
        p->sound = 0xff;
        if (p->kind) {
            anim = 0;
            cursor = *(long *)&p->x;
            switch (p->type) {
            case 0:
                free_effects--;
                break;
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                p->x + p->y;
                AnimNext(p);
                break;
            case 7:
                if (!*(unsigned char *)((long)tile_map + tile_map[cursor_y >> 8] + (cursor_x >> 8)))
                    FreeObject(p);
                p->x + p->y;
                j = Random(7);
                for (i = 0; i < j; i++)
                    AnimNext(p);
                p->hp = Random(5) + 20;
                p->type++;
                anim = 0xf3;
            case 8:
                if (--p->hp < 0)
                    p->type++;
                AnimNext(p);
                HitArea(p, cursor_x, cursor_y, 0x80, 8);
                break;
            case 9:
                FreeObject(p);
                break;
            case 10:
                SoundStub(9, 0x7f);
                p->sound = 2;
                for (i = cursor_x - 0x180; i < cursor_x + 0x280; i += 0x100)
                    for (j = cursor_y - 0x180; j < cursor_y + 0x280; j += 0x100)
                        HitArea(p, i, j, 0x80, 0x80);
                p->type++;
                anim = 0x186;
            case 11:
                for (i = 0; i < 2; i++)
                    SpawnEffects((long)Random(0xff) + cursor_x - 0x80, (long)Random(0xff) + cursor_y - 0x80, p->owner);
                if (AnimNext(p))
                    p->type++;
                break;
            case 12:
                FreeObject(p);
                break;
            case 13:
                SoundStub(9, 0x7f);
                p->sound = 2;
                for (i = cursor_x - 0x80; i < cursor_x + 0x180; i += 0x100)
                    for (j = cursor_y - 0x80; j < cursor_y + 0x180; j += 0x100)
                        HitArea(p, i, j, 0x80, 0x80);
                p->type++;
            case 14:
                anim = 0x186;
                for (i = 0; i < 10; i++)
                    SpawnEffects((long)Random(0xff) + cursor_x - 0x80, (long)Random(0xff) + cursor_y - 0x80, p->owner);
                if (AnimNext(p))
                    p->type++;
                break;
            case 15:
                FreeObject(p);
                break;
            case 16:
                SoundStub(9, 0x7f);
                p->sound = 2;
                HitArea(p, cursor_x, cursor_y, 0x80, 0x80);
                p->type++;
                anim = 0x186;
            case 17:
                if (AnimNext(p))
                    p->type++;
                break;
            case 18:
                FreeObject(p);
                break;
            case 0x1d:
                p->x + p->y;
                p->type++;
                p->flags |= 0x80;
                if (p->owner < (unsigned)((long)(agents + 4) - (long)objects))
                    shots_fired++;
                p->x + p->y;
                anim = 0x17e;
            case 0x1e:
                i = p->hp < 8 ? p->hp : 7;
                for (; i >= 0; i--) {
                    cursor_x += (&sin_table[0])[p->dir] >> 1;
                    cursor_y += (&cos_table[0])[p->dir] >> 1;
                    if ((blk = tile_blocks[*(unsigned char *)((long)tile_map + tile_map[cursor_y >> 8] + (cursor_x >> 8))]) > 0
                        || (unsigned)cursor_x >= 0x6000 || (unsigned)cursor_y >= 0x6000) {
                        cursor_x += sin_table[(unsigned char)(p->dir + 0x80)] >> 1;
                        cursor_y += cos_table[(unsigned char)(p->dir + 0x80)] >> 1;
                        p->hp = -10;
                        break;
                    }
                    if (HitTest(p, 0x40)) {
                        if (p->owner < (unsigned)((long)(agents + 4) - (long)objects))
                            shots_hit++;
                        p->x + p->y;
                        p->hp = -1;
                        break;
                    }
                    p->hp--;
                }
                if (p->hp >= 0) {
                    MoveObject(p, cursor_x, cursor_y);
                    break;
                }
                if (p->hp == -10) {
                    if (Random(2)) {
                        FreeObject(p);
                        break;
                    }
                    p->hp = -1;
                }
                MoveObject(p, -(long)Random(0x40) + cursor_x + 0x20, -(long)Random(0x40) + cursor_y + 0x20);
                p->type++;
                p->flags &= ~0x80;
                break;
            case 0x1f:
                if (AnimNext(p))
                    FreeObject(p);
                break;
            case 0x20:
                p->type++;
                anim = 0x17f;
                break;
            case 0x21:
                for (i = 0; i < 4; i++) {
                    MoveCursorDir((long)Random(0xb) + 0x72, p->dir);
                    CursorAddScroll();
                    HitArea(p, cursor_x, cursor_y, 0x20, 8);
                    if (tile_blocks[*(unsigned char *)((long)tile_map + tile_map[cursor_y >> 8] + (cursor_x >> 8))] > 0
                        || !p->hp--) {
                        p->type++;
                        break;
                    }
                    if (!Random(3))
                        AnimNext(p);
                }
                MoveObject(p, cursor_x, cursor_y);
                break;
            case 0x22:
                if (AnimNext(p))
                    FreeObject(p);
                break;
            case 0x26:
                p->flags |= 0x80;
                p->type++;
                if (p->owner < (unsigned)((long)(agents + 4) - (long)objects))
                    shots_fired++;
            case 0x27:
                p->x + p->y;
                for (i = 0; i < p->hp; i++) {
                    cursor_x += (&sin_table[0])[p->dir] >> 2;
                    cursor_y += (&cos_table[0])[p->dir] >> 2;
                    if (HitArea(p, cursor_x, cursor_y, 0x40, 0x10) && p->owner < (unsigned)((long)(agents + 4) - (long)objects))
                        shots_hit++;
                    p->x + p->y;
                    if (tile_blocks[*(unsigned char *)((long)tile_map + tile_map[cursor_y >> 8] + (cursor_x >> 8))] > 0)
                        break;
                }
                MoveObject(p, cursor_x, cursor_y);
                p->type++;
                p->flags &= ~0x80;
                anim = 0x185;
                break;
            case 0x28:
                if (AnimNext(p))
                    FreeObject(p);
                break;
            case 0x29:
                p->type++;
                p->hp = 0;
                anim = 0x187;
            case 0x2a:
                CursorAddScroll();
                HitArea(p, cursor_x, cursor_y, 0x20, 8);
                MoveObject(p, cursor_x, cursor_y);
                p->hp++;
                if (p->hp == 2) {
                    if (AnimNext(p))
                        FreeObject(p);
                    p->hp = 0;
                }
                break;
            case 0x2b:
                FreeObject(p);
                break;
            case 0x2c:
                p->type++;
                p->flags |= 0x80;
            case 0x2d:
                for (i = 0; i < 6 && p->hp >= 0; i++, p->hp--) {
                    cursor_x += (&sin_table[0])[p->dir] >> 1;
                    cursor_y += (&cos_table[0])[p->dir] >> 1;
                    if (tile_blocks[*(unsigned char *)((long)tile_map + tile_map[cursor_y >> 8] + (cursor_x >> 8))] > 0
                        || HitTest(p, 0) || (unsigned)cursor_x >= 0x6000 || (unsigned)cursor_y >= 0x6000) {
                        p->x + p->y;
                        p->hp = -1;
                        break;
                    }
                    if (!(i & 3) && (spawn = AllocEffect(cursor_x, cursor_y))) {
                        spawn->type = 0x2f;
                        spawn->owner = p->owner;
                        spawn->dir = p->dir;
                    }
                }
                if (p->hp < 0)
                    p->type++;
                MoveObject(p, cursor_x, cursor_y);
                break;
            case 0x2e:
                MoveObject(p, cursor_x, cursor_y);
                p->flags &= ~0x80;
                p->type = 10;
                i = 0;
                do {
                    x = SinScaled(Random(0x1b8), Random(0xff)) + cursor_x;
                    y = CosScaled(Random(0x1b8), Random(0xff)) + cursor_y;
                    if (tile_blocks[*(unsigned char *)((long)tile_map + tile_map[y >> 8] + (x >> 8))] > 0
                        && (spawn = AllocEffect(x, y))) {
                        spawn->type = 7;
                        spawn->owner = p->owner;
                    }
                    i++;
                } while (i < 8);
                break;
            case 0x2f:
                p->type++;
                anim = 0xf4;
            case 0x30:
                MoveCursorDir((long)Random(0x1e) + 100, (p->dir + 0x80) & 0xff);
                MoveObject(p, cursor_x, cursor_y);
                if (AnimNext(p)) {
                    p->type++;
                    p->flags |= 0x80;
                }
                break;
            case 0x31:
                FreeObject(p);
                break;
            case 0x32:

                p->flags |= 0x80;
                DTOGGLE(p->x, p->y);
                radius = (*(unsigned short *)&((struct obj *)((char *)objects + (unsigned long)p->owner))->stats & 0x1800L) >> 11 << 7;
                p->x + p->y;
                for (i = cursor_x - radius; i <= cursor_x + radius; i += 0x100)
                    for (j = cursor_y - radius; j <= cursor_y + radius; j += 0x100)
                        HitArea(p, i, j, 0x80, 0x400);
                p->type++;
                break;
            case 0x33:
                FreeObject(p);
                break;
            case 0x34:
                {
                    angle = 0;
                    i = 0;
                    do {
                        if (spawn = AllocEffect(SinScaled(0x80, (i << 6) + angle & 0xff) + p->x, CosScaled(0x80, (i << 6) + angle & 0xff) + p->y)) {
                            spawn->type = 0xd;
                            spawn->owner = p->owner;
                        }
                        i++;
                    } while (i < 2);
                    i = 0;
                    do {
                        if (spawn = AllocEffect(SinScaled(0x254 - (long)Random(0x40), (i << 5) + angle & 0xff) + p->x, CosScaled(0x254 - (long)Random(0x40), (i << 5) + angle & 0xff) + p->y)) {
                            spawn->type = 0x10;
                            spawn->owner = p->owner;
                        }
                        i++;
                    } while (i < 4);
                }
                FreeObject(p);
                break;
            }
            if (anim != p->shown_frame && anim) {
                p->anim = anim_starts[anim];
                p->shown_frame = anim;
            }
        } else
            free_effects--;
    }
}

void RunTriggers()
{
    struct trigger *trg;
    unsigned short id;
    unsigned short x, y;
    unsigned short dir;
    long timer;
    short vz_;

    for (trg = triggers; trg < triggers + 32; trg++) {
        switch (trg->kind) {
        case 3:
            if (trg->n > 0) {
                struct obj *u;
                struct obj *person;

                ATOGGLE(((char *)&vbl_last)[0], ((char *)&vbl_last)[1]);
                id = grid[(trg->y << 5) * 3 + trg->x];
                while (id) {
                    DTOGGLE(trg->x, trg->y);
                    person = (struct obj *)objects;
                    person = (struct obj *)((char *)person + (unsigned long)id);
                    if (person->kind == 2)
                        break;
                    id = person->next;
                }
                if (!id)
                    break;
                DATOGGLE(trg->x, trg->y);
                if ((dir = person->role) && ((struct obj *)((char *)objects + (unsigned long)dir))->faction == 8)
                    break;
                u = (struct obj *)&triggers[trg->n];
                person->route = 2000;
                x = (((struct trigger *)u)->x << 8) + 0x80;
                y = (((struct trigger *)u)->y << 8) + 0x80;
                ATOGGLE(((char *)&vbl_last)[0], ((char *)&vbl_last)[1]);
                switch (*(unsigned char *)((long)tile_map + tile_map[(long)y >> 8] + ((long)x >> 8))) {
                case 0x18:
                    dir = 0x20;
                    break;
                case 0x19:
                    dir = 0xE0;
                    break;
                case 0x17:
                    dir = 0x60;
                    break;
                case 0x16:
                    dir = 0xA0;
                    break;
                }
                person->dir = dir;
                ((struct vehicle *)person)->road_dir = dir;
                for (id = person->role; id; id = u->next) {
                    u = (struct obj *)(objects + id);
                    u->dir = dir;
                    if (u->flags & 0x80)
                        MoveObject(u, x, y);
                }
                MoveObject(person, x, y);
            }
            break;
        case 4:
            if (timer = *(unsigned short *)trg) {
                timer -= vbl_last;
                if (timer <= 0) {
                    timer = 0;
                    MissionFailed();
                }
                *(short *)trg = timer;
            }
            break;
        }
    }
}

int PrintMapTitle(title)
char *title;
{
    short x;
    unsigned short len;

    len = strlen(title);
    x = ((long)20 - len) / 2 * 2;
    if (len >= 6 && len <= 12)
        x--;
    PrintAt(x, 1, 0x18, title);
}

int MoveMapCursor(pmax)
unsigned char pmax;
{
    unsigned char max = pmax;

    if (max < menu_focus)
        menu_focus = max;
    if (!btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock) {
        switch (pad_dir) {
        case 2:
            pad_lock = 0xff;
            if (max > menu_focus) {
                menu_focus++;
                return 1;
            }
            break;
        case 6:
            pad_lock = 0xff;
            if (menu_focus > 0) {
                menu_focus--;
                return 1;
            }
            break;
        }
    }
    return 0;
}

int SelectAgentInput()
{
    if (!btn_a && b_latch < 0 && !btn_c && !abort_flag && pad_dir == -1) {
        b_latch = 0x7f;
        pad_lock = 0xff;
        body_shown = 0xffff;
        if (sel_agent >= 3)
            sel_agent = 0;
        else
            sel_agent++;
    } else if (btn_b)
        b_latch = 0x7f;
    if (!btn_a && btn_b && !btn_c && !abort_flag && !pad_lock) {
        switch (pad_dir) {
        case 2:
            pad_lock = 0xff;
            body_shown = 0xffff;
            if (sel_agent >= 3)
                sel_agent = 0;
            else
                sel_agent++;
            break;
        case 6:
            pad_lock = 0xff;
            body_shown = 0xffff;
            if (sel_agent <= 0)
                sel_agent = 3;
            else
                sel_agent--;
            break;
        }
    }
    if (team_rec[0].roster[squad[sel_agent]].status > -1 && team_rec[0].roster[squad[sel_agent]].squad)
        sel_agent_ok = 1;
    else
        sel_agent_ok = 0;
}

int SelectListInput()
{
    if (list_count <= 0) {
        list_sel = 0;
        return;
    }
    if (!focus_list)
        return;
    if (list_sel <= 0)
        list_sel = 1;
    if (list_sel > list_count)
        list_sel = list_count;
    if (!btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock) {
        switch (pad_dir) {
        case 4:
            pad_lock = 0xff;
            if (list_sel == list_count)
                list_sel = 1;
            else
                list_sel++;
            break;
        case 0:
            pad_lock = 0xff;
            if (list_sel == 1)
                list_sel = list_count;
            else
                list_sel--;
            break;
        }
    }
}

int ButtonChoice(none, on_a, on_b, on_c)
int none, on_a, on_b, on_c;
{
    if (!(focus_list | focus_info))
        return none;
    if (choice_held && (*(long *)&abort_flag || pad_dir >= 0))
        return none;
    choice_held = 1;
    if (abort_flag || pad_dir >= 0)
        return none;
    if (btn_a && !btn_b && !btn_c)
        return on_a;
    if (!btn_a && btn_b && !btn_c)
        return on_b;
    if (!btn_a && !btn_b && btn_c)
        return on_c;
    choice_held = 0;
    return none;
}

int SelectSlotInput(slots)
struct slot *slots;
{
    int count;

    count = CountSlots(slots);
    if (!btn_a && !btn_b && !btn_c && !abort_flag && !pad_lock && slot_sel >= 0) {
        switch (pad_dir) {
        case 4:
            pad_lock = 0xff;
            if (slot_sel + 1 < count) {
                slot_sel++;
                weapon_icon_shown = -1;
            }
            break;
        case 0:
            pad_lock = 0xff;
            if (slot_sel > 0) {
                slot_sel--;
                weapon_icon_shown = -1;
            }
            break;
        }
    }
    if (count <= slot_sel)
        slot_sel = count - 1;
}

int CountSlots(slots)
struct slot *slots;
{
    unsigned i;

    for (i = 0; i < 8; i++)
        if (slots[i].type == 0)
            break;
    return i;
}

void RemoveSlot(slots, i)
struct slot *slots;
unsigned i;
{
    for (; i < 7; i++) {
        slots[i].type = slots[i + 1].type;
        slots[i].ammo = slots[i + 1].ammo;
    }
    slots[i].type = 0;
    slots[i].ammo = -1;
}

void AddSlot(slots, wtype, ammo)
struct slot *slots;
short wtype, ammo;
{
    unsigned i;

    i = CountSlots(slots);
    if (i >= 8)
        return;
    slots[i].type = wtype;
    slots[i].ammo = ammo;
}

int PrintPromptLow(a_txt, c_txt, plain)
char *a_txt, *c_txt;
short plain;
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
    PrintAt((110 - strlen(buf) * 8) / 2 + 0xce, 0xa0, 0x30, buf);
}
