/* Mission HUD, from panel.s and the start of hit.s: the 4 agent panels, the scanner and the message
   line. The scanner is a 32 x 24 pixel 4-bit bitmap (4 columns of tiles, 24 rows of 4 bytes each, left
   pixel in the high nibble), DMA'd to VRAM 0xBA80. */
#include <string.h>
#include "render.h"
#include "draw.h"

extern char objects[];
extern short grid[];
extern uint8_t scanner_buf[0x180];
extern int16_t scanner_x, scanner_y, scanner_dx, scanner_dy;
extern uint16_t last_weapon[4];
extern char two_players;
extern unsigned char group_mode, pad2_group_mode;
extern struct obj *focus_obj, *focus_obj2;
extern short max_ammo[];
extern int16_t hud_pointer, hud_near;
extern struct pt objective_pos;
extern int16_t combat_music;
extern char message_buf[];
extern short hud_msg;

/* load_panel_tiles (007C80): DMA the 9 tile groups (3 tiles each, pointers at ROM 0x2ABC4) of one agent
   panel to VRAM tiles from *tile. */
void load_panel_tiles(uint16_t *tile)
{
    int i;
    for (i = 0; i < 9; i++, *tile += 3)
        dma_to_tile(ROM32(0x2ABC4 + i * 4), *tile, 0x30);
}

/* The VDP work and sound update after a part was drawn, then mark the next part as pending again. */
static void panel_tail(void)
{
    vblank_tail(1);
    vbl_refresh |= 0x80;
}

/* panel_bar (0080A8): a 16-step bar at VDP command cmd: `steps` words of pattern, the rest colour 15. */
static void panel_bar(uint32_t cmd, int16_t steps, uint16_t pattern)
{
    int16_t rest = 16 - steps;
    if (rest < 0) {
        steps = 16;
        rest = 0;
    }
    vdp_ctrl_w32(cmd);
    for (; rest > 0; rest--)
        vdp_data_w16(0xFFFF);
    for (; steps > 0; steps--)
        vdp_data_w16(pattern);
}

/* panel_drug_bar (0080CA): the bar of a drug (16 columns spanning lag and level in the two colours of
   `colours`, a marker at base) at VDP command cmd. */
static void panel_drug_bar(uint32_t cmd, const struct drug *d, uint32_t colours)
{
    uint16_t buf[16], *p;
    uint16_t a = (uint8_t)(0xFF - d->lag) >> 4;
    uint16_t b = (uint8_t)(0xFF - d->level) >> 4;
    uint16_t base = (uint8_t)(0xFF - d->base) >> 4;
    int16_t n1, n2;
    int i;

    vdp_ctrl_w32(cmd);
    for (i = 0; i < 16; i++)
        buf[i] = 0xFFFF;
    if (a < b) {
        uint16_t t = a;
        a = b;
        b = t;
        colours = colours << 16 | colours >> 16;
    }
    if (base >= a) {
        p = buf + b;
        n1 = (int16_t)(a - b);
        n2 = (int16_t)(base - a);
    } else if (base <= b) {
        p = buf + base;
        n1 = (int16_t)(b - base);
        n2 = (int16_t)(a - b);
    } else {
        p = buf + b;
        n1 = (int16_t)(base - b);
        n2 = (int16_t)(a - base);
    }
    for (; n1 > 0; n1--)
        *p++ = (uint16_t)colours;
    colours = colours << 16 | colours >> 16;
    for (; n2 >= 0; n2--)
        *p++ = (uint16_t)colours;
    buf[base] = 0x1111;
    for (i = 0; i < 16; i++)
        vdp_data_w16(buf[i]);
}

/* panel_arrow (008054): selection arrow (piece 0x6B0) above the panel of the agent picked with pad's
   buttons (pad = &pad_new or &pad2_new), while choosing. */
static void panel_arrow(const uint8_t *pad, const struct team_record *rec)
{
    static const int16_t arrow_x[4] = {-8, 0x40, 0xA8, 0xF0};
    uint8_t n;
    int16_t x = 0x24;
    if (pad[0x13])
        return;
    n = (uint8_t)(rec->first_agent + rec->sel_agent);
    if (!pad[0x12]) {
        if (!pad[0x11])
            return;
        x = (int16_t)(*(const uint16_t *)(pad + 0x295E) * 2 + 0x32);
    }
    n = (uint8_t)(n * 2);
    x += arrow_x[(n >> 1) & 3];
    /* tests the word at pad + 0x12 (the B and C latches), not the agent */
    if (!(pad[0x12] & 0x80))
        queue_sprite(0x6B0, x, 0xA7, 0x95BC);
}

