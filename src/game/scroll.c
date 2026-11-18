/* Mission map display, from scroll.s and scenery.s: the map is drawn on planes A (buildings) and B
   (ground), both at VRAM 0xC000 (B shows the lower half through vscroll_b); smooth scrolling is spread
   over 4 frames (3 on PAL) by the VBlank work, which also moves the queued sprites. */
#include <string.h>
#include "render.h"

/* copy_rect_add (006CB4): copy w x h cells from src to dst at cell x, row (40-cell buffers) adding add. */
void copy_rect_add(uint16_t *dst, const uint16_t *src, short x, short row, short w, short h, uint16_t add)
{
    int i, j;
    unsigned o = (unsigned)(uint16_t)(row * 40 + x);
    dst += o;
    src += o;
    for (j = 0; j < h; j++, dst += 40, src += 40)
        for (i = 0; i < w; i++)
            dst[i] = src[i] + add;
}

/* init_screen (006CE2): new screen: VRAM allocation from tile 2, blank display, plane size, tiles 0 and 1,
   scrolls 0, planes A 0xC000 / B 0xE000, window 0xE000 (0xF000 when big), clear both planes, tile_buf,
   window_fill_1, palettes from ROM 0x1C0750, text_reset. */
void init_screen(short big)
{
    int i;
    vram_alloc_reset();
    BlankDisplay();
    WaitVBlankAll();
    set_plane_size(big);
    ShadowOff();
    vdp_fill(0, 0x40000000, 0x10);
    vdp_fill(0xFFFF, 0x40200000, 0x10);
    hscroll_a = hscroll_b = 0;
    vscroll_a = vscroll_b = 0;
    vdp_planes[0] = 0x8230;
    vdp_planes[1] = 0x8407;
    vdp_ctrl_w16(0x9299);
    vdp_window = big ? 0x833C : 0x8338;
    plane_a_attr = 0;
    plane_b_attr = 0x2000;
    RefreshVdp();
    vdp_fill(0, 0x40000003, 0x1000);
    vdp_fill(0, 0x60000003, 0x1000);
    ClearPlaneBuf(0);
    window_fill_1();
    for (i = 0; i < 4; i++)
        pal_src[i] = 0x1C0750 + i * 0x20;
    text_reset();
}

/* SetScroll (006D96): jump the view to cell x, y (even, within scroll_min/max) and redraw the map. */
void SetScroll(short x, short y)
{
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    x &= 0xFE;
    y &= 0xFE;
    if (x < scroll_min_x)
        x = scroll_min_x;
    if (x > scroll_max_x)
        x = scroll_max_x;
    if (y < scroll_min_y)
        y = scroll_min_y;
    if (y > scroll_max_y)
        y = scroll_max_y;
    view_cell_x = x;
    view_cell_y = y;
    map_scroll_x = cam_x = view_org_x = (uint16_t)(x << 3);
    map_scroll_y = cam_y = view_org_y = (uint16_t)(y << 2);
    *(uint16_t *)&scroll_on = 0;  /* scroll_on and scroll_moved */
    draw_map();
}

/* ScrollToward (006E1A): move the camera towards x, y (within cam_min/max) by at most 14 x 7 pixels (28 x
   14 when smooth; a clamped smooth step is done at once). Smooth steps are spread over the next frames by
   the VBlank work; otherwise the map is scrolled now. */
void ScrollToward(short x, short y, short smooth)
{
    short dx, dy, lim = smooth ? 14 : 7;
    int clamped = 0;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x < cam_min_x)
        x = cam_min_x;
    if (x > cam_max_x)
        x = cam_max_x;
    if (y < cam_min_y)
        y = cam_min_y;
    if (y > cam_max_y)
        y = cam_max_y;
    dx = x - cam_x;
    dy = y - cam_y;
    if ((unsigned short)(dy < 0 ? -dy : dy) > (unsigned short)lim) {
        dy = dy < 0 ? -7 : 7;
        clamped = 1;
    }
    lim *= 2;
    if ((unsigned short)(dx < 0 ? -dx : dx) > (unsigned short)lim) {
        dx = dx < 0 ? -14 : 14;
        clamped = 1;
    }
    scroll_on = smooth ? 0xFF : 0;
    if (smooth && !clamped) {
        scroll_step[0] = dx;
        scroll_step[1] = dy;
        scroll_busy = 0;
        view_org_x = cam_x;
        view_org_y = cam_y;
        cam_x += dx;
        cam_y += dy;
    } else {
        scroll_moved = 0;
        scroll_busy = clamped ? (short)0x8000 : 0;
        cam_x += dx;
        cam_y += dy;
        view_org_x = cam_x;
        view_org_y = cam_y;
        vbl_refresh = 0;
        vdp_busy = 0xFF;
        scroll_map(dx, dy);
        vdp_busy = 0;
        scroll_step[0] = scroll_step[1] = 0;
        scroll_delta[0] = scroll_delta[1] = 0;
        draw_hscroll = hscroll_a;
        draw_vscroll = vscroll_a;
    }
    view_cell_x = (short)((cam_x >> 4) * 2);
    view_cell_y = (short)((cam_y >> 3) * 2);
}

