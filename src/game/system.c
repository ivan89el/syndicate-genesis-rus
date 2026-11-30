/* System layer, from system.s and gfx.s: start-up, VDP set-up and DMA, plane buffers, palettes and
   fades, the sprite list, text output, LZSS unpacking, line drawing, interrupts and pads. */
#include <setjmp.h>
#include <string.h>
#include "sys.h"

extern void GameFlow(void);
extern void load_rom_tables(void);

static jmp_buf reset_jmp;
extern uint16_t map_scroll_x, map_scroll_y, fixed_sprite_len;

struct hw_sprite sprite_list[GFX_SPRITES];

/* The program's exit(): back in main_entry the next VBlank resets the console. */
void game_exit(void)
{
    longjmp(reset_jmp, 1);
}

/* Power on (region and ROM checks skipped): reset -> boot_main. */
void game_main(void)
{
    load_rom_tables();
    setjmp(reset_jmp);
    memset(ram, 0, sizeof ram);
    boot_main();
}

/* Character routines (font_table). */
static void put_char_1x1(const struct font *f, uint16_t c);
static void put_char_2x1(const struct font *f, uint16_t c);
static void put_char_2x2(const struct font *f, uint16_t c);
static void put_char_bitmap(const struct font *f, uint16_t c);

const struct font font_table[8] = {
    {0x6DC, put_char_1x1}, {0x6E2, put_char_1x1}, {0x6E8, put_char_2x1}, {0x6EE, put_char_2x2},
    {0x6F4, put_char_bitmap}, {0x6FA, put_char_bitmap}, {0x700, put_char_bitmap}, {0x706, put_char_bitmap},
};

static struct font_state *font_state(uint16_t desc)
{
    return (struct font_state *)(ram + ((desc - 0x3978) & 0xFFFF));
}

/* c_start (0037EC): clear the boot variables and RAM, run the game. */
void c_start(void)
{
    ClearBootVars();
    GameFlow();
}

/* ClearBootVars (003836): clear 0xFFFF050C-0xFFFFB670. */
void ClearBootVars(void)
{
    memset(boot_vars, 0, 0x2C59 * 4);
}

/* putchx (00384A): PutChar with the default font. */
void putchx(uint16_t c)
{
    put_char_1x1(&font_table[1], c);
}

/* boot_main (003858): the EA logo, clear RAM, start the hardware. */
void boot_main(void)
{
    logo_intro();
    memset(ram + 0x0500, 0, 0xFB0 * 16);
    hw_start();
}

/* pad_axes (0038A0): pad directions: x -1 left, 1 right; y 1 up, -1 down. */
void pad_axes(short *x, short *y)
{
    unsigned v = pad_new & 3;
    *y = 0;
    if (v == 1)
        *y = 1;
    else if (v == 2)
        *y = -1;
    v = pad_new & 0xC;
    *x = 0;
    if (v == 4)
        *x = -1;
    else if (v == 8)
        *x = 1;
}

/* hw_start (0038D6): VDP and pads, clear the sound state, interrupts on, run the game. */
void hw_start(void)
{
    int_mask = 7;
    hint_handler = 0;
    vint_handler = 0;
    vdp_init();
    pad_init();
    memset(ram + 0xF746, 0, 0x30 * 4);
    snd_busy = 0;
    *(uint16_t *)(ram + 0xCBB2) |= 0xFF00;  /* st.b on cur_track's high byte */
    ram_CD86 = 9;
    int_mask = 3;
    main_entry();
}

/* VRAM write: the cell of a plane or the window, or tile data. On the mission screen
   the planes are drawn from the map data and only the window (from vdp_window) takes cells. */
void vram_w16(uint16_t addr, uint16_t v)
{
    int l = -1;
    uint16_t base = 0;
    if (vdp_planes[1] == 0x8406) {
        base = (uint16_t)((vdp_window & 0x3C) << 10);
        if (addr >= base)
            l = LAYER_W;
    } else if (addr >= 0xE000) {
        l = LAYER_B;
        base = 0xE000;
    } else if (addr >= 0xC000) {
        l = LAYER_A;
        base = 0xC000;
    }
    if (l >= 0)
        gfx_put(l, ((addr - base) % plane_pitch) >> 1, (addr - base) / plane_pitch, v);
    else
        gfx_tile_word(addr, v);
}

void tiles_from(uint32_t ofs, uint32_t src, unsigned words)
{
    for (; words; words--, ofs += 2, src += 2)
        gfx_tile_word(ofs, bus_read16(src));
}

/* vdp_init (003956): handlers, the VDP set-up (vdp_init_regs: planes A 0xC000, B and the window 0xE000,
   window from row 25, H40, HBlank every 50 lines), clear CRAM, VRAM and the scrolls, plane defaults. */
void vdp_init(void)
{
    hint_handler = hblank_handler;
    vint_handler = vblank_handler;
    gfx_hint(-1);
    gfx_display(1);
    WaitFrame();
    WaitFrame();
    gfx_backdrop(0);
    gfx_shadow(0);
    gfx_window(LAYER_B, 25);
    gfx_line_scroll(0, 0, 0);
    is_pal = 0;
    refresh_hz = 60;
    gfx_hint(0x31);
    ntsc_step = is_pal + 1;
    ntsc_cycle = 5;
    WaitFrame();
    clear_cram_tiles();
    gfx_tiles_clear();
    gfx_layer_clear(LAYER_A);
    gfx_layer_clear(LAYER_B);
    gfx_layer_clear(LAYER_W);
    memset(gfx_sprite_table(), 0, 80 * sizeof(struct gfx_sprite));
    gfx_scroll(LAYER_A, 0, 0);
    gfx_scroll(LAYER_B, 0, 0);
    WaitFrame();
    set_plane_size(0);
    hscroll_a = hscroll_b = 0;
    vscroll_a = vscroll_b = 0;
    vdp_planes[0] = 0x8230;
    vdp_planes[1] = 0x8407;
    vdp_window = 0x8338;
    plane_a_attr = 0;
    plane_b_attr = 0x2000;
    RefreshVdp();
    anim_ticks = 0;
    BeginSprites();
    vdp_fill(0xFFFF, 0x40200000, 0x10);
    vbl_refresh = 0;
    hint_count = 0;
    frame_ticks = 0;
    clock_ticks = 0;
}

