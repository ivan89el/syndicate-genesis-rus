/* Screen set-up and the line/text overlay, from screens.s. The overlay is a 40 x 21 cell area (from
   screen row 8) whose tiles are taken from a tile memory as lines and bitmap text reach their cells. */
#include <string.h>
#include "render.h"
#include "draw.h"

extern char objects[];
extern short grid[];
extern uint16_t line_attr, line_next, line_cells[840], line_count;
extern uint32_t line_tiles;
extern uint16_t line_map[];
extern uint16_t menu_buf[];
extern uint16_t pal_buf[16];
extern uint8_t intro_buf[];
extern uint16_t gfx_tile, panel_attr;
extern unsigned char prev_screen;
extern char keep_screen;
extern uint16_t mission_tile_attr;
extern uint16_t mission_tiles[4];
extern short body_shown, body_wanted, sel_agent_ok, weapon_icon_shown, weapon_icon_wanted;
extern short portrait_shown, portrait_wanted;
extern short list_sel, list_count, slot_sel;
extern unsigned char pad_lock;

/* Sprite queueing with the original's register effects: each piece adds its tile word to ATTR. */
static int16_t X, Y;
static uint16_t ATTR;

static void q_hw(uint32_t piece)
{
    queue_sprite_hw(piece, X, Y, ATTR);
    ATTR += bus_read16(piece + 2);
}

static void q(uint32_t piece)
{
    X += 0x80;
    Y += 0x80;
    q_hw(piece);
}

/* main_entry (00A164): run the C program; when it returns the console resets. */
void main_entry(void)
{
    c_start();
}

/* setup_mission_screen (00A17E): init_screen, the map's palettes (ROM 0x2B790 by map_palette),
   load_map_tiles, the people sprites (ROM 0x2BC22 at tile 0x428), the mission variant's sprites
   (cur_mission & 3: ROM 0x2E086 at 0x78A, ROM 0x2DC38 at 0x531, mission_tile_attr), 4 sets from ROM
   0x2F9EC from tile 0x5E1 (mission_tiles), init_mission_panel. */
void SetupMissionScreen(void)
{
    uint32_t p = 0x2B790;
    uint16_t idx, saved;
    int i;

    init_screen(0);
    p += (int16_t)ROM16(p + map_palette * 2 - 2);
    for (i = 0; i < 4; i++)
        pal_src[i] = p + i * 0x20;
    load_map_tiles();
    vram_alloc(unpack_tiles_at(0x2BC22, 0x428));
    idx = (uint16_t)cur_mission & 3;
    unpack_tiles_at(0x2E086 + (int16_t)ROM16(0x2E086 + idx * 2), 0x78A);
    mission_tile_attr = ROM16(0x2DC38 + 8 + idx * 2);
    if (idx)
        unpack_tiles_at(0x2DC38 + (int16_t)ROM16(0x2DC38 + idx * 2), 0x531);
    saved = vram_next;
    vram_next = 0x5E1;
    for (i = 0; i < 4; i++)
        mission_tiles[i] = unpack_tiles(0x2F9EC + (int16_t)ROM16(0x2F9EC + i * 2)) - 0x5E1;
    vram_next = saved;
    init_mission_panel();
}

/* FixedSprites (00A238): remember the list length and add the 2 sprites that stay first (piece 0x6A8
   twice; the second gets the tile word added twice, as the original). */
void FixedSprites(void)
{
    fixed_sprite_len = sprite_len;
    X = 0;
    Y = 0x130;
    ATTR = 0;
    q_hw(0x6A8);
    X = 1;
    q_hw(0x6A8);
}

/* BlankSprites (00A256): unless the list is nearly full, append 6 blank sprites (tile 0) 32 lines apart
   from y 0x78 + (anim_ticks & 7), linked from entry 2; the last ends the list. */