static void scroll_step_ntsc(int16_t frames, int16_t px, int16_t py);
static void scroll_step_pal(int16_t frames, int16_t px, int16_t py);

/* ScrollUpdate (006F1A): end of a mission frame: swap the draw buffers, copy the sprite list to vram_queue
   for the VBlank DMA and start the pending smooth scroll. */
void ScrollUpdate(void)
{
    unsigned n;
    vbl_refresh = 0;
    if (!scroll_on) {
        memset(vram_queue, 0, 10);
        return;
    }
    if (draw_buf_ofs == 0) {
        draw_buf_ofs = 0x70;
        draw_buf_a = 0xCE46;
        draw_buf_b = 0xCDD6;
    } else {
        draw_buf_ofs = 0;
        draw_buf_a = 0xCDD6;
        draw_buf_b = 0xCE46;
    }
    scroll_sprite_len = fixed_sprite_len;
    draw_hscroll = (int16_t)((hscroll_a - scroll_step[0]) & 0x1FF);
    draw_vscroll = (int16_t)((vscroll_a + scroll_step[1]) & 0x1FF);
    scroll_prev[0] = cam_x;
    scroll_prev[1] = cam_y;
    scroll_pending[0] = scroll_step[0];
    scroll_pending[1] = scroll_step[1];
    scroll_moved = (scroll_step[0] || scroll_step[1]) ? 0xFF : 0;
    vram_queue[0] = sprite_len;
    n = sprite_len >> 4;
    if (n > 0x27)
        n = 0x27;
    memcpy(vram_queue + 1, sprite_list, (n + 1) * 16);
    if (!is_pal) {
        step_agent_sprites(3);
        if (scroll_moved) {
            scroll_step_ntsc(3, scroll_pending[0], scroll_pending[1]);
            return;
        }
        scroll_frames = 2;
    } else {
        step_agent_sprites(2);
        if (scroll_moved) {
            scroll_step_pal(2, scroll_pending[0], scroll_pending[1]);
            return;
        }
        scroll_frames = 1;
    }
    vbl_refresh = 1;
    vdp_busy = 0;
}

/* dma_sprite_list from a queue copy (length word, then the list). */
void dma_sprite_list_at(uint16_t *queue)
{
    dma_vram(A68(queue + 1), 0x827800, (uint16_t)((queue[0] + 8) >> 1));
}

static void scroll_apply(int16_t frames, int16_t dx, int16_t dy)
{
    scroll_delta[0] = dx;
    scroll_delta[1] = dy;
    scroll_frames = frames - 1;
    shift_queued_sprites(dx, dy);
    scroll_map(scroll_delta[0], scroll_delta[1]);
    vbl_refresh = 1;
    vdp_busy = 0;
}

/* scroll_step_ntsc (007074): a quarter of the pending scroll for the sprites and the map. */
static void scroll_step_ntsc(int16_t frames, int16_t px, int16_t py)
{
    scroll_apply(frames, (int16_t)(px + frames) >> 2, (int16_t)(py + frames) >> 2);
}

static int16_t third(int16_t v)
{
    return v < 0 ? -(int16_t)((uint16_t)-v / 3) : (int16_t)((uint16_t)v / 3);
}

/* scroll_step_pal (0070B2): a third of the pending scroll. */
static void scroll_step_pal(int16_t frames, int16_t px, int16_t py)
{
    scroll_apply(frames, third(px), third(py));
}

/* vblank_vdp_work (00703A): when a frame is ready (vbl_refresh) and the VDP is free: the VDP registers and
   scrolls, the queued sprite list, then one smooth scroll step. */