/* WaitFrame (003A86): wait for the next VBlank. */
void WaitFrame(void)
{
    host_frame();
}

/* fade_to_black (003AB4): darken the palette in 7 steps of 3 frames. */
void fade_to_black(void)
{
    int i, j;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 3; j++)
            WaitFrame();
        palette_dim_step();
    }
}

/* One step darker for every component of a colour. */
static uint16_t dim(uint16_t c)
{
    uint16_t r = c & 0xE, g = c & 0xE0, b = c & 0xE00;
    r = r >= 2 ? r - 2 : 0;
    g = g >= 0x20 ? g - 0x20 : 0;
    b = b >= 0x200 ? b - 0x200 : 0;
    return r | g | b;
}

/* palette_dim_step (003ACA): wait a frame, darken _palette by a step and write it to CRAM. */
void palette_dim_step(void)
{
    int i;
    WaitFrame();
    for (i = 0; i < 64; i++)
        palette[i] = dim(palette[i]);
    UploadPalette();
}

void ShadowOn(void)
{
    gfx_shadow(1);
}

void ShadowOff(void)
{
    gfx_shadow(0);
}

/* set_plane_size (003B42): 0: 64x64 cells, else 128x32. */
void set_plane_size(uint16_t big)
{
    int l;
    plane_size = big;
    plane_pitch = big ? 0x100 : 0x80;
    for (l = LAYER_A; l <= LAYER_W; l++)
        gfx_layer_size(l, big ? 128 : 64, big ? 32 : 64);
}

/* RefreshVdp (003B68): the scroll values (on the mission screen the map's position). */
void RefreshVdp(void)
{
    if (vdp_planes[1] == 0x8406) {
        gfx_scroll(LAYER_A, -(int16_t)map_scroll_x, (int16_t)map_scroll_y);
        gfx_scroll(LAYER_B, -(int16_t)map_scroll_x, (int16_t)map_scroll_y);
        return;
    }
    gfx_scroll(LAYER_A, hscroll_a, vscroll_a);
    gfx_scroll(LAYER_B, hscroll_b, vscroll_b);
}

static uint16_t *plane_buf(short buf)
{
    return buf ? tile_buf2 : tile_buf;
}

/* clear_plane_buf (): clear plane buffer 0 (tile_buf) or 1 (tile_buf2). */
void ClearPlaneBuf(short buf)
{
    memset(plane_buf(buf), 0, 0x800);
}

/* fill_plane_buf (003BAE): fill a plane buffer with a tile word. */
void FillPlaneBuf(short buf, uint16_t tile)
{
    uint16_t *p = plane_buf(buf);
    int i;
    for (i = 0; i < 0x400; i++)
        p[i] = tile;
}

static uint32_t window_cmd(void)
{
    uint32_t a = (uint32_t)(((vdp_window & 0xFF) << 10) & 0xFFFF) + 0xC80;
    return vdp_vram_write((uint16_t)a);
}

/* window_fill_1 (003BCE) / window_fill_0 (003BF4): 0xC0 window cells from cell 0xC80/2 on. */
void window_fill_1(void)
{
    vdp_fill(0x8001, window_cmd(), 0xC0);
}

void window_fill_0(void)
{
    vdp_fill(0x8000, window_cmd(), 0xC0);
}

/* upload_plane (): plane buffer to plane A (0) or B (1), 25 rows of 40 cells. */
void UploadPlane(short buf)
{
    upload_plane_rows(buf, 24);
}

/* upload_plane_rows (003C1C): rows + 1 rows. */
void upload_plane_rows(short buf, short rows)
{
    uint16_t cmd = 0x4000 | (buf ? plane_b_attr : plane_a_attr);
    dma_plane_rows(plane_buf(buf), cmd, rows, plane_pitch);
}

/* dma_plane_rows (003C40): DMA rows + 1 rows of 40 cells (80 bytes apart) to VRAM (first command word
   cmd, plane at 0xC000 + ...), pitch bytes apart. */
void dma_plane_rows(const uint16_t *src, uint16_t cmd, short rows, uint16_t pitch)
{
    for (; rows >= 0; rows--) {
        dma_vram(A68(src), 0x830000 | cmd, 40);
        src += 40;
        cmd += pitch;
    }
}

/* plane_add_by_palette (003CAA): add `add` to the 1000 cells whose palette bits equal pal. */
void plane_add_by_palette(short buf, uint16_t pal, uint16_t add)
{
    uint16_t *p = plane_buf(buf);
    int i;
    for (i = 0; i < 1000; i++)
        if ((p[i] & 0x6000) == pal)
            p[i] += add;
}

/* plane_add_from_tile (003CD4): add `add` to the 1000 cells whose tile is >= first. */
void plane_add_from_tile(short buf, uint16_t first, uint16_t add)
{
    plane_add_from_tile_at(plane_buf(buf), 999, first, add);
}

/* plane_add_from_tile_at (003CEA): the same for count + 1 cells at p. */
void plane_add_from_tile_at(uint16_t *p, short count, uint16_t first, uint16_t add)
{
    for (; count >= 0; count--, p++)
        if ((*p & 0x7FF) >= first)
            *p += add;
}

/* buf_cell_offset (003CFE): pixel x, y -> byte offset of the cell in a 40-cell plane buffer. */
uint16_t buf_cell_offset(uint16_t x, uint16_t y)
{
    uint16_t r = y & 0xFFF8;
    return (uint16_t)(((r * 4) + (x >> 3) + r) * 2);
}