void BlankSprites(void)
{
    struct hw_sprite *s;
    uint16_t n, link, y;
    int i;
    if (sprite_len > (GFX_SPRITES - 8) * 8)
        return;
    n = (uint16_t)((sprite_len + 8) >> 3);
    s = (struct hw_sprite *)((uint8_t *)sprite_list + sprite_len + 8);
    sprite_list[2].size_link = (uint16_t)((sprite_list[2].size_link & 0xFF00) | (n & 0xFF));
    link = (uint16_t)((ROM16(0x6A8) & 0xFF00) | (n & 0xFF));
    y = (uint16_t)((anim_ticks & 7) + 0x78);
    for (i = 0; i < 6; i++, s++, y += 0x20) {
        link = (uint16_t)((link & 0xFF00) | (uint8_t)(link + 1));
        s->y = y;
        s->size_link = link;
        s->attr = 0;
        s->x = 1;
        sprite_src[s - sprite_list].sheet = -1;
    }
    s[-1].size_link &= 0xFF00;
    sprite_len = (uint16_t)((uint8_t *)s - ((uint8_t *)sprite_list + 8));
}

/* overlay_setup (00A2FA): the overlay's first tile (number and attributes), its tile memory and size. */
void overlay_setup(uint16_t attr, uint8_t *tiles, uint16_t bytes)
{
    line_attr = attr;
    line_tiles = A68(tiles);
    line_count = (uint16_t)((bytes >> 8) - 1);
    ram_be_region(line_tiles, line_tiles + bytes);
}

/* overlay_clear (00A312): clear the cell map, the cell -> tile pointers and the tile memory. */
void OverlayClear(void)
{
    memset(line_map, 0, 21 * 80);
    memset(line_cells, 0, sizeof line_cells);
    line_next = (uint16_t)line_tiles;
    memset(P68(line_tiles), 0, (size_t)(line_count + 1) * 256);
}

/* overlay_map (00A356): the tile of every used cell into line_map (with the overlay attributes). */
void OverlayMap(void)
{
    uint16_t base = (uint16_t)line_tiles;
    int i;
    for (i = 0; i < 840; i++)
        if (line_cells[i])
            line_map[i] |= (uint16_t)(((uint16_t)(line_cells[i] - base) >> 5) + line_attr);
}

/* overlay_upload (00A396): DMA the overlay tiles used so far to VRAM. */
void OverlayUpload(void)
{
    uint16_t words = (uint16_t)(line_next - (uint16_t)line_tiles);
    if (words)
        dma_to_tile(line_tiles, line_attr & 0x7FF, words >> 1);
}

/* overlay_cell_tile (00A722): the tile of overlay cell i, allocated on first use. */
static uint8_t *cell_tile(unsigned i)
{
    if (!line_cells[i]) {
        line_cells[i] = line_next;
        line_next += 0x20;
    }
    return ram + line_cells[i];
}

static void overlay_plot(int16_t x, int16_t y, uint32_t colour)
{
    unsigned cx = (uint16_t)x >> 3, cy = (unsigned)((y >> 3) - 1);
    uint8_t *b = cell_tile(cy * 40 + cx) + (y & 7) * 4 + ((x & 7) >> 1);
    *b |= (x & 1) ? (uint8_t)colour : (uint8_t)(colour >> 16);
}

/* overlay_line (00A3B8): a line from (x0, y0) to (x1, y1) into the overlay, drawn from its right end with
   the original's Bresenham steps, only rows 8-175. */