void vblank_vdp_work(void)
{
    int16_t f;
    if (!vbl_refresh || vdp_busy)
        return;
    vdp_busy = 0xFF;
    RefreshVdp();
    dma_sprite_list_at(vram_queue);
    f = scroll_frames;
    if (f < 0) {
        vbl_refresh = 0;
        vdp_busy = 0;
        return;
    }
    if (f == 0) {
        finish_agent_sprites();
        *(uint8_t *)((uint8_t *)&scroll_frames + 1) = 0xFF;  /* st.b on the high byte */
        scroll_delta[0] = scroll_prev[0] - map_scroll_x;
        scroll_delta[1] = scroll_prev[1] - map_scroll_y;
        shift_queued_sprites(scroll_delta[0], scroll_delta[1]);
        scroll_map(scroll_delta[0], scroll_delta[1]);
        vbl_refresh = 1;
        vdp_busy = 0;
        return;
    }
    step_agent_sprites(f);
    if (!scroll_moved) {
        scroll_frames = f - 1;
        vbl_refresh = 1;
        vdp_busy = 0;
        return;
    }
    if (is_pal)
        scroll_step_pal(f, scroll_pending[0], scroll_pending[1]);
    else
        scroll_step_ntsc(f, scroll_pending[0], scroll_pending[1]);
}

/* Sprite entry in vram_queue at sprite_len value v (the sprite queued after it). */
static struct hw_sprite *queued_sprite(uint16_t v)
{
    return (struct hw_sprite *)((uint8_t *)vram_queue + 2 + 8 + v);
}

/* shift_queued_sprites (007108): move every sprite in vram_queue after the 2 fixed ones, up to
   scroll_sprite_len, by -dx, -dy. */
void shift_queued_sprites(int16_t dx, int16_t dy)
{
    unsigned v;
    if (!(dx | dy))
        return;
    for (v = 8; v < scroll_sprite_len; v += 8) {
        struct hw_sprite *s = queued_sprite((uint16_t)v);
        s->x -= dx;
        s->y -= dy;
    }
}

static struct agent_draw_rec *draw_rec_at(uint16_t a)
{
    return (struct agent_draw_rec *)(ram + a);
}

/* Move the listed sprites of a record by dx, dy. */
static void move_rec_sprites(struct agent_draw_rec *r, int16_t dx, int16_t dy)
{
    const uint16_t *l = r->list;
    uint16_t v;
    while ((v = *l++) <= scroll_sprite_len) {
        struct hw_sprite *s = queued_sprite(v);
        s->x += dx;
        s->y += dy;
    }
}

/* step_agent_sprites (007128): move each agent record's sprites by a quarter (NTSC; a third on PAL) of the
   record's step, taken off its rest. */
void step_agent_sprites(int16_t frames)
{
    int i;
    for (i = 0; i < 4; i++) {
        struct agent_draw_rec *r = draw_rec_at((uint16_t)(draw_buf_b + i * 0x1C));
        int16_t dx, dy;
        if (!r->flag || r->list[0] > scroll_sprite_len)
            continue;
        if (!is_pal) {
            dx = (int16_t)(r->step_x + frames) >> 2;
            dy = (int16_t)(r->step_y + frames) >> 2;
        } else {
            dx = third(r->step_x);
            dy = third(r->step_y);
        }
        r->rest_x -= dx;
        r->rest_y -= dy;
        move_rec_sprites(r, dx, dy);
    }
}

/* finish_agent_sprites (0071B2): move each record's sprites by its rest. */
void finish_agent_sprites(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        struct agent_draw_rec *r = draw_rec_at((uint16_t)(draw_buf_b + i * 0x1C));
        if (!r->flag || r->list[0] > scroll_sprite_len)
            continue;
        move_rec_sprites(r, r->rest_x, r->rest_y);
    }
}

/* load_map_tiles (0071EC): planes A and B both at VRAM 0xC000, the map's tile graphics from ROM 0x3303E
   to VRAM 0x20 by the map's run list (positive = copy n tiles, negative = go back n tiles), scenery_data,
   reserve 0x426 tiles, reset the draw buffers. */
