/* Mission HUD, from panel.s and the start of hit.s: the 4 agent panels, the scanner and the message
   line. */
#include <string.h>
#include "render.h"
#include "draw.h"

extern char objects[];
extern short grid[];
extern int16_t scanner_x, scanner_y;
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

/* panel_bar (0080A8): a 16-step bar at VDP command cmd (words 4 bytes apart): `steps` words of pattern,
   the rest colour 15. */
static void panel_bar(uint32_t cmd, int16_t steps, uint16_t pattern)
{
    int16_t rest = 16 - steps;
    uint16_t a = cmd_addr(cmd);
    if (rest < 0) {
        steps = 16;
        rest = 0;
    }
    for (; rest > 0; rest--, a += 4)
        vram_w16(a, 0xFFFF);
    for (; steps > 0; steps--, a += 4)
        vram_w16(a, pattern);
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
        vram_w16((uint16_t)(cmd_addr(cmd) + i * 4), buf[i]);
}

/* A long at addr (words 2 bytes apart). */
static void frame_long(uint16_t addr, uint32_t v)
{
    vram_w16(addr, (uint16_t)(v >> 16));
    vram_w16((uint16_t)(addr + 2), (uint16_t)v);
}

/* A long written with words 4 bytes apart; *addr moves on. */
static void dot(uint16_t *addr, uint32_t v)
{
    vram_w16(*addr, (uint16_t)(v >> 16));
    vram_w16((uint16_t)(*addr + 4), (uint16_t)v);
    *addr += 8;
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
    if (!(pad[0x12] & 0x80)) {
        sprite_source(host_sheet(0x2BC22), 0x428); /* the people's sprite sheet */
        queue_sprite(0x6B0, x, 0xA7, 0x95BC);
        sprite_source(-1, 0);
    }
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
    uint16_t w, icon = 0, dots;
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
        /* the frame: a long at d6, then 7 times 0x54 and 0xC bytes on */
        c = (uint16_t)(d6 >> 16);
        frame_long(cmd_addr(d6), pat);
        for (i = 0; i < 7; i++) {
            c += 0x54;
            frame_long(cmd_addr((uint32_t)c << 16 | (d6 & 0xFFFF)), pat);
            c += 0xC;
            frame_long(cmd_addr((uint32_t)c << 16 | (d6 & 0xFFFF)), pat);
        }
        panel_tail();
    }
    tab += 4;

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
        dots = cmd_addr(ROM32(tab) + d7);
        if (a->hp >= 0) {
            uint32_t mine = 0x33333333, other = 0x66666666;
            if ((int16_t)w < 0) {
                w = (uint16_t)-w;
                mine = 0x22222222;
                other = 0xCCCCCCCC;
            }
            for (id = a->items; id;) {
                dot(&dots, id == w ? mine : other);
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
            dot(&dots, 0xFFFFFFFF);
    }
    tab += 4;

    d6 = ROM32(tab);
    tab += 4;
    if ((int16_t)slot[3] != steps) {
        slot[3] = (uint16_t)steps;
        panel_bar(d6 + d7, steps, 0x2222);
    }
    panel_tail();
    if (a->hp < 0) {
        int j;
        for (i = 0; i < 3; i++, tab += 4) {
            uint16_t b = cmd_addr(ROM32(tab) + d7);
            for (j = 0; j < 8; j++)
                dot(&b, 0xFFFFFFFF);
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

/* scanner_shape_colours (00866A): colour by tile shape (high nibble). */
static const uint8_t shape_colours[42] = {
    0xff, 0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x6f, 0x6f, 0x6f, 0x6f, 0x6f, 0x6f,
    0x8f, 0x8f, 0x8f, 0x8f, 0x8f, 0x6f, 0x6f, 0x6f, 0x6f, 0xff, 0xff, 0xff, 0xff, 0x4f, 0x4f, 0x4f, 0x4f,
    0xff, 0xff, 0xff, 0xff, 0x3f, 0x3f, 0x3f, 0x3f,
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

/* The scanner: one pixel a map tile over the whole picture's view (top left tile scan_x, scan_y), colour
   indices for gfx_scanner. */
static uint8_t scan[96 * 96];
static int16_t scan_x, scan_y, scan_w, scan_h;

static void scan_dot(int16_t x, int16_t y, uint8_t c)
{
    if ((uint16_t)x < (uint16_t)scan_w && (uint16_t)y < (uint16_t)scan_h)
        scan[y * scan_w + x] = c;
}

/* A line from x, y by dx, dy, stepped as line_bitmap does. */
static void scan_line(int16_t x, int16_t y, int16_t dx, int16_t dy, uint8_t c)
{
    int16_t sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    int16_t n = adx >= ady ? adx : ady, e = n >> 1;
    for (; n >= 0; n--) {
        scan_dot(x, y, c);
        if (adx >= ady) {
            x += sx;
            if (e < ady) {
                e += adx - ady;
                y += sy;
            } else
                e -= ady;
        } else {
            y += sy;
            if (e < adx) {
                e += ady - adx;
                x += sx;
            } else
                e -= adx;
        }
    }
}

/* UpdateScanner (008164): the scanner over the view, with focus agent at map tile x, y, in two calls: first
   the map shapes, then the objects as dots, the cross lines through the agent and the pointer to
   objective_pos; then hand it to the renderer. */
void UpdateScanner(short x, short y)
{
    int16_t r, c;
    if (!scanner_busy) {
        scanner_x = x;
        scanner_y = y;
        scan_x = (int16_t)(((int16_t)map_scroll_x - view_ex) >> 4);
        scan_y = (int16_t)(((int16_t)map_scroll_y - view_above) >> 3);
        scan_w = (int16_t)((320 + 2 * view_ex) / 16 + 1);
        scan_h = (int16_t)((176 + view_above + view_below) / 8 + 1);
        if (scan_w > 96)
            scan_w = 96;
        if (scan_h > 96)
            scan_h = 96;
        scanner_busy = 0xFF;
        for (r = 0; r < scan_h; r++)
            for (c = 0; c < scan_w; c++) {
                uint16_t tx = (uint16_t)(scan_x + c), ty = (uint16_t)(scan_y + r);
                scan[r * scan_w + c] = tx < 0x60 && ty < 0x60 ? shape_colours[TILE_AT(ty, tx)] >> 4 : 15;
            }
    } else {
        uint16_t focus = (uint16_t)((char *)focus_obj - objects);
        int16_t ax = (int16_t)(scanner_x - scan_x), ay = (int16_t)(scanner_y - scan_y);

        for (r = 1; r < scan_h; r++)
            for (c = 1; c < scan_w; c++) {
                uint16_t tx = (uint16_t)(scan_x + c), ty = (uint16_t)(scan_y + r), id;
                int pr;
                if (tx >= 0x60 || ty >= 0x60 || !(id = (uint16_t)grid[ty * 96 + tx]))
                    continue;
                pr = cell_prio(id, focus);
                if (pr > 8) {
                    uint8_t v = dot_colours[pr - 8 + ((anim_ticks & 0x10) ? 2 : 0) - 4] & 0x0F;
                    scan_dot(c - 1, r - 1, v);
                    scan_dot(c, r - 1, v);
                    scan_dot(c - 1, r, v);
                    scan_dot(c, r, v);
                } else if (pr == 8)
                    scan_dot(c, r, 1);
                else if (pr == 4)
                    scan_dot(c, r, 2);
            }

        /* scanner_overlay (0084C8): the cross lines, the pointer to objective_pos, rings for hud_near */
        scan_line(ax, 0, 0, scan_h, 12);
        scan_line(0, ay, scan_w, 0, 12);
        if (hud_pointer >= 0) {
            int16_t tx = (int16_t)((uint8_t)(objective_pos.x >> 8) - scanner_x);
            int16_t ty = (int16_t)((uint8_t)(objective_pos.y >> 8) - scanner_y);
            uint8_t dir = (uint8_t)Angle(tx, ty);
            int16_t rad = (int16_t)((anim_ticks & 0x7C) >> 2);
            if ((uint32_t)(rad * rad) <= (uint32_t)(tx * tx + ty * ty)) {
                int16_t px = (int16_t)(((int32_t)sin_table[dir] * rad) >> 8);
                int16_t py = (int16_t)(((int32_t)cos_table[dir] * rad) >> 8);
                int16_t x0 = (int16_t)(ax + px), y0 = (int16_t)(ay + py);
                rad >>= 1;
                dir -= 0x40;
                px = (int16_t)(((int32_t)sin_table[dir] * rad) >> 8);
                py = (int16_t)(((int32_t)cos_table[dir] * rad) >> 8);
                scan_line((int16_t)(x0 - px), (int16_t)(y0 - py), (int16_t)(px * 2), (int16_t)(py * 2), (uint8_t)hud_pointer);
            }
        }
        if (hud_near >= 0) {
            int16_t cx = (int16_t)((uint8_t)(objective_pos.x >> 8) - scan_x);
            int16_t cy = (int16_t)((uint8_t)(objective_pos.y >> 8) - scan_y);
            int16_t rad = (int16_t)(((anim_ticks & 0x30) >> 4) + 1);
            int16_t lx = cx, ly = (int16_t)(cy + rad);
            uint8_t ang = 0xE0;
            for (;;) {
                int16_t nx = (int16_t)((((int32_t)sin_table[ang] * rad) >> 8) + cx);
                int16_t ny = (int16_t)((((int32_t)cos_table[ang] * rad) >> 8) + cy);
                scan_line(lx, ly, (int16_t)(nx - lx), (int16_t)(ny - ly), (uint8_t)hud_near);
                lx = nx;
                ly = ny;
                if (ang < 0x20)
                    break;
                ang -= 0x20;
            }
        }
        gfx_scanner(scan, scan_w, scan_h);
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
    for (i = 0; i < 30; i++) {
        int8_t c = (int8_t)((uint8_t)message_buf[i] - 0x2C);
        uint32_t t = (uint32_t)(0x76C + i) << 5;
        if (c < 0)
            for (j = 0; j < 16; j++)
                gfx_tile_word(t + j * 2, 0xFFFF);
        else
            tiles_from(t, 0x30CC + (uint8_t)c * 32, 16);
    }
    vblank_tail(1);
    message_dirty = 0;
}