static void overlay_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint32_t colour)
{
    unsigned c0 = y0 < 8 ? 1 : y0 > 0xAF ? 2 : 0, c1 = y1 < 8 ? 1 : y1 > 0xAF ? 2 : 0;
    int16_t x, y, dx, dy, sy, e, n;
    if (c0 & c1)
        return;
    if (x1 >= x0) {
        x = x1;
        y = y1;
        y1 = y0;
    } else {
        x = x0;
        y = y0;
    }
    dx = (int16_t)(x0 > x1 ? x0 - x1 : x1 - x0);
    sy = y1 >= y ? 1 : -1;
    dy = (int16_t)(y1 >= y ? y1 - y : y - y1);
    if ((uint16_t)dy <= (uint16_t)dx) {
        e = (int16_t)((uint16_t)dx >> 1);
        for (n = dx; n >= 0; n--) {
            if (y >= 8 && y <= 0xAF)
                overlay_plot(x, y, colour);
            x--;
            if ((uint16_t)e < (uint16_t)dy) {
                e = (int16_t)(e - dy + dx);
                y += sy;
            } else
                e -= dy;
        }
    } else {
        e = (int16_t)((uint16_t)dy >> 1);
        for (n = dy; n >= 0; n--) {
            if (y >= 8 && y <= 0xAF)
                overlay_plot(x, y, colour);
            y += sy;
            if ((uint16_t)e < (uint16_t)dx) {
                e = (int16_t)(e - dx + dy);
                x--;
            } else
                e -= dx;
        }
    }
}

/* DrawLine (00A2D4): a line in colour into the overlay. */
void DrawLine(short x0, short y0, short x1, short y1, short colour)
{
    uint32_t c = (uint32_t)(0x8000 | (uint8_t)(colour << 4)) << 16 | (uint8_t)colour;
    overlay_line(x0, y0, x1, y1, c);
}

/* overlay_alloc_rect (00A8FA) / overlay_alloc_column (00A946): cleared tiles for the unused cells of
   w x h cells at cell index i. */
static void overlay_alloc(unsigned i, int w, int h)
{
    int r, c;
    for (r = 0; r < h; r++)
        for (c = 0; c < w; c++) {
            uint16_t *cell = &line_cells[i + r * 40 + c];
            if (*cell)
                continue;
            *cell = line_next;
            memset(ram + line_next, 0, 32);
            line_next += 0x20;
        }
}

/* overlay_glyph (00A73A): draw the glyph at ROM/RAM address glyph (rows of 8 pixels, a byte per pixel pair,
   0 = transparent) into the overlay at pixel x, y; tiles are allocated as needed. Returns the address after
   the glyph. */
uint32_t overlay_glyph(short x, short y, uint32_t glyph, short rows)
{
    overlay_glyph_data(x, y, P68(glyph), rows);
    return glyph + (uint32_t)(rows > 0 ? rows : 0) * 4;
}

/* The same for glyph data in host memory. */
void overlay_glyph_data(short x, short y, const uint8_t *g, short rows)
{
    unsigned shift, col, r0, cell;
    int left, row;

    y -= 8;
    shift = (unsigned)(x & 6) >> 1;
    col = (uint16_t)x >> 3;
    r0 = y & 7;
    cell = (unsigned)((y & ~7) / 8) * 40 + col;
    overlay_alloc(cell, shift ? 2 : 1, (int)((7 + rows + r0) >> 3));
    left = rows;
    row = (int)r0;
    while (left > 0) {
        uint8_t *a = ram + line_cells[cell] + row * 4;
        uint8_t *b = shift ? ram + line_cells[cell + 1] + row * 4 : 0;
        int k;
        for (k = 0; k < 4; k++, g++) {
            unsigned p = shift + k;
            uint8_t *d = p < 4 ? a + p : b + (p - 4);
            if (*g)
                *d = *g;
        }
        left--;
        if (++row == 8) {
            row = 0;
            cell += 40;
        }
    }
}

/* setup_panel_screen (00A982): panel screens (team, briefing, equipment, mods, research) with packed
   layout `layout`: unless coming from another panel screen (prev_screen 2-6), init_screen, the menu tiles
   (ROM 0x1C07D0), a 0x140-tile overlay in _grid, fonts 0x13, -7 and 7, tiles ROM 0x1DC5EC at 0x692, 0xF6
   tiles for panel_attr and the panel graphics ROM 0x1C10CA (gfx_tile), and reset the shown/wanted flags;
   then unpack the layout into tile_buf2 and select list entry 1. */