void load_map_tiles(void)
{
    uint32_t list, src = 0x3303E;
    int8_t n;

    vdp_planes[0] = 0x8230;
    vdp_planes[1] = 0x8406;
    plane_a_attr = 0;
    plane_b_attr = 0;
    vram_alloc_reset();
    vdp_ctrl_w16(0x8F02);
    vdp_ctrl_w32(0x40400000);
    scenery_data = (uint32_t)(map_tiles - 4 + (int16_t)ROM16(map_tiles - 4));
    list = (uint32_t)(map_tiles - 2 + (int16_t)ROM16(map_tiles - 2));
    n = (int8_t)ROM8(list++);
    do {
        if (n < 0)
            src += (uint32_t)(-n) * 32;  /* suba of a negative count: skips forward */
        else {
            int k = n ? n : 256, i;
            for (; k; k--, src += 32)
                for (i = 0; i < 32; i += 2)
                    vdp_data_w16(ROM16(src + i));
        }
        n = (int8_t)ROM8(list++);
    } while (n);
    vram_alloc(0x426);
    vbl_refresh = 0;
    draw_buf_ofs = 0;
    draw_buf_a = 0xCDD6;
    draw_buf_b = 0xCE46;
}

/* A map block: 2 cells from map_tiles (byte offset). */
static void put_block(uint16_t ofs)
{
    vdp_data_w32(ROM32(map_tiles + ofs));
}

static void put_ground(uint8_t block)
{
    put_block((uint16_t)(block * 4));
}

/* Building rows: map_blocks holds per row a word offset (from itself) to the row's run list: block offsets
   >= 0, negative = that many empty blocks. Skips `col` blocks, then writes `count` blocks. */
struct runs {
    uint32_t p;
    int16_t pending;        /* empties left in the current run */
};

static void runs_start(struct runs *r, uint32_t rowword, int16_t col)
{
    int16_t w;
    r->p = rowword + (int16_t)ROM16(rowword);
    r->pending = 0;
    while (col > 0) {
        w = (int16_t)ROM16(r->p);
        r->p += 2;
        if (w >= 0)
            col--;
        else {
            col += w;
            if (col < 0)
                r->pending = -col;
            if (col <= 0)
                return;
        }
    }
}

/* Next block of the run list: offset into map_tiles, or -1 for empty. */
static int32_t runs_next(struct runs *r)
{
    int16_t w;
    if (r->pending) {
        r->pending--;
        return -1;
    }
    w = (int16_t)ROM16(r->p);
    r->p += 2;
    if (w >= 0)
        return w;
    r->pending = -w - 1;
    return -1;
}

static void put_run_block(int32_t b)
{
    if (b < 0)
        vdp_data_w32(0);
    else
        put_block((uint16_t)b);
}

/* draw_map_rows_a (007328): rows + 1 building rows from map_blocks at VDP command cmd, 20 blocks each. */
static uint32_t draw_map_rows_a(uint32_t blocks, uint32_t cmd, int rows, int16_t col)
{
    int i;
    for (; rows >= 0; rows--, cmd += 0x800000, blocks += 2) {
        vdp_ctrl_w32(cmd);
        if (!ROM16(blocks)) {
            for (i = 0; i < 20; i++)
                vdp_data_w32(0);
        } else {
            struct runs r;
            runs_start(&r, blocks, col);
            for (i = 0; i < 20; i++)
                put_run_block(runs_next(&r));
        }
    }
    return blocks;
}

/* draw_map_rows_b (007384): rows + 1 ground rows from map_buf (96 block bytes per row). */
static const uint8_t *draw_map_rows_b(const uint8_t *m, uint32_t cmd, int rows)
{
    int i;
    for (; rows >= 0; rows--, cmd += 0x800000, m += 96) {
        vdp_ctrl_w32(cmd);
        for (i = 0; i < 20; i++)
            put_ground(m[i]);
    }
    return m;
}

/* draw_map (007278): snap the camera to the 16 x 8 grid within 0x4B0 x 0x248 and draw the whole visible
   map. */
void draw_map(void)
{
    uint16_t x, y;
    uint32_t blocks;
    const uint8_t *m;

    hscroll_a = hscroll_b = 0;
    vscroll_a = 0;
    vscroll_b = 0x100;
    draw_hscroll = draw_vscroll = 0;
    x = (cam_x + 8) & 0xFFF0;
    if (x > 0x4B0)
        x = (int16_t)x >= 0x4B0 ? 0x4B0 : 0;
    y = (cam_y + 4) & 0xFFF8;
    if (y > 0x248)
        y = (int16_t)y >= 0x248 ? 0x248 : 0;
    cam_x = view_org_x = map_scroll_x = map_last_x = x;
    cam_y = view_org_y = map_scroll_y = map_last_y = y;
    x >>= 4;
    y >>= 3;
    blocks = (uint32_t)map_blocks + y * 2;
    m = (const uint8_t *)map_buf + y * 96 + x;
    vdp_ctrl_w16(0x8F02);
    m = draw_map_rows_b(m, 0x50000003, 15);
    blocks = draw_map_rows_a(blocks, 0x40000003, 15, (int16_t)x);
    draw_map_rows_b(m, 0x58000003, 5);
    draw_map_rows_a(blocks, 0x48000003, 9, (int16_t)x);
}