/* plane_cell_offset (003D10): pixel x, y -> byte offset of the cell in a VRAM plane. */
uint16_t plane_cell_offset(uint16_t x, uint16_t y)
{
    /* the shift adds the high byte of plane_pitch: 4 for 64-cell rows, 5 for 128 */
    unsigned shift = 4 + (plane_pitch >> 8);
    return (uint16_t)(((y & 0xFFF8) << shift) + ((x >> 3) << 1));
}

/* The VDP work and sound update a caller does after its own VBlank wait when the interrupt left them. */
void vblank_tail(int vdp_work)
{
    int skip = vbl_refresh & 0x80;
    vbl_refresh &= 0x7F;
    if (skip)
        return;
    if (vdp_work)
        vblank_vdp_work();
    if (ntsc_cycle) {
        snd_busy = 0xFF;
        snd_update();
        snd_busy = 0;
    }
}

static uint16_t pal_colour(uint32_t src, int i)
{
    return bus_read16(src + i * 2);
}

/* apply_palettes (): copy the 4 palette lines from pal_src into _palette, upload it. */
void ApplyPalettes(void)
{
    int l, i;
    WaitDmaClear();
    WaitVBlank();
    for (l = 0; l < 4; l++)
        for (i = 0; i < 16; i++)
            palette[l * 16 + i] = pal_colour(pal_src[l], i);
    UploadPalette();
    vblank_tail(1);
}

/* upload_palette (): DMA _palette to CRAM. */
void UploadPalette(void)
{
    dma_vram(A68(palette), 0x80C000, 0x40);
}

/* apply_palette_line (003DBC): copy palette line `line` from pal_src and upload it. */
void apply_palette_line(short line)
{
    int i;
    for (i = 0; i < 16; i++)
        palette[line * 16 + i] = pal_colour(pal_src[line], i);
    vbl_refresh |= 0x80;
    WaitVBlankAll();
    UploadPalette();
    vblank_tail(1);
}

/* set_palette_line (003E18): pal_src[line] = src and copy its 16 colours. */
void set_palette_line(short line, uint32_t src)
{
    int i;
    pal_src[line] = src;
    for (i = 0; i < 16; i++)
        palette[line * 16 + i] = pal_colour(src, i);
}

/* read_cram (003E36): CRAM into _palette. */
void read_cram(void)
{
    int i;
    for (i = 0; i < 64; i++)
        palette[i] = gfx_palette[i];
}

/* blank_display (003E64): empty sprite list, shadow off, black CRAM, tiles 0 and 1. */
void BlankDisplay(void)
{
    WaitDmaClear();
    BeginSprites();
    LinkSprites();
    WaitVBlank();
    EndSprites();
    ShadowOff();
    vbl_refresh = 0;
    clear_cram_tiles();
    vblank_tail(1);
}

/* clear_cram_tiles (003EAC): clear CRAM and _palette; tile 0 = colour 0, tile 1 = colour 15. */
void clear_cram_tiles(void)
{
    int i;
    for (i = 0; i < 64; i++)
        gfx_palette[i] = palette[i] = 0;
    vdp_fill(0, 0x40000000, 0x10);
    vdp_fill(0xFFFF, 0x40200000, 0x10);
}

/* fade_in (): fade _palette towards the pal_src lines in 7 steps of 6 ticks. */
void FadeIn(void)
{
    int i;
    WaitVBlankAll();
    for (i = 0; i < 7; i++) {
        frame_ticks = 0xFA;
        fade_in_step();
        while ((signed char)frame_ticks < 0)
            host_frame();
    }
}

/* One step up for every component that differs from the target (byte arithmetic as the original). */
static uint16_t towards(uint16_t c, uint16_t t)
{
    uint8_t b = (c >> 8) & 0xE, g = c & 0xE0, r = c & 0xE;
    if (b != ((t >> 8) & 0xE))
        b += 2;
    if (g != (t & 0xE0))
        g += 0x20;
    if (r != (t & 0xE))
        r += 2;
    return (uint16_t)(b << 8 | (uint8_t)(g | r));
}

/* fade_in_step (003F0A): every colour one step towards its pal_src colour, upload. */
void fade_in_step(void)
{
    int l, i;
    WaitVBlank();
    for (l = 0; l < 4; l++)
        for (i = 0; i < 16; i++)
            palette[l * 16 + i] = towards(palette[l * 16 + i], pal_colour(pal_src[l], i));
    UploadPalette();
    vblank_tail(1);
}

/* fade_out (): fade _palette to black in 7 steps, then blank_display. */
void FadeOut(void)
{
    int i;
    for (i = 0; i < 7; i++) {
        frame_ticks = 0xFA;
        fade_out_step();
        while ((signed char)frame_ticks < 0)
            host_frame();
    }
    BlankDisplay();
}

/* fade_out_step (003FA0): darken _palette by a step, upload. */
void fade_out_step(void)
{
    int i;
    WaitVBlank();
    for (i = 0; i < 64; i++)
        palette[i] = dim(palette[i]);
    UploadPalette();
    vblank_tail(1);
}

/* half_bright (004004): _palette to CRAM at half brightness (then the full one is uploaded again). */
void half_bright(void)
{
    int i;
    WaitVBlank();
    for (i = 0; i < 64; i++)
        gfx_palette[i] = (palette[i] >> 1) & 0x666;
    UploadPalette();
    vblank_tail(1);
}

void vram_alloc_reset(void)
{
    vram_next = 2;
}

/* vram_alloc (00406A): reserve tiles; returns the first. */
uint16_t vram_alloc(uint16_t tiles)
{
    uint16_t t = vram_next;
    vram_next += tiles;
    return t;
}

/* dma_to_tile (004076): DMA words from src to VRAM tile `tile`. */
void dma_to_tile(uint32_t src, uint16_t tile, uint16_t words)
{
    tiles_from((uint32_t)tile << 5, src, words);
}