static void setup_panel_screen(uint32_t layout)
{
    uint8_t *end;
    uint16_t n, i;
    if ((uint8_t)(prev_screen - 2) > 4) {
        init_screen(0);
        vram_alloc(unpack_tiles_at(0x1C07D0, 2));
        overlay_setup((uint16_t)(vram_alloc(0x140) | 0xA000), (uint8_t *)grid, 0x2800);
        load_font(0x13);
        load_font(-7);
        load_font(7);
        unpack_tiles_at(0x1DC5EC, 0x692);
        panel_attr = (uint16_t)(vram_alloc(0xF6) + 0x6000);
        gfx_tile = unpack_tiles(0x1C10CA);
        body_shown |= (short)0xFF00;
        body_wanted |= (short)0xFF00;
        sel_agent_ok = 0;
        weapon_icon_shown |= (short)0xFF00;
        weapon_icon_wanted |= (short)0xFF00;
    }
    end = unpack(rom + layout + 2, ROM16(layout), (uint8_t *)tile_buf2);
    n = (uint16_t)((end - (uint8_t *)tile_buf2) >> 1);
    for (i = 0; i < n; i++)
        tile_buf2[i] = be16(tile_buf2 + i);
    plane_add_from_tile(1, 0, gfx_tile);
    gfx_layer_picture(LAYER_B, 0, host_picture(layout), gfx_tile); /* port: the plane's picture */
    list_sel = list_count = 1;
    slot_sel |= (short)0xFF00;
}

/* SetupTeamScreen (00AA60): with the portrait layout, plus the portraits (ROM 0x1DEF60) at tile 0x770. */
void SetupTeamScreen(void)
{
    setup_panel_screen(0x1C5A1A);
    unpack_tiles_at(0x1DEF60 + (int16_t)ROM16(0x1DEF60), 0x770);
    portrait_shown |= (short)0xFF00;
    portrait_wanted |= (short)0xFF00;
}

void SetupBriefScreen(void)
{
    setup_panel_screen(0x1C546A);
}

void SetupEquipScreen(void)
{
    setup_panel_screen(0x1C6370);
}

void SetupModsScreen(void)
{
    setup_panel_screen(0x1C6056);
}

void SetupResearchScreen(void)
{
    setup_panel_screen(0x1C66AA);
}

/* Unpack a packed map (word length, LZSS) into dst as native cells; returns the cell count. */
static uint16_t unpack_cells(uint32_t packed, uint16_t *dst)
{
    uint8_t *end = unpack(rom + packed + 2, ROM16(packed), (uint8_t *)dst);
    uint16_t n = (uint16_t)((end - (uint8_t *)dst) >> 1), i;
    for (i = 0; i < n; i++)
        dst[i] = be16(dst + i);
    return n;
}

/* LoadPanelGfx (00AAB8): unpack another layout into tile_buf2 with the tile offset its first cell had
   before. */
void LoadPanelGfx(uint32_t layout)
{
    uint16_t old = tile_buf2[0], d;
    int i;
    unpack_cells(layout, tile_buf2);
    d = (uint16_t)(old - tile_buf2[0]);
    for (i = 0; i < 1000; i++)
        tile_buf2[i] += d;
    gfx_layer_picture(LAYER_B, 0, host_picture(layout), gfx_tile); /* port: the plane's picture */
}

/* set_cells_palette (00AB38): n cells at p: keep bits keep, add bits. */
static uint16_t *set_cells_palette(uint16_t *p, uint16_t keep, uint16_t bits, int n)
{
    for (; n > 0; n--, p++)
        *p = (uint16_t)((*p & keep) | bits);
    return p;
}

/* set_band_palettes (00AAEA): the palette bits of tile_buf2 in bands: 0x370 cells palette 1, then 3 times
   9 cells each of palettes 0, 1, 2 (4 cells), 2, 3. */