/* A plane row or column split where it wraps: count1 items at cmd1, then count2 at cmd2. */
struct span {
    int n1, n2;
};

static struct span split(int total, int until_wrap)
{
    struct span s;
    if (until_wrap && until_wrap < total) {
        s.n1 = until_wrap;
        s.n2 = total - until_wrap;
    } else {
        s.n1 = total;
        s.n2 = 0;
    }
    return s;
}

/* Row of 2-cell blocks at the left of the view, along the plane row cmd (column byte offset col). */
static void scroll_row(int16_t edge, int bottom)
{
    uint32_t blocks;
    const uint8_t *m;
    uint16_t col, row, ra, rb;
    uint32_t cmd_g, cmd_b, colofs;
    struct span sp;
    struct runs r;
    int total, i;
    uint16_t x0;

    row = (uint16_t)(map_scroll_y + edge) >> 3;
    col = map_scroll_x >> 4;
    blocks = (uint32_t)map_blocks + row * 2 + (bottom ? 8 : 0);
    m = (const uint8_t *)map_buf + row * 96 + col;
    rb = (uint16_t)(vscroll_a + edge);
    ra = (uint16_t)(rb + (bottom ? 32 : 0));
    rb ^= 0x100;
    cmd_g = 0x40000003 | (uint32_t)(((rb & 0x1F8) << 4) & 0xFFFF) << 16;
    cmd_b = 0x40000003 | (uint32_t)(((ra & 0x1F8) << 4) & 0xFFFF) << 16;
    colofs = (uint32_t)(((-hscroll_a) & 0x1F0) >> 2) << 16;
    total = 20 + ((hscroll_a & 0xF) ? 1 : 0);
    x0 = (uint16_t)(hscroll_a + 15) >> 4;
    sp = split(total, x0);

    vdp_ctrl_w32(cmd_g | colofs);
    for (i = 0; i < sp.n1; i++)
        put_ground(*m++);
    if (sp.n2) {
        vdp_ctrl_w32(cmd_g);
        for (i = 0; i < sp.n2; i++)
            put_ground(*m++);
    }

    vdp_ctrl_w32(cmd_b | colofs);
    if (!ROM16(blocks)) {
        for (i = 0; i < sp.n1; i++)
            vdp_data_w32(0);
        if (sp.n2) {
            vdp_ctrl_w32(cmd_b);
            for (i = 0; i < sp.n2; i++)
                vdp_data_w32(0);
        }
        return;
    }
    runs_start(&r, blocks, (int16_t)col);
    for (i = 0; i < sp.n1; i++)
        put_run_block(runs_next(&r));
    if (sp.n2) {
        vdp_ctrl_w32(cmd_b);
        for (i = 0; i < sp.n2; i++)
            put_run_block(runs_next(&r));
    }
}

/* The block at column col of the building row at rowword, scanning from the end of the row (the second
   half of map_blocks, 100 words on) when col is past the middle. */
static int32_t building_at(uint32_t rowword, int16_t col)
{
    uint32_t p;
    int16_t w, n;
    if (!ROM16(rowword))
        return -1;
    if (col <= 0x30) {
        struct runs r;
        runs_start(&r, rowword, col);
        return runs_next(&r);
    }
    rowword += 0xC8;
    if (!ROM16(rowword))
        return -1;
    p = rowword + (int16_t)ROM16(rowword);
    n = 0x5F - col;
    while (n) {
        p -= 2;
        w = (int16_t)ROM16(p);
        if (w >= 0)
            n--;
        else {
            n += w;
            if (n > 0)
                continue;
            if (n < 0)
                return -1;
            break;
        }
    }
    p -= 2;
    w = (int16_t)ROM16(p);
    return w < 0 ? -1 : w;
}