/* dma_vram (004088): DMA words from src (68000 address) with command cmd (second word << 16 | first
   word): to CRAM (first word 0xC000) or VRAM. */
void dma_vram(uint32_t src, uint32_t cmd, uint16_t words)
{
    uint16_t a = cmd_addr(cmd << 16 | cmd >> 16);
    if ((cmd & 0xC000) == 0xC000) {
        for (a >>= 1; words; words--, src += 2, a++)
            gfx_palette[a & 0x3F] = bus_read16(src) & 0xEEE;
        return;
    }
    for (; words; words--, src += 2, a += 2)
        vram_w16(a, bus_read16(src));
}

/* ResetDmaQueue (0040D0) */
void ResetDmaQueue(void)
{
    vdp_queue_end = 0xCC70;
}

/* dma_queue_add (0040D8): queue a DMA for FlushDma; ignored when the queue is full. */
void dma_queue_add(uint32_t src, uint32_t cmd, uint16_t words)
{
    struct dma_entry *e;
    if (vdp_queue_end >= 0xCD38)
        return;
    e = (struct dma_entry *)(ram + vdp_queue_end);
    e->src = src;
    e->cmd = cmd;
    e->words = words;
    vdp_queue_end += 10;
}

/* flush_dma (): run every queued DMA (the queue is not reset). */
void FlushDma(void)
{
    uint16_t a;
    for (a = 0xCC70; a < vdp_queue_end; a += 10) {
        struct dma_entry *e = (struct dma_entry *)(ram + a);
        dma_vram(e->src, e->cmd, e->words);
    }
}

/* vdp_fill (00410E): write value count times at VDP command cmd. */
void vdp_fill(uint16_t value, uint32_t cmd, short count)
{
    uint16_t a = cmd_addr(cmd);
    for (; count > 0; count--, a += 2)
        vram_w16(a, value);
}

/* WaitDmaClear (004126): DMA is instant here. */
void WaitDmaClear(void)
{
}

/* WaitVBlankAll (004136): wait for a VBlank (the interrupt does its VDP work). */
void WaitVBlankAll(void)
{
    vbl_wait = 0xFF;
    while (vbl_wait)
        host_frame();
}

/* WaitVBlank (004144): wait for a VBlank, leaving its VDP work to the caller (vbl_refresh bit 7). */
void WaitVBlank(void)
{
    vbl_wait = 0xFF;
    vbl_refresh = 0x80;
    while (vbl_wait)
        host_frame();
}

/* FrameEnd (004150): the sound update when the VBlank left it. */
void FrameEnd(void)
{
    vblank_tail(0);
}

/* vblank_handler (0041B0) */
void vblank_handler(void)
{
    signed char r;

    read_pads();
    vbl_wait = 0;
    vbl_count++;
    anim_ticks++;
    ntsc_cycle -= ntsc_step;
    if ((signed char)ntsc_cycle < 0)
        ntsc_cycle = 5;
    r = (signed char)vbl_refresh;
    if (r < 0)
        vbl_refresh &= 0x7F;
    else {
        if (r > 0)
            vblank_vdp_work();
        if (!snd_busy && ntsc_cycle) {
            snd_busy = 0xFF;
            snd_update();
            snd_busy = 0;
        }
    }
    hblank_handler();
}

/* hblank_handler (004202): count frame_ticks and the clock on 3 of every 4 calls. */
void hblank_handler(void)
{
    if (hint_count-- == 0) {
        hint_count += 3;
        return;
    }
    frame_ticks++;
    clock_ticks++;
}

/* pad_init (00421E): clear the pad state (0xFFFFCD38-0xFFFFCD57). */
void pad_init(void)
{
    memset(&pad_new, 0, 32);
}

/* LatchPadState (004280): latch presses until the latch is consumed (set to 0x7F). */
void LatchPadState(void)
{
    uint8_t *b = &abort_flag;
    int i;
    latches[0] = b[0];
    for (i = 1; i < 8; i++)
        if (!b[i] || !latches[i])
            latches[i] = b[i];
}

static const short pad_dir_table[16] = {-1, 0, 4, -1, 6, 7, 5, 6, 2, 1, 3, 2, -1, -1, -1, -1};

static unsigned char start_state(unsigned char cur, int pressed)
{
    if (!pressed)
        return 0;
    return cur ? cur : 0xFF;
}

/* read_pads (00429C): both pads, from the host input. */
void read_pads(void)
{
    unsigned p1 = host_buttons(0), p2 = host_buttons(1);

    abort_flag = start_state(abort_flag, p1 & BTN_START);
    btn_a = p1 & BTN_A ? 0xFF : 0;
    pad2_start_b = start_state(pad2_start_b, p2 & BTN_START);
    pad2_btn_a = p2 & BTN_A ? 0xFF : 0;
    btn_b = p1 & BTN_B ? 0xFF : 0;
    btn_c = p1 & BTN_C ? 0xFF : 0;
    pad_new = p1 & 0xF;
    pad_dir = pad_dir_table[pad_new];
    pad2_btn_b = p2 & BTN_B ? 0xFF : 0;
    pad2_btn_c = p2 & BTN_C ? 0xFF : 0;
    pad2_new = p2 & 0xF;
    pad2_dir = pad_dir_table[pad2_new];
}

/* wait_or_start (00437C): wait periods + 1 periods of 20 ticks; Start ends it (abort_flag = 0x7F). */
void wait_or_start(short periods)
{
    for (; periods >= 0; periods--) {
        frame_ticks = 0xEC;
        while ((signed char)frame_ticks < 0)
            host_frame();
        if ((signed char)abort_flag < 0) {
            abort_flag = 0x7F;
            return;
        }
    }
}

/* wait_ticks (00439C): wait periods + 1 periods of 20 ticks. */
void wait_ticks(short periods)
{
    for (; periods >= 0; periods--) {
        frame_ticks = 0xEC;
        while ((signed char)frame_ticks < 0)
            host_frame();
    }
}