/* RefreshAgentPanel (007C9E): redraw one of the 4 agent panels per call (panel_phase), each part only when
   it changed (panel_slots): portrait (ROM 0x1D0000; selected or not / dead), health bar, held or last
   weapon icon (ROM 0x1D0550) with a dot per carried item (the shown one highlighted), ammo bar, the drug
   bars; then each pad's selection arrow. VDP commands per part at ROM 0x2ABE8, 0x1B0 bytes per panel. */
void RefreshAgentPanel(void)
{
    uint16_t phase = (panel_phase + 1) & 3;
    uint16_t *last = &last_weapon[phase];
    struct obj *a = &agents[phase];
    uint16_t *slot = (uint16_t *)&panel_slots[phase];
    uint32_t ofs = (uint32_t)(uint16_t)(0x360 * phase), d7 = ofs << 16;  /* 0x1B0 times the doubled phase */
    uint32_t tab = 0x2ABE8, d6;
    int16_t port, hp, steps = 0;
    uint16_t w, icon = 0;
    int i;

    panel_phase = phase;
    vbl_refresh |= 0x80;
    d6 = ROM32(tab);
    tab += 4;
    port = 0;
    if (a->hp >= 0) {
        int16_t sel = (int16_t)(phase * 0xC0 + 0x120);
        if (two_players && phase >= 2)
            port = (a == focus_obj2 || pad2_group_mode) ? sel : 0;
        else
            port = (a == focus_obj || group_mode) ? sel : 0;
    }
    if ((int16_t)slot[0] != port) {
        uint32_t src = 0x1D0000 + (uint16_t)port, cmd = d6 + ofs, pat = 0xAAAAAAAA;
        uint16_t c;
        slot[0] = (uint16_t)port;
        slot[1] = 0;
        dma_vram(src, cmd, 0x30);
        src += 0x60;
        if ((uint16_t)port < 0x120)
            src = 0x1D04E0;
        dma_vram(src, cmd + 0x300, 0x30);
        d6 = ROM32(tab) + d7;
        if ((uint16_t)port >= 0x120)
            pat = ROM32(0x2AC0C + phase * 4);
        vdp_ctrl_w32(d6);
        c = (uint16_t)(d6 >> 16);
        vdp_data_w32(pat);
        for (i = 0; i < 7; i++) {
            c += 0x54;
            vdp_ctrl_w16(c);
            vdp_data_w32(pat);
            c += 0xC;
            vdp_ctrl_w16(c);
            vdp_data_w32(pat);
        }
        panel_tail();
    }
    tab += 4;
    vdp_ctrl_w16(0x8F04);

    hp = a->hp < 0 ? 0 : a->hp;
    d6 = ROM32(tab);
    tab += 4;
    if ((int16_t)slot[1] != hp) {
        if (hp > (int16_t)slot[1]) {
            slot[1] = (uint16_t)hp;
            panel_bar(d6 + d7, hp, 0x1111);
        } else {
            slot[1] = (uint16_t)-hp;
            panel_bar(d6 + d7, hp, 0x2222);
        }
    }

    d6 = ROM32(tab);
    tab += 4;
    w = 0;
    if (a->hp >= 0) {
        w = a->held;
        if (!w)
            w = *last;
        if (!w)
            w = a->items;
        for (;;) {
            struct item *it;
            *last = w;
            if (!w)
                break;
            it = (struct item *)(objects + w);
            if ((struct obj *)(objects + it->owner) != a) {
                w = 0;
                continue;
            }
            {
                int16_t max = max_ammo[it->type];
                if (max > 0)
                    steps = it->ammo < 0 ? 0 : (int16_t)((uint16_t)((it->ammo + 1) << 4) / (uint16_t)(max + 1) + 1);
                else
                    steps = it->ammo < 0 ? 0 : 0x10;
            }
            icon = (uint8_t)it->sprite >> 1;
            if (w == a->held)
                w = (uint16_t)-w;
            break;
        }
    }
    if (slot[2] != w) {
        uint32_t src, cmd;
        uint16_t id;
        int left = 7;
        if (icon >= 0x14)
            icon -= 2;
        slot[2] = w;
        src = 0x1D0550 + (uint16_t)(icon * 0x90);
        cmd = d6 + ofs;
        dma_queue_add(src, cmd, 0x20);
        dma_queue_add(src + 0x60, cmd + 0x60, 0x20);
        dma_queue_add(src + 0xC0, cmd + 0xC0, 0x20);
        vdp_ctrl_w32(ROM32(tab) + d7);
        if (a->hp >= 0) {
            uint32_t mine = 0x33333333, other = 0x66666666;
            if ((int16_t)w < 0) {
                w = (uint16_t)-w;
                mine = 0x22222222;
                other = 0xCCCCCCCC;
            }
            for (id = a->items; id;) {
                vdp_data_w32(id == w ? mine : other);
                id = ((struct item *)(objects + id))->next_item;
                if (!id)
                    break;
                if (--left < 0)
                    break;
            }
            left--;
            if (!a->items)
                left = 7;
        }
        for (; left >= 0; left--)
            vdp_data_w32(0xFFFFFFFF);
    }
    tab += 4;

    d6 = ROM32(tab);
    tab += 4;
    if ((int16_t)slot[3] != steps) {
        slot[3] = (uint16_t)steps;
        panel_bar(d6 + d7, steps, 0x2222);
    }
    panel_tail();
    vdp_ctrl_w16(0x8F04);
    if (a->hp < 0) {
        int j;
        for (i = 0; i < 3; i++, tab += 4) {
            vdp_ctrl_w32(ROM32(tab) + d7);
            for (j = 0; j < 8; j++)
                vdp_data_w32(0xFFFFFFFF);
        }
    } else {
        panel_drug_bar(ROM32(tab) + d7, &a->ipa[0], 0xCCCC2222);
        panel_drug_bar(ROM32(tab + 4) + d7, &a->ipa[2], 0xDDDD3333);
        panel_drug_bar(ROM32(tab + 8) + d7, &a->ipa[1], 0x88884444);
    }
    vblank_tail(1);

    if (two_players) {
        if (focus_obj->hp >= 0)
            panel_arrow(&pad_new, &team_rec[0]);
        if (focus_obj2->hp >= 0)
            panel_arrow(&pad2_new, &team_rec[1]);
    } else if (focus_obj->hp >= 0)
        panel_arrow(&pad_new, &team_rec[0]);
}

