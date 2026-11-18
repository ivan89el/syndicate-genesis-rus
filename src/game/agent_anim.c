#include "syn.h"
#include "agent_anim.h"
#include "items.h"

short PickAgentFrame(struct obj *p)
{
    short vz_;
    short frame;
    struct obj *held;
    struct obj *q;
    int32_t unused;

    switch (p->type) {
    case 0:
    case 1:
    case 6:
    case 7:
    case 8:
    case 11:
    case 12:
    case 13:
    case 16:
    case 28:
    case 34:
    case 36:
    case 38:
    case 40:
    case 41:
    case 45:
        frame = 0;
        if (p->frame_base == 1) {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + agent_stand_frames[frame] + ((p->dir + 16) / 32 & 7);
        } else {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + stand_frames[frame] + ((p->dir + 16) / 32 & 7);
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 14:
    case 15:
    case 29:
    case 30:
    case 31:
    case 32:
    case 37:
    case 39:
    case 46:
        frame = 0;
        if (p->frame_base == 1) {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + agent_walk_frames[frame] + ((p->dir + 16) / 32 & 7);
        } else {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + walk_frames[frame] + ((p->dir + 16) / 32 & 7);
        }
        break;
    case 9:
    case 10:
        if (p->frame_base == 1)
            frame = p->frame_base + 0xc0;
        else
            frame = p->frame_base + 0xc0;
        break;
    case 20:
    case 23:
        frame = ((p->dir + 0x20) / 64 & 1) + 0xd0;
        break;
    case 17:
        if (p->frame_base == 1)
            frame = p->frame_base + 0xc5;
        else
            frame = p->frame_base + 0xc5;
        break;
    case 18:
    case 19:
    case 21:
    case 22:
        if (p->frame_base == 1)
            frame = (q = p)->frame_base + ((p->dir + 0xa0) / 64 & 3) + 0xc1;
        else
            frame = (q = p)->frame_base + ((p->dir + 0xa0) / 64 & 3) + 0xc1;
        break;
    case 24:
        if (p->frame_base == 1)
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) * 2 + 0xcb;
        else
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) * 2 + 0xcb;
        break;
    case 25:
        frame = 0xd2;
        break;
    case 26:
        if (p->frame_base == 1)
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) * 2 + 0xcc;
        else
            frame = (q = p)->frame_base + ((p->dir + 0x20) / 64 & 1) * 2 + 0xcc;
        break;
    case 27:
        frame = 0xd3;
        break;
    case 35:
        frame = 0x33c;
        break;
    case 33:
        if (p->frame_base == 1)
            frame = p->frame_base + 0xc9;
        else
            frame = p->frame_base + 0xc9;
        break;
    case 44:
        frame = 0xec;
        break;
    case 43:
        frame = 0;
        if (p->frame_base == 1) {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + agent_aim_frames[frame] + ((p->dir + 16) / 32 & 7);
        } else {
            held = (struct obj *)((intptr_t)objects + p->held);
            if (held >= (struct obj *)items)
                frame = held->type;
            DTOGGLE(p->x, p->y);
            frame = p->frame_base + aim_frames[frame] + ((p->dir + 16) / 32 & 7);
        }
        break;
    }
    if (frame != p->shown_frame) {
        p->anim = anim_starts[frame];
        p->shown_frame = frame;
    }
}