/* begin_sprites (): the 2 fixed entries (the second masks sprites on the panel lines) and 7 masking
   pieces at x 1. */
void BeginSprites(void)
{
    int i;
    ResetSprites();
    for (i = 0; i < 7; i++)
        queue_sprite_hw(0x6A8, 1, (short)(0x80 + i * 0x20), 0);
}

/* ResetSprites (0043E6) */
void ResetSprites(void)
{
    sprite_len = 8;
    sprite_list[0].y = 0x148;
    sprite_list[0].size_link = 0x301;
    sprite_list[0].attr = 0;
    sprite_list[0].x = 1;
    sprite_list[1].y = 0x148;
    sprite_list[1].size_link = 0x300;
    sprite_list[1].attr = 0;
    sprite_list[1].x = 0;
    sprite_src[0].sheet = sprite_src[1].sheet = -1;
}

/* LinkSprites (004404): the link field of every sprite in the list. */
void LinkSprites(void)
{
    unsigned n = sprite_len >> 3, i;
    sprite_list[1].size_link = (uint16_t)((sprite_list[1].size_link & 0xFF00) | (n & 0xFF));
    for (i = n - 1; (uint8_t)i; i--)
        sprite_list[i + 1].size_link = (uint16_t)((sprite_list[i + 1].size_link & 0xFF00) | (i & 0xFF));
}

/* end_sprites (): DMA the sprite list to the sprite table. */
void EndSprites(void)
{
    dma_sprite_list();
}

/* dma_sprite_list (004426) */
void dma_sprite_list(void)
{
    gfx_sprites((struct gfx_sprite *)sprite_list, sprite_src, (sprite_len + 8) >> 3, hud_sprites(fixed_sprite_len));
}

/* The first HUD sprite on the mission screen: the ones after the 2 FixedSprites queued at fixed. */
unsigned hud_sprites(uint16_t fixed)
{
    return vdp_planes[1] == 0x8406 ? fixed / 8u + 3 : GFX_SPRITES;
}

struct gfx_sprite_src sprite_src[GFX_SPRITES];
static int src_sheet = -1;
static uint16_t src_base;

void sprite_source(int sheet, uint16_t base)
{
    src_sheet = sheet;
    src_base = base;
}

/* The source of the sprite at sprite_len, whose cell word is attr. */
void sprite_src_set(uint16_t attr)
{
    struct gfx_sprite_src *s = &sprite_src[sprite_len >> 3];
    s->sheet = (int16_t)src_sheet;
    s->index = (uint16_t)((attr & 0x7FF) - src_base);
}

/* Sprite pieces (size word, tile word) are read from their 68000 address; each queue routine returns
   the address after the piece. */
static uint32_t put_sprite(uint32_t piece, short x, short y, uint16_t tile)
{
    struct hw_sprite *s;
    sprite_len += 8;
    s = (struct hw_sprite *)((uint8_t *)sprite_list + sprite_len);
    s->y = y;
    s->size_link = bus_read16(piece);
    s->attr = tile + bus_read16(piece + 2);
    s->x = x;
    sprite_src_set(s->attr);
    return piece + 4;
}

static short piece_height(uint32_t piece)
{
    return (short)(((bus_read16(piece) >> 8) & 3) << 3);
}

/* queue_sprite (): piece at screen x, y with tile offset `tile`. */
uint32_t queue_sprite(uint32_t piece, short x, short y, uint16_t tile)
{
    return put_sprite(piece, x + 0x80, y + 0x80, tile);
}

/* queue_sprite_hw (): x, y already in VDP coordinates. */
uint32_t queue_sprite_hw(uint32_t piece, short x, short y, uint16_t tile)
{
    return put_sprite(piece, x, y, tile);
}

/* queue_sprite_bottom (004458): anchored at the bottom of the piece. */
uint32_t queue_sprite_bottom(uint32_t piece, short x, short y, uint16_t tile)
{
    return put_sprite(piece, x + 0x80, y - piece_height(piece) + 0x78, tile);
}

/* queue_sprite_yflip_bottom (00447C): y mirrored (0x140 - y). */
uint32_t queue_sprite_yflip_bottom(uint32_t piece, short x, short y, uint16_t tile)
{
    return put_sprite(piece, x + 0x80, 0x140 - (y + piece_height(piece)), tile);
}

/* queue_sprite_yflip (0044A2): y mirrored (0x148 - y). */
uint32_t queue_sprite_yflip(uint32_t piece, short x, short y, uint16_t tile)
{
    return put_sprite(piece, x + 0x80, 0x148 - y, tile);
}

/* The _lim variants drop the piece when the list is full (75 sprites in the original). */
uint32_t queue_sprite_lim(uint32_t piece, short x, short y, uint16_t tile)
{
    return queue_sprite_hw_lim(piece, x + 0x80, y + 0x80, tile);
}

uint32_t queue_sprite_hw_lim(uint32_t piece, short x, short y, uint16_t tile)
{
    if (sprite_len >= (GFX_SPRITES - SPRITE_ROOM) * 8)
        return piece + 4;
    return put_sprite(piece, x, y, tile);
}

uint32_t queue_sprite_bottom_lim(uint32_t piece, short x, short y, uint16_t tile)
{
    if (sprite_len >= (GFX_SPRITES - SPRITE_ROOM) * 8)
        return piece + 4;
    return put_sprite(piece, x + 0x80, y - piece_height(piece) + 0x78, tile);
}

uint32_t queue_sprite_yflip_bottom_lim(uint32_t piece, short x, short y, uint16_t tile)
{
    if (sprite_len >= (GFX_SPRITES - SPRITE_ROOM) * 8)
        return piece + 4;
    return put_sprite(piece, x + 0x80, 0x140 - (y + piece_height(piece)), tile);
}