/* scanner_shape_colours (00866A): colour pairs by tile shape; the second table (0x2A on) for the right
   pixel. */
static const uint8_t shape_colours[84] = {
    0xff, 0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x6f, 0x6f, 0x6f, 0x6f, 0x6f, 0x6f,
    0x8f, 0x8f, 0x8f, 0x8f, 0x8f, 0x6f, 0x6f, 0x6f, 0x6f, 0xff, 0xff, 0xff, 0xff, 0x4f, 0x4f, 0x4f, 0x4f,
    0xff, 0xff, 0xff, 0xff, 0x3f, 0x3f, 0x3f, 0x3f, 0xff, 0xf4, 0xf4, 0xf4, 0xf4, 0xf4, 0xf3, 0xf3, 0xf3,
    0xf3, 0xf3, 0xf6, 0xf6, 0xf6, 0xf6, 0xf6, 0xf6, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf6, 0xf6, 0xf6, 0xf6,
    0xff, 0xff, 0xff, 0xff, 0xf4, 0xf4, 0xf4, 0xf4, 0xff, 0xff, 0xff, 0xff, 0xf3, 0xf3, 0xf3, 0xf3,
};

/* Dot priority by faction - 4 (scanner_dot_prio): enemy agent, player agent, enforcers, guards,
   civilians. */
static uint8_t dot_prio(int f)
{
    static const uint8_t prio[30] = {
        0x18, 0, 0, 0, 0x1C, 0, 0, 0, 0x14, 0, 0, 0, 0x14, 0, 0, 0,
        0x10, 0, 0, 0, 0x10, 0, 0, 0, 0x08, 0, 0, 0, 0x08, 0,
    };
    return f >= 0 && f < 30 ? prio[f] : 0;
}

/* The highest dot priority of the objects on a grid cell; -1 when the cell is skipped (an object of kind 0,
   or the focus agent). */
static int cell_prio(uint16_t id, uint16_t focus)
{
    uint8_t best = 0;
    for (; id; id = ((struct obj *)(objects + id))->next) {
        struct obj *o = (struct obj *)(objects + id);
        uint8_t p;
        switch (o->kind) {
        case 0:
            return -1;
        case 1:
            if (o->hp < 0 || o->vehicle)
                continue;
            if (o->leader)
                p = 0x1C;
            else {
                if (id == focus)
                    return -1;
                if (o->faction == 4)
                    combat_music |= (int16_t)0xFF00;
                p = dot_prio((uint8_t)o->faction - 4);
            }
            if (best < p)
                best = p;
            break;
        case 2:
            if (o->hp >= 0 && !((struct vehicle *)o)->pad[0] && !((struct vehicle *)o)->pad[1] && best < 0xC)
                best = 0xC;
            break;
        case 4:
            if (best < 4)
                best = 4;
            break;
        }
    }
    return best;
}