void set_band_palettes(void)
{
    uint16_t *p = set_cells_palette(tile_buf2, 0x1FFF, 0x2000, 0x370);
    int i;
    for (i = 0; i < 3; i++) {
        p = set_cells_palette(p, 0x1FFF, 0x0000, 9);
        p = set_cells_palette(p, 0x1FFF, 0x2000, 9);
        p = set_cells_palette(p, 0x1FFF, 0x4000, 4);
        p = set_cells_palette(p, 0x1FFF, 0x4000, 9);
        p = set_cells_palette(p, 0x1FFF, 0x6000, 9);
    }
}

/* unpack_map (00AC6C): unpack the packed map into dst, adding gfx_tile to its cells. */
static void unpack_map(uint32_t packed, uint16_t *dst)
{
    uint16_t n = unpack_cells(packed, dst);
    plane_add_from_tile_at(dst, (short)(n - 1), 0, gfx_tile);
}

/* screen_menu (00AB46): menu screens with layout `layout`: unless keep_screen, init_screen, palettes (ROM
   0x1BF43A, 0x1BF45A, 0x1BF47A and a copy of the second in pal_buf with 2 colours changed), menu tiles ROM
   0x1C07D0 and ROM 0x1B8D3A (gfx_tile), 8 tiles of colour 15 (panel_attr); then fonts 0x13 (tile 0x680),
   -7 and 7, tiles ROM 0x1C06D8 (0x780), the background ROM 0x1D9AAC into tile_buf2 (palette 1 cells +
   0xA000) and the layout into tile_buf (+0xC000). */
static void screen_menu(uint32_t layout)
{
    uint16_t saved;
    int i;
    if (!keep_screen) {
        uint16_t t;
        init_screen(0);
        window_fill_0();
        pal_src[1] = 0x1BF43A;
        pal_src[2] = 0x1BF45A;
        pal_src[0] = 0x1BF47A;
        for (i = 0; i < 16; i++)
            pal_buf[i] = ROM16(0x1BF45A + i * 2);
        pal_src[3] = A68(pal_buf);
        pal_buf[8] = 0xA62;
        pal_buf[10] = 0x622;
        vram_alloc(unpack_tiles_at(0x1C07D0, 2));
        vram_next = 0xB;
        gfx_tile = unpack_tiles(0x1B8D3A);
        t = vram_alloc(8);
        panel_attr = (uint16_t)(t + 0x6000);
        for (i = 0; i < 0x80; i++)
            gfx_tile_word((uint32_t)(t << 5) + i * 2, 0xFFFF);
    }
    vram_next = (uint16_t)((panel_attr & 0x7FF) + 8);
    saved = vram_next;
    vram_next = 0x680;
    load_font(0x13);
    vram_next = 0x780;
    unpack_tiles(0x1C06D8);
    load_font(-7);
    load_font(7);
    vram_next = saved;
    unpack_map(0x1D9AAC, tile_buf2);
    plane_add_by_palette(1, 0, 0xA000);
    unpack_map(layout, tile_buf);
    plane_add_by_palette(0, 0, 0xC000);
    gfx_layer_picture(LAYER_B, 0, host_picture(0x1D9AAC), gfx_tile); /* port: the planes' pictures */
    gfx_layer_picture(LAYER_B, 1, -1, 0);
    gfx_layer_picture(LAYER_A, 0, host_picture(layout), gfx_tile);
    keep_screen = 0;
}

/* ScreenTitle (00AC8C): menu screen ROM 0x1BF49A plus the title logo tiles (ROM 0x1C01FC at 0x680). */
void ScreenTitle(void)
{
    screen_menu(0x1BF49A);
    unpack_tiles_at(0x1C01FC, 0x680);
}

/* ScreenTitle2 (00ACAE): menu screen ROM 0x1DA036 plus a picture (tiles ROM 0x1BFCBA at 0x680, map ROM
   0x1C0052) laid over both planes with priority. */