uint32_t queue_sprite_yflip_lim(uint32_t piece, short x, short y, uint16_t tile)
{
    if (sprite_len >= (GFX_SPRITES - SPRITE_ROOM) * 8)
        return piece + 4;
    return put_sprite(piece, x + 0x80, 0x148 - y, tile);
}

void spr_hw(struct spr *s)
{
    queue_sprite_hw(s->piece, s->x, s->y, s->attr);
    s->attr += bus_read16(s->piece + 2);
    s->piece += 4;
}

void spr_q(struct spr *s)
{
    s->x += 0x80;
    s->y += 0x80;
    spr_hw(s);
}

int16_t spr_word(struct spr *s)
{
    int16_t v = (int16_t)bus_read16(s->piece);
    s->piece += 2;
    return v;
}

/* text_reset (004560): text position 0,0 in tile_buf. */
void text_reset(void)
{
    text_col = text_row = 0;
    text_ptr = A68(tile_buf);
    text_x = 0;
    text_y = 0;
    text_left = 0;
}

/* load_font (004572): load font `font` (1-based descriptor offset; negative = with the second colour
   set): reserve VRAM tiles and DMA the glyphs. */
void load_font(short font)
{
    unsigned second = 0;
    uint32_t a0, src;
    uint16_t n, words, tile, attr;

    if (font < 0) {
        font = -font;
        second = 2;
    }
    a0 = 0x6DC + font - 1;
    n = ROM8(a0 + 1);
    words = n << 4;
    src = a0 + ROM16(a0 + 4);
    tile = vram_alloc(n);
    attr = tile + 0x2000;
    *(uint16_t *)(ram + ((a0 - 0x3978) & 0xFFFF)) = attr;
    *(uint16_t *)(ram + ((a0 + second - 0x3976) & 0xFFFF)) = attr;
    if (second)
        src += words * 2;
    dma_to_tile(src, tile, words);
}

/* text_color (0045B6): colour code 2 selects attr2, others attr1. */
static void text_color(const struct font *f, uint16_t c)
{
    struct font_state *s = font_state(f->desc);
    s->attr = c == 2 ? s->attr2 : s->attr1;
}

/* text_flags (0045C8): the high byte of the font attribute = (it & 7) | flags * 2. */
static void text_flags(const struct font *f, uint16_t flags)
{
    struct font_state *s = font_state(f->desc);
    s->attr = (uint16_t)((s->attr & 0x07FF) | (uint8_t)(flags << 1) << 8);
}

/* text_at (): text position cell x, row y of the plane buffers (x >= 128: tile_buf2). */
void TextAt(short x, short row)
{
    uint8_t *p = (uint8_t *)tile_buf;
    text_col = x;
    text_row = row;
    if (x & 0x80)
        p += 0x800;
    p += (uint8_t)(x << 1) + (uint16_t)(row * 0x50);
    text_ptr = A68(p);
}

static void text_at_bytes(const uint8_t **s)
{
    uint8_t x = *(*s)++;
    uint8_t y = *(*s)++;
    TextAt(x, y);
}

static void text_newline(void)
{
    TextAt(text_col, text_row + 1);
}

/* text_skip (0046B2) / text_back (0046BC): move by the font's cell step. */
static void text_skip(const struct font *f)
{
    text_ptr += ROM16(f->desc + 2);
}

static void text_back(const struct font *f)
{
    text_ptr -= ROM16(f->desc + 2);
}

static uint16_t *text_cell(void)
{
    return (uint16_t *)P68(text_ptr);
}

/* Control codes below the font's first character: 8 back, 13 newline, 0-2 colour, 31 blank cell,
   others skip a cell. Returns 1 when c was one. */
static int text_control(const struct font *f, uint16_t c)
{
    uint8_t first = ROM8(f->desc);
    uint8_t b = (uint8_t)c;
    if (b >= first)
        return 0;
    if (b == 8)
        text_back(f);
    else if (b == 13)
        text_newline();
    else if (b <= 2)
        text_color(f, b);
    else if (b == 0x1F) {
        *text_cell() = 0;
        text_ptr += 2;
    } else
        text_skip(f);
    return 1;
}

/* The glyph index in the low byte of c, its high byte kept, as the original's sub.b. */
static uint16_t glyph_index(const struct font *f, uint16_t c)
{
    return (uint16_t)((c & 0xFF00) | (uint8_t)(c - ROM8(f->desc)));
}

/* put_char_1x1 (0046CA): one cell per character. */
static void put_char_1x1(const struct font *f, uint16_t c)
{
    if (text_control(f, c))
        return;
    *text_cell() = glyph_index(f, c) + font_state(f->desc)->attr;
    text_ptr += 2;
}

/* put_char_2x1 (00470A): two cells side by side. */
static void put_char_2x1(const struct font *f, uint16_t c)
{
    uint16_t t, *p;
    if (text_control(f, c))
        return;
    t = (uint16_t)(glyph_index(f, c) * 2) + font_state(f->desc)->attr;
    p = text_cell();
    p[0] = t;
    p[1] = t + 1;
    text_ptr += 4;
}

/* put_char_2x2 (004750): 2x2 cells (40-cell rows). */
static void put_char_2x2(const struct font *f, uint16_t c)
{
    uint16_t t, *p;
    if (text_control(f, c))
        return;
    t = (uint16_t)(glyph_index(f, c) * 4) + font_state(f->desc)->attr;
    p = text_cell();
    p[0] = t;
    p[40] = t + 1;
    p[1] = t + 2;
    p[41] = t + 3;
    text_ptr += 4;
}

/* put_char_bitmap (0047A8): draw the glyph into the overlay at text_x, text_y (proportional). */
static void put_char_bitmap(const struct font *f, uint16_t c)
{
    uint8_t first = ROM8(f->desc), b = (uint8_t)c;
    uint8_t width = ROM8(f->desc + 1);
    if (b < first) {
        if (b == 8) {
            text_x -= width;
            return;
        }
        if (b == 13) {
            text_x = text_left;
            text_y += 8;
            return;
        }
    } else
        overlay_glyph(text_x, text_y, ROM32(f->desc + 2) + (uint16_t)(glyph_index(f, c) << 5), 8);
    text_x += width;
}