/* scanner_dot_colours (008362) */
static const uint8_t dot_colours[20] = {
    0x11, 0x00, 0x11, 0x00, 0x33, 0x00, 0xdd, 0x00, 0x44, 0x00, 0x66, 0x00, 0x22, 0x00, 0xcc, 0x00, 0xee, 0x00, 0x11, 0x00,
};

/* UpdateScanner (008164): the scanner around map tile x, y in two calls: first the map shapes, then the
   objects as dots, the cross lines and the pointer to objective_pos; then queue its DMA. */
void UpdateScanner(short x, short y)
{
    uint8_t *buf = scanner_buf;
    if (!scanner_busy) {
        int16_t c = x, r = y, dx = 0, dy = 0, row;
        uint32_t tm = tile_map;
        uint8_t *p = buf;

        scanner_x = x;
        scanner_y = y;
        c -= 16;
        r -= 12;
        if ((uint16_t)c > 0x40) {
            if (c > 0x40) {
                dx = (int16_t)(0x40 - c);
                c = 0x40;
            } else {
                dx = (int16_t)-c;
                c = 0;
            }
        }
        if ((uint16_t)r > 0x48) {
            if (r > 0x48) {
                dy = (int16_t)(0x48 - r);
                r = 0x48;
            } else {
                dy = (int16_t)-r;
                r = 0;
            }
        }
        scanner_dx = dx;
        scanner_dy = dy;
        scanner_busy = 0xFF;
        ram_be_region(A68(scanner_buf), A68(scanner_buf) + sizeof scanner_buf);
        r = (int16_t)(r * 2);
        for (row = 0; row < 24; row++, r += 2, p += 4) {
            int k;
            if ((uint16_t)r >= 0xC0) {
                for (k = 0; k < 4; k++)
                    memset(p + k * 0x60, 0xFF, 4);
                continue;
            }
            {
                uint32_t line = tm + (int16_t)ROM16(tm + (uint16_t)r);
                for (k = 0; k < 16; k++) {
                    uint8_t *b = p + (k >> 2) * 0x60 + (k & 3);
                    if ((uint16_t)c < 0x60)
                        *b = shape_colours[ROM8(line + (uint16_t)c)];
                    else
                        *b = 0xFF;
                    c++;
                    if ((uint16_t)c < 0x60)
                        *b &= shape_colours[0x2A + ROM8(line + (uint16_t)c)];
                    c++;
                }
                c -= 32;
            }
        }
    } else {
        int16_t c = (int16_t)(scanner_x - 15 + scanner_dx), r = (int16_t)(scanner_y - 11 + scanner_dy);
        uint16_t focus = (uint16_t)((char *)focus_obj - objects);
        uint8_t *a6 = buf, *a5;
        uint16_t *g = (uint16_t *)grid + (int16_t)(r * 96) + c;
        int row, pair;

        for (row = 0; row < 22; row++) {
            if ((uint16_t)r >= 0x60) {
                r++;
                g += 96;
                a6 += 4;
                continue;
            }
            a5 = a6 + 1;
            for (pair = 14; pair >= 0; pair--) {
                int pr;
                pr = (uint16_t)c < 0x60 && *g ? cell_prio(*g, focus) : -1;
                if (pr > 8) {
                    uint8_t v = dot_colours[pr - 8 + ((anim_ticks & 0x10) ? 2 : 0) - 4];
                    a6[0] = v;
                    a6[4] = v;
                } else if (pr == 8)
                    a6[4] = (uint8_t)((a6[4] & 0xF0) | 1);
                else if (pr == 4)
                    a6[4] = (uint8_t)((a6[4] & 0xF0) | 2);
                g++;
                c++;
                pr = (uint16_t)c < 0x60 && *g ? cell_prio(*g, focus) : -1;
                if (pr > 8) {
                    int i = pr - 8 + ((anim_ticks & 0x10) ? 2 : 0) - 4;
                    uint8_t lo = dot_colours[i] & 0x0F, hi = dot_colours[i] & 0xF0;
                    a6[0] = (uint8_t)((a6[0] & 0xF0) | lo);
                    a6[4] = (uint8_t)((a6[4] & 0xF0) | lo);
                    a5[0] = (uint8_t)((a5[0] & 0x0F) | hi);
                    a5[4] = (uint8_t)((a5[4] & 0x0F) | hi);
                } else if (pr == 8)
                    a5[4] = (uint8_t)((a5[4] & 0x0F) | 0x10);
                else if (pr == 4)
                    a5[4] = (uint8_t)((a5[4] & 0x0F) | 0x20);
                a6 = a5;
                a5++;
                if (!(pair & 3))
                    a5 += 0x5C;
                g++;
                c++;
            }
            c -= 30;
            r++;
            g += 96 - 30;
            a6 = a5 - 0x17C;
        }

        /* scanner_overlay (0084C8): the cross lines, the pointer to objective_pos, rings for hud_near */
        line_bitmap((short)(16 - scanner_dx), 0, 0, 24, buf, 0x00C0000C);
        line_bitmap(0, (short)(12 - scanner_dy), 32, 0, buf, 0x00C0000C);
        if (hud_pointer >= 0) {
            int16_t tx = (int16_t)((uint8_t)(objective_pos.x >> 8) - scanner_x);
            int16_t ty = (int16_t)((uint8_t)(objective_pos.y >> 8) - scanner_y);
            uint8_t dir = (uint8_t)Angle(tx, ty);
            int16_t rad = (int16_t)((anim_ticks & 0x7C) >> 2);
            if ((uint32_t)(rad * rad) <= (uint32_t)(tx * tx + ty * ty)) {
                int16_t px = (int16_t)(((int32_t)sin_table[dir] * rad) >> 8);
                int16_t py = (int16_t)(((int32_t)cos_table[dir] * rad) >> 8);
                int16_t x0 = (int16_t)(16 - scanner_dx + px), y0 = (int16_t)(12 - scanner_dy + py);
                uint32_t colours;
                rad >>= 1;
                dir -= 0x40;
                px = (int16_t)(((int32_t)sin_table[dir] * rad) >> 8);
                py = (int16_t)(((int32_t)cos_table[dir] * rad) >> 8);
                x0 -= px;
                y0 -= py;
                colours = (uint32_t)(0x8000 | (uint8_t)(hud_pointer << 4)) << 16 | (uint16_t)hud_pointer;
                line_bitmap(x0, y0, (short)(px * 2), (short)(py * 2), buf, colours);
            }
        }
        if (hud_near >= 0) {
            int16_t cx = (int16_t)((uint8_t)(objective_pos.x >> 8) - scanner_x - scanner_dx + 16);
            int16_t cy = (int16_t)((uint8_t)(objective_pos.y >> 8) - scanner_y - scanner_dy + 12);
            int16_t rad = (int16_t)(((anim_ticks & 0x30) >> 4) + 1);
            uint32_t colours = (uint32_t)(0x8000 | (uint8_t)(hud_near << 4)) << 16 | (uint16_t)hud_near;
            int16_t lx = cx, ly = (int16_t)(cy + rad);
            uint8_t ang = 0xE0;
            for (;;) {
                int16_t nx = (int16_t)((((int32_t)sin_table[ang] * rad) >> 8) + cx);
                int16_t ny = (int16_t)((((int32_t)cos_table[ang] * rad) >> 8) + cy);
                line_bitmap(lx, ly, (short)(nx - lx), (short)(ny - ly), buf, colours);
                lx = nx;
                ly = ny;
                if (ang < 0x20)
                    break;
                ang -= 0x20;
            }
        }
        dma_queue_add(A68(buf), 0x827A80, 0xC0);
        scanner_busy = 0;
    }
    if (combat_music < 0)
        combat_music = 0xC8;
}

/* UploadMessage (0086BE): when message_dirty, the 30 characters of message_buf to the message cells
   (VRAM 0xED80) from the font at ROM 0x30CC (from ','; below it a blank cell). */
void UploadMessage(void)
{
    int i, j;
    hud_msg = 0;
    if (!message_dirty)
        return;
    vbl_refresh |= 0x80;
    vdp_ctrl_w16(0x8F02);
    vdp_ctrl_w32(0x6D800003);
    for (i = 0; i < 30; i++) {
        int8_t c = (int8_t)((uint8_t)message_buf[i] - 0x2C);
        if (c < 0)
            for (j = 0; j < 16; j++)
                vdp_data_w16(0xFFFF);
        else
            for (j = 0; j < 32; j += 2)
                vdp_data_w16(ROM16(0x30CC + (uint8_t)c * 32 + j));
    }
    vblank_tail(1);
    message_dirty = 0;
}