/* Column of blocks at the left or right edge of the view. */
static void scroll_column(int16_t edge)
{
    uint32_t blocks, cmd0, cmd;
    const uint8_t *m;
    uint16_t col, row;
    struct span sp;
    int total, i;

    col = (uint16_t)(map_scroll_x + edge) >> 4;
    row = map_scroll_y >> 3;
    blocks = (uint32_t)map_blocks + row * 2;
    m = (const uint8_t *)map_buf + row * 96 + col;
    cmd0 = 0x40000003 | (uint32_t)((((uint16_t)(edge - hscroll_a)) & 0x1F0) >> 2) << 16;

    total = 22 + ((vscroll_b & 7) ? 1 : 0);
    sp = split(total, (uint16_t)(0x207 - vscroll_b) >> 3);
    cmd = cmd0 | (uint32_t)(((vscroll_b & 0x1F8) << 4) & 0xFFFF) << 16;
    for (i = 0; i < sp.n1 + sp.n2; i++, m += 96) {
        if (i == sp.n1)
            cmd = cmd0;
        vdp_ctrl_w32(cmd);
        put_ground(*m);
        cmd += 0x800000;
    }

    total = 26 + ((vscroll_a & 7) ? 1 : 0);
    sp = split(total, (uint16_t)(0x207 - vscroll_a) >> 3);
    cmd = cmd0 | (uint32_t)(((vscroll_a & 0x1F8) << 4) & 0xFFFF) << 16;
    for (i = 0; i < sp.n1 + sp.n2; i++, blocks += 2) {
        if (i == sp.n1)
            cmd = cmd0;
        vdp_ctrl_w32(cmd);
        put_run_block(building_at(blocks, (int16_t)col));
        cmd += 0x800000;
    }
}

/* scroll_map (007486): scroll the map by dx, dy within 0x4C0 x 0x250: the scroll registers, and the row and
   column of cells that come into view. */
void scroll_map(int16_t dx, int16_t dy)
{
    uint16_t x = (uint16_t)(map_scroll_x + dx), y = (uint16_t)(map_scroll_y + dy), old;
    int row = 0, colf = 0;

    if (x > 0x4C0)
        x = (int16_t)x >= 0x4C0 ? 0x4C0 : 0;
    dx = (int16_t)(x - map_scroll_x);
    if (y > 0x250)
        y = (int16_t)y >= 0x250 ? 0x250 : 0;
    dy = (int16_t)(y - map_scroll_y);
    map_scroll_x = x;
    map_scroll_y = y;

    old = map_last_y;
    map_last_y = y;
    if (dy) {
        if (dy < 0) {
            if ((y ^ old) & 0xFFF8)
                row = -1;
        } else if (!(old & 7) || (((y ^ old) & 0xFFF8) && (map_scroll_y & 7)))
            row = 1;
        vscroll_a = (int16_t)((vscroll_a + dy) & 0x1FF);
        vscroll_b = vscroll_a ^ 0x100;
    }
    old = map_last_x;
    map_last_x = x;
    if (dx) {
        if (dx < 0) {
            if ((x ^ old) & 0xFFF0)
                colf = -1;
        } else if (!(old & 0xF) || (((x ^ old) & 0xFFF0) && (map_scroll_x & 0xF)))
            colf = 1;
        hscroll_a = hscroll_b = (int16_t)((hscroll_a - dx) & 0x1FF);
    }
    vdp_ctrl_w16(0x8F02);
    if (row)
        scroll_row(row > 0 ? 0xB0 : 0, row > 0);
    if (colf)
        scroll_column(colf > 0 ? 0x140 : 0);
}

static uint32_t plane_a_read_cmd(short x, short y)
{
    uint16_t a;
    if ((uint16_t)x >= 0x140)
        x = x >= 0x140 ? 0x13F : 0;
    x = (short)((x - draw_hscroll) & 0x1FF);
    y = (short)((y + draw_vscroll) & 0x1FF);
    a = (uint16_t)(((y & 0xFFF8) << 4) + ((x >> 3) << 1));
    return (uint32_t)a << 16 | 3;
}

/* cell_priority_at (007812): 0x8000 unless the plane A cell at screen x, y has priority. */
uint16_t cell_priority_at(short x, short y)
{
    vdp_ctrl_w32(plane_a_read_cmd(x, y));
    return (uint16_t)~vdp_data_r16() & 0x8000;
}

/* plane_cell_at (007856): the plane A cell at screen x, y; the VDP keeps reading the next cells. */
uint16_t plane_cell_at(short x, short y)
{
    vdp_ctrl_w32(plane_a_read_cmd(x, y));
    return vdp_data_r16();
}