void ScreenTitle2(void)
{
    uint16_t saved, *m = (uint16_t *)objects;
    int i;
    screen_menu(0x1DA036);
    saved = gfx_tile;
    gfx_tile = 0x680;
    unpack_tiles_at(0x1BFCBA, 0x680);
    unpack_map(0x1C0052, m);
    gfx_tile = saved;
    for (i = 0; i < 1000; i++) {
        uint16_t c = m[i] & 0x9FFF;
        if (c == 0x680)
            continue;
        tile_buf2[i] = c | 0x8000;
        tile_buf[i] = 0x8000;
    }
    gfx_layer_picture(LAYER_B, 1, host_picture(0x1C0052), 0x680); /* port: the picture over the menu's */
}

/* ScreenMenu (00AD28) / ScreenMenu2 (00AD3C): menu screen ROM 0x1BF49A. */
void ScreenMenu(void)
{
    screen_menu(0x1BF49A);
}

void ScreenMenu2(void)
{
    screen_menu(0x1BF49A);
}

/* FlagSprites (00AD46): 5 columns of pieces 0x6B8 over 0x6AC, 16 pixels apart (the first 11 to the
   left), tiles from panel_attr. */
void FlagSprites(short x, short y)
{
    static int solid = -1; /* port: the 8 tiles of colour 15 at panel_attr */
    int i;
    if (solid < 0) {
        static const int16_t cells[16] = {0};
        uint8_t image[64];
        memset(image, 15, sizeof image);
        solid = gfx_sheet(image, 8, 8, cells, 8);
    }
    sprite_source(solid, panel_attr & 0x7FF);
    X = (int16_t)(x + 0x80);
    Y = (int16_t)(y + 0x80);
    ATTR = (uint16_t)(panel_attr + 0x8000);
    q_hw(0x6B8);
    Y += 0x1B;
    q_hw(0x6AC);
    Y -= 0x1B;
    X += 0xB;
    for (i = 0; i < 4; i++) {
        q_hw(0x6B8);
        Y += 0x1B;
        q_hw(0x6AC);
        Y -= 0x1B;
        X += 0x10;
    }
    sprite_source(-1, 0);
}

/* TitleSprites (00ADA2): the title logo sprites. */
void TitleSprites(void)
{
    int i;
    sprite_source(host_sheet(0x1C01FC), 0x680); /* the title logo, at 0x680 */
    ATTR = 0x8680;
    X = 8;
    Y = 0xA8;
    q(0x6C8);
    ATTR += 0xC;
    X += 0x18;
    for (i = 0; i < 2; i++) {
        q_hw(0x6D8);
        ATTR += 0x10;
        X += 0x20;
    }
    X = 0xC8;
    Y = 0xB0;
    q(0x6C4);
    ATTR += 9;
    X += 0x18;
    for (i = 0; i < 3; i++) {
        q_hw(0x6D4);
        ATTR += 0xC;
        X += 0x20;
    }
    sprite_source(-1, 0);
}

/* menu_box_row (00AE42): left tile t, n + 1 middle tiles, right tile into the plane B half (0x800 bytes
   on), priority blanks into the plane A half. */
static uint16_t *menu_box_row(uint16_t *row, uint16_t t, short n)
{
    uint16_t *p = row;
    p[0x400] = t;
    *p++ = 0x8000;
    t++;
    for (; n >= 0; n--) {
        p[0x400] = t;
        *p++ = 0x8000;
    }
    t++;
    p[0x400] = t;
    *p = 0x8000;
    return row + 40;
}

/* MenuBox (00AE06): a framed box in menu_buf (one cell up and left of tile_buf; frame tiles
   0x8780-0x8788). */
void MenuBox(short x, short y, short w, short h)
{
    uint16_t *row = (uint16_t *)((uint8_t *)menu_buf + (uint16_t)(y * 0x50) + x * 2);
    w--;
    row = menu_box_row(row, 0x8780, w);
    do
        row = menu_box_row(row, 0x8783, w);
    while (--h);
    menu_box_row(row, 0x8786, w);
}