/* text_cursor (): bitmap text position x, y (also the line start). */
void TextCursor(short x, short y)
{
    text_x = x;
    text_y = y;
    text_left = x;
}

/* print (): the 0-terminated string with font `font` (0x17: x, y bytes follow; negative: flags). */
/* Returns the address after the string's terminator (a0 in the original). */
char *Print(short font, char *s)
{
    const struct font *f = &font_table[(font >> 3) & 7];
    const uint8_t *p = (const uint8_t *)s;
    uint8_t c;
    while ((c = *p++) != 0) {
        if (c == 0x17)
            text_at_bytes(&p);
        else if (c & 0x80)
            text_flags(f, (uint16_t)(int8_t)c);
        else
            f->put(f, c);
    }
    return (char *)p;
}

/* print_wrap (): print up to width characters, breaking after a space; returns the rest of the text. */
char *PrintWrap(short font, char *s, short width)
{
    const struct font *f = &font_table[(font >> 3) & 7];
    char *a1 = s, *brk = s;
    short n;
    char c;

    for (n = width; n > 0; n--) {
        c = *a1++;
        if (!c) {
            brk = a1;
            goto out;
        }
        if (c == ' ')
            brk = a1;
    }
    c = *a1++;
    if (!c || c == ' ')
        brk = a1;
out:
    for (n = (short)(brk - s) - 1; n > 0; n--)
        f->put(f, (uint16_t)(int8_t)*s++);
    while (*s++ == ' ')
        ;
    return s - 1;
}

/* PrintAt (005162): fonts below 0x20 at cell positions, the bitmap fonts at pixels. */
char *PrintAt(short x, short y, short font, char *s)
{
    if ((uint16_t)font < 0x20)
        TextAt(x, y);
    else
        TextCursor(x, y);
    return Print(font, s);
}

/* PrintVertical (0051C0): like PrintAt, one character per line (unused). */
void PrintVertical(short x, short y, short font, char *s)
{
    const struct font *f = &font_table[(font >> 3) & 7];
    if ((uint16_t)font < 0x20)
        TextAt(x, y);
    else
        TextCursor(x, y);
    while (*s) {
        f->put(f, (uint16_t)(int8_t)*s++);
        f->put(f, 13);
    }
}

void TextColor(short font, short colour)
{
    text_color(&font_table[(font >> 3) & 7], (uint8_t)colour);
}

void TextFlags(short font, short flags)
{
    text_flags(&font_table[(font >> 3) & 7], (uint8_t)flags);
}

/* PutChar (005202): the font's character routine. */
void PutChar(short font, short c)
{
    const struct font *f = &font_table[(font >> 3) & 7];
    f->put(f, (uint16_t)(int8_t)c);
}

/* fill_rect (): fill w x h cells of the plane buffers at cell x, row with a tile word. */
void FillRect(short x, short row, short w, short h, uint16_t tile)
{
    uint8_t *p = (uint8_t *)tile_buf;
    int i, j;
    if (x & 0x80)
        p += 0x800;
    p += (uint8_t)(x << 1) + (uint16_t)(row * 0x50);
    for (j = 0; j < h; j++, p += 0x50)
        for (i = 0; i < w; i++)
            ((uint16_t *)p)[i] = tile;
}

void NopSaveRestore(void)
{
}

/* LZSS (unpack, 004836): 4 KB window in _grid starting at 0xFEE (cleared unless `clear` is 0); each flag
   byte gives 8 items, bit set = literal byte, clear = 12-bit position + 4-bit length - 3. out() takes each
   byte. Returns the end of the packed data. */
const uint8_t *lzss_decode(const uint8_t *src, uint32_t len, int clear, void (*out)(void *ctx, uint8_t b),
                           void *ctx)
{
    uint8_t *win = grid_bytes;
    const uint8_t *end = src + len;
    uint16_t r = 0xFEE, flags = 0;

    if (clear)
        memset(win, 0, 0x3FC * 4);
    for (;;) {
        flags >>= 1;
        if (!(flags & 0x100)) {
            if (src >= end)
                return src;
            flags = 0xFF00 | *src++;
        }
        if (flags & 1) {
            uint8_t b;
            if (src >= end)
                return src;
            b = *src++;
            out(ctx, b);
            win[r] = b;
            r = (r + 1) & 0xFFF;
        } else {
            uint16_t pos, n;
            uint8_t lo, hi;
            if (src >= end)
                return src;
            lo = *src++;
            if (src >= end)
                return src;
            hi = *src++;
            pos = (uint16_t)(((hi << 4) & 0xF00) | lo);
            for (n = (hi & 0xF) + 3; n; n--) {
                uint8_t b = win[pos];
                pos = (pos + 1) & 0xFFF;
                out(ctx, b);
                win[r] = b;
                r = (r + 1) & 0xFFF;
            }
        }
    }
}

static void out_mem(void *ctx, uint8_t b)
{
    uint8_t **d = ctx;
    *(*d)++ = b;
}

/* A graphic loaded from its PNG file instead of the packed data at src: its data, and the window left as
   unpacking it leaves it. */
static const uint8_t *unpacked_gfx(const uint8_t *src, uint32_t *n)
{
    const uint8_t *g = host_unpacked(A68(src) - 2, n);
    uint32_t i;
    if (!g)
        return 0;
    memset(grid_bytes, 0, 0x3FC * 4);
    for (i = 0; i < *n; i++)
        grid_bytes[(0xFEE + i) & 0xFFF] = g[i];
    return g;
}

/* unpack (004836): unpack len bytes at src to dst (bytes in memory order); returns the end of dst. */
uint8_t *unpack(const uint8_t *src, uint32_t len, uint8_t *dst)
{
    uint32_t n;
    const uint8_t *g = unpacked_gfx(src, &n);
    if (g) {
        memcpy(dst, g, n);
        return dst + n;
    }
    lzss_decode(src, len, 1, out_mem, &dst);
    return dst;
}