/* InitSceneryScripts (007894): up to 16 animated scenery scripts of map n (script table ROM 0x15300A, frame
   sets ROM 0x1536E8; set 0 picks tiles by mission variant from ROM 0x1D5826, set 0xC4 unpacks them from
   ROM 0x1D886E into script_buf), then the backdrop palette cycling (anim1) and tile animation (anim2). */
void InitSceneryScripts(short map)
{
    struct scenery_script *s = scenery_scripts;
    uint32_t tab = 0x15300A, list, src, cmd;
    uint16_t w, d2, o;
    int left = 16;

    if (map > 0) {
        list = tab + (int16_t)ROM16(tab + map * 2 - 2);
        while (left && (w = ROM16(list)) != 0) {
            uint32_t p = tab + (int16_t)w;
            list += 2;
            d2 = ROM8(p++);
            s->frames = ROM32(0x1536E8 + d2);
            if (d2 == 0) {
                uint32_t t = 0x1D5826;
                s->frames = t + (int16_t)ROM16(t + ((uint16_t)cur_mission % 3) * 2);
            } else if (d2 == 0xC4) {
                uint32_t t = 0x1D886E;
                uint16_t q = (uint16_t)cur_mission / 3;
                t += (int16_t)ROM16(t + (q % 3) * 2);
                s->frames = A68(script_buf);
                unpack(rom + t + 2, ROM16(t), script_buf);
            }
            s->loop = s->cur = p;
            o = ROM16(scenery_data + (uint8_t)(d2 >> 1));
            if (!o)
                continue;
            s->blocks = o;
            s->timer = 1;
            s++;
            left--;
        }
    }
    s->timer = 0;
    anim1_frame = 0;
    o = ROM16(scenery_data + 0x70);
    if (o) {
        anim1_pal = ROM32(scenery_data + (int16_t)o);
        o = ROM16(scenery_data + 0x72);
        if (o) {
            anim1_pal2 = ROM32(scenery_data + (int16_t)o);
            anim1_step(0);
            anim1_time = 0;
            goto anim2;
        }
    }
    anim1_frame |= 0xFF00;
anim2:
    anim2_frame = 0;
    o = ROM16(scenery_data + 0x34);
    if (o) {
        int i;
        uint32_t a = scenery_data + (int16_t)o;
        for (i = 0; i < 2; i++, a += 4) {
            uint32_t v = ROM32(a);
            anim2_data[i] = (v << 16 | v >> 16) | 0x804000;
        }
        ResetDmaQueue();
        anim2_step(0);
        /* the original queues the second block once more with the registers anim2_step left */
        src = 0x1D3738 + (int16_t)ROM16(0x1D3738 + anim2_frame) + 0x80;
        cmd = anim2_data[1];
        dma_queue_add(src, cmd, 0x40);
        FlushDma();
        anim2_time = 10;
    } else
        anim2_frame |= 0xFF00;
}

/* AnimateBackdrop (0079D2): every 20 ticks, the next frame of anim1 or else anim2. */
void AnimateBackdrop(void)
{
    if ((uint16_t)(anim_ticks - anim1_time) >= 20)
        anim1_step(20);
    else if ((uint16_t)(anim_ticks - anim2_time) >= 20)
        anim2_step(20);
}

/* anim2_step (0079EE): next frame (of 4) of the backdrop tile animation (ROM 0x1D3738): 2 blocks of 0x40
   words queued for DMA. */
void anim2_step(uint16_t dt)
{
    uint32_t src;
    anim2_time += dt;
    if ((int16_t)anim2_frame < 0)
        return;
    anim2_frame = (anim2_frame + 2) & 6;
    src = 0x1D3738 + (int16_t)ROM16(0x1D3738 + anim2_frame);
    dma_queue_add(src, anim2_data[0], 0x40);
    dma_queue_add(src + 0x80, anim2_data[1], 0x40);
}

/* write_vdp_16l (007A9E): 16 longs at set + (set + frame) to the VDP data port. */
static void write_vdp_16l(uint32_t set, uint16_t frame)
{
    uint32_t p = set + (int16_t)ROM16(set + frame);
    int i;
    for (i = 0; i < 32; i++)
        vdp_data_w16(ROM16(p + i * 2));
}

/* anim1_step (007A2C): next frame (of 3) of the palette cycling: two 32-colour sets (ROM 0x1D55C8,
   0x1D5694) written to CRAM at anim1_pal, anim1_pal2. */