/* ScreenIntro (00AE66): init_screen and an overlay of 0x140 tiles (attributes 0xE000) in intro_buf. */
void ScreenIntro(void)
{
    init_screen(0);
    overlay_setup((uint16_t)(vram_alloc(0x140) | 0xE000), intro_buf, 0x800);
}

/* IntroPalette (00AE90): palette line 2 = pal, colour 0x38 = 0x6AC. */
void IntroPalette(uint32_t pal)
{
    set_palette_line(2, pal);
    palette[0x38] = 0x6AC;
}

/* screen_brief (00AEC4): picture screen with palette line 2 = pal and map: init_screen, menu tiles,
   picture tiles ROM 0x1DFFA8 (gfx_tile), fonts, map into tile_buf2 (palette 0 cells + 0x4000). */
static void screen_brief(uint32_t pal, uint32_t map)
{
    init_screen(0);
    pal_src[2] = pal;
    vram_alloc(unpack_tiles_at(0x1C07D0, 2));
    gfx_tile = unpack_tiles(0x1DFFA8);
    load_font(0x13);
    unpack_tiles(0x1C06D8);
    load_font(-7);
    load_font(7);
    unpack_map(map, tile_buf2);
    plane_add_by_palette(1, 0, 0x4000);
    gfx_layer_picture(LAYER_B, 0, host_picture(map), gfx_tile); /* port: the plane's picture */
}

/* ScreenBriefA (00AEAA) / ScreenBriefB (00AEB8): the map is the first address the original loads, the
   palette (32 bytes, right after the map) the second. */
void ScreenBriefA(void)
{
    screen_brief(0x1E31AE, 0x1E2A74);
}

void ScreenBriefB(void)
{
    screen_brief(0x1E38AA, 0x1E31CE);
}

/* pick_dir_target_at (00AF4E): on a new pad direction: of the count points (x, y words) in list, stride
   bytes apart, the nearest one from `from` that lies in that direction (within about 0x14 of it). Returns
   it, else from. */
void *PickDirTargetAt(void *from, void *list, short stride, short count)
{
    static const uint8_t centre[8] = {0x6C, 0x4C, 0x2C, 0x0C, 0xEC, 0xCC, 0xAC, 0x8C};
    const uint16_t *f = from;
    uint8_t *p = list;
    void *best = from;
    uint32_t bd = 0xFFFFFFFF;
    int16_t dir;
    if (pad_lock)
        return from;
    dir = pad_dir;
    if (dir < 0)
        return from;
    pad_lock = 0xFF;
    for (; count > 0; count--, p += stride) {
        const uint16_t *c = (const uint16_t *)p;
        int ok = 0;
        int16_t dx, dy;
        uint32_t d;
        switch (dir) {
        case 0: ok = c[1] < f[1]; break;
        case 1: ok = f[0] < c[0] && c[1] < f[1]; break;
        case 2: ok = c[0] > f[0]; break;
        case 3: ok = f[0] < c[0] && c[1] > f[1]; break;
        case 4: ok = c[1] > f[1]; break;
        case 5: ok = f[0] > c[0] && c[1] > f[1]; break;
        case 6: ok = c[0] < f[0]; break;
        case 7: ok = f[0] > c[0] && c[1] < f[1]; break;
        }
        if (!ok)
            continue;
        dx = (int16_t)(c[0] - f[0]);
        dy = (int16_t)(c[1] - f[1]);
        if ((uint8_t)((uint8_t)Angle(dx, dy) - centre[dir]) >= 0x28)
            continue;
        d = (uint32_t)(dx * dx) + (uint32_t)(dy * dy);
        if (bd < d)
            continue;
        bd = d;
        best = p;
    }
    return best;
}

/* StubB1DA (00B1DA) */
void StubB1DA(void)
{
}