int32_t Unpack(void *src, int32_t len, void *dst)
{
    return (int32_t)(unpack(src, (uint32_t)len, dst) - (uint8_t *)dst);
}

void *UnpackToBuffer(void *src, int32_t len)
{
    unpack(src, (uint32_t)len, (uint8_t *)tile_buf);
    return tile_buf;
}

/* unpack_to_vram (0048C8): unpack tile data to tile store offset vram; returns the bytes written. */
uint16_t unpack_to_vram(const uint8_t *src, uint32_t len, uint16_t vram)
{
    uint32_t n;
    const uint8_t *g = unpacked_gfx(src, &n);
    if (!g)
        untranslated("unpack_to_vram: packed tiles that are not in gfx/");
    gfx_tile_bytes(vram, g, n);
    return (uint16_t)n;
}

/* Outcode against the 32x24 bitmap: bit 7 x < 0, bit 6 x >= 32, bit 1 y < 0, bit 0 y >= 24. */
static unsigned outcode(short x, short y)
{
    unsigned c = 0;
    if ((uint16_t)x >= 32)
        c |= x >= 32 ? 0x40 : 0x80;
    if ((uint16_t)y >= 24)
        c |= y >= 24 ? 1 : 2;
    return c;
}

struct clip {
    short adx, ady, dx, dy;
};

/* clip_end (004A3C): move one end (x, y) to the bitmap edge for its outcode, shortening the line. */
static void clip_end(struct clip *k, short *x, short *y, unsigned code)
{
    short d;
    int ymode;

    if (code & 0x80 || code & 0x40) {
        if (code & 0x80) {
            d = -*x;
            k->adx -= d;
            d = (short)((int32_t)d * k->dy / k->dx);
            *y += d;
            *x = 0;
        } else {
            d = *x - 31;
            k->adx -= d;
            d = (short)((int32_t)d * k->dy / k->dx);
            *y -= d;
            *x = 31;
        }
        k->ady -= d < 0 ? -d : d;
        if ((uint16_t)*y < 24)
            return;
        ymode = *y >= 24 ? 1 : 2;
    } else
        ymode = (code & 2) ? 2 : 1;
    if (ymode == 2) {
        d = -*y;
        k->ady -= d;
        d = (short)((int32_t)d * k->dx / k->dy);
        *x += d;
        if ((uint16_t)*x >= 32) {
            k->adx |= (short)0xFF00;
            return;
        }
        k->adx -= d < 0 ? -d : d;
        *y = 0;
    } else {
        d = *y - 23;
        k->ady -= d;
        d = (short)((int32_t)d * k->dx / k->dy);
        *x -= d;
        if ((uint16_t)*x >= 32) {
            k->adx |= (short)0xFF00;
            return;
        }
        k->adx -= d < 0 ? -d : d;
        *y = 23;
    }
}

/* clip_line (004998): clip the line x0, y0, dx, dy to the 32x24 bitmap. Returns 0 when nothing is
   visible; else x0, y0 = the visible start, dx, dy = the visible length with the original signs. */
int clip_line(short *x0, short *y0, short *dx, short *dy)
{
    struct clip k;
    short x1 = *x0 + *dx, y1 = *y0 + *dy;
    unsigned c0, c1;

    k.dx = *dx;
    k.dy = *dy;
    k.adx = *dx < 0 ? -*dx : *dx;
    k.ady = *dy < 0 ? -*dy : *dy;
    c0 = outcode(*x0, *y0);
    c1 = outcode(x1, y1);
    if (c0 & c1)
        return 0;
    if (c0)
        clip_end(&k, x0, y0, c0);
    if (c1)
        clip_end(&k, &x1, &y1, c1);
    if (k.adx < 0 || k.ady < 0)
        return 0;
    *dx = k.dx < 0 ? -k.adx : k.adx;
    *dy = k.dy < 0 ? -k.ady : k.ady;
    return 1;
}

/* The bitmap is 4 columns of 8 pixels, each 24 rows of 4 bytes (2 pixels a byte, left pixel high). */
static void plot(uint8_t *bm, short x, short y, uint32_t colours)
{
    uint8_t *b = bm + (x >> 3) * 96 + y * 4 + ((x & 7) >> 1);
    if (x & 1)
        *b = (uint8_t)((*b & 0xF0) | (colours & 0xFF));
    else
        *b = (uint8_t)((*b & 0x0F) | ((colours >> 16) & 0xFF));
}

/* line_bitmap (004B22): draw a line (clip_line arguments) into the bitmap with colour masks colours
   (bits 16-23: left pixel, 0-7: right pixel). */
void line_bitmap(short x0, short y0, short dx, short dy, uint8_t *bitmap, uint32_t colours)
{
    short sx, sy, adx, ady, e, n;

    if (!clip_line(&x0, &y0, &dx, &dy))
        return;
    sy = dy < 0 ? -1 : 1;
    ady = dy < 0 ? -dy : dy;
    sx = dx < 0 ? -1 : 1;
    adx = dx < 0 ? -dx : dx;
    if ((uint16_t)ady <= (uint16_t)adx) {
        e = adx >> 1;
        for (n = adx; n >= 0; n--) {
            plot(bitmap, x0, y0, colours);
            x0 += sx;
            if ((uint16_t)e < (uint16_t)ady) {
                e = e - ady + adx;
                y0 += sy;
            } else
                e -= ady;
        }
    } else {
        e = ady >> 1;
        for (n = ady; n >= 0; n--) {
            plot(bitmap, x0, y0, colours);
            y0 += sy;
            if ((uint16_t)e < (uint16_t)adx) {
                e = e - adx + ady;
                x0 += sx;
            } else
                e -= adx;
        }
    }
}