void anim1_step(uint16_t dt)
{
    uint16_t f;
    anim1_time += dt;
    if ((int16_t)anim1_frame < 0)
        return;
    f = anim1_frame + 2;
    if (f >= 6)
        f = 0;
    anim1_frame = f;
    vbl_refresh |= 0x80;
    vdp_ctrl_w16(0x8F02);
    vdp_ctrl_w32(anim1_pal);
    write_vdp_16l(0x1D55C8, f);
    vdp_ctrl_w32(anim1_pal2);
    write_vdp_16l(0x1D5694, f);
    vblank_tail(1);
}

/* AdvanceScenery (007AC4): count each script down by dt; when one expires, write its next frame's tiles to
   the VRAM blocks listed in scenery_data (a negative frame loops) and wait 20 ticks x its delay byte. At
   most one script is redrawn per call; others due wait one more tick. */
void AdvanceScenery(short dt)
{
    struct scenery_script *s;
    int drawn = 0;

    for (s = scenery_scripts; s->timer; s++) {
        uint32_t p, f, b;
        uint16_t t = (uint16_t)(s->timer - dt);
        uint8_t frame;
        uint16_t groups, nblocks;
        int i, j;

        if (s->timer > (uint16_t)dt) {
            s->timer = t;
            continue;
        }
        if (drawn) {
            s->timer = 1;
            continue;
        }
        p = s->cur;
        frame = *(uint8_t *)P68(p++);
        if (frame & 0x80) {
            p = s->loop;
            frame = *(uint8_t *)P68(p++);
        }
        f = s->frames;
        b = scenery_data + s->blocks;
        groups = be16((uint8_t *)P68(f) + 2);
        nblocks = be16((uint8_t *)P68(f) + 4);
        f += 6;
        f += (int16_t)be16(P68(f + frame * 2));
        vbl_refresh |= 0x80;
        vdp_ctrl_w16(0x8F02);
        for (i = 0; i <= nblocks; i++, b += 4) {
            vdp_ctrl_w32(ROM32(b));
            for (j = 0; j <= groups; j++, f += 32) {
                const uint8_t *d = P68(f);
                int k;
                for (k = 0; k < 32; k += 2)
                    vdp_data_w16(be16(d + k));
            }
        }
        vblank_tail(1);
        drawn = 1;
        frame = *(uint8_t *)P68(p++);
        s->cur = p;
        s->timer = (uint16_t)(frame * 20);
    }
}

/* put_cells_nx3 (007C6A): cols columns of 3 cells (buffer rows 80 bytes apart), consecutive tiles. */
uint16_t *put_cells_nx3(uint16_t *p, uint16_t tile, short cols)
{
    for (; cols > 0; cols--, p++) {
        p[0] = tile++;
        p[40] = tile++;
        p[80] = tile++;
    }
    return p;
}

/* init_mission_panel (007B8C): mission HUD: window from row 22, the 4 agent portraits (9 x 3 cells) and the
   4-cell panel middle into tile_buf, DMA'd to the window; colour 15 at VRAM 0xBA80 and 0xED80; the 4
   scanner blocks; empty panel_slots; clear the message state; the 30 message cells. */
void init_mission_panel(void)
{
    uint16_t *p = tile_buf, tile;
    int i;

    vdp_window = 0x833C;
    RefreshVdp();
    window_fill_1();
    vdp_ctrl_w16(0x9296);
    p = put_cells_nx3(p, 0x8700, 9);
    p = put_cells_nx3(p, 0x8700 + 27, 9);
    p += 4;
    p = put_cells_nx3(p, 0x8700 + 54, 9);
    put_cells_nx3(p, 0x8700 + 81, 9);
    put_cells_nx3(tile_buf + 0x24 / 2, 0x85D4, 4);
    dma_plane_rows(tile_buf, 0x7B00, 2, 0x80);
    vdp_fill(0xFFFF, 0x7A800002, 0xC0);
    scanner_busy = 0;
    tile = 0x700;
    for (i = 0; i < 4; i++)
        load_panel_tiles(&tile);
    memset(panel_slots, 0xFF, 32);
    panel_phase = 0;
    *(uint16_t *)(ram + 0xA9BE) = 0;  /* hud_msg and choice_held */
    msg_time = 0;
    message_last = 0;
    message_dirty = 0;
    vdp_ctrl_w16(0x8F02);
    vdp_ctrl_w32(0x7C8A0003);
    for (i = 0; i < 30; i++)
        vdp_data_w16((uint16_t)(0x876C + i));
    vdp_fill(0xFFFF, 0x6D800003, 0x1E0);
}
