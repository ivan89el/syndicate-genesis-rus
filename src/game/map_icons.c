/* Strategy menu icons and the world map's territory icons, from map_icons.s. */
#include "render.h"
#include "game_api.h"

extern unsigned char strategy_sel, cur_screen;
extern short map_sel;
extern char squad_size;
extern char menu_focus;
extern char can_start;
extern unsigned char pad_lock;
extern uint8_t map_icon_state[50];
extern uint16_t screen_tile_base;
extern signed char terr_colors[50];
extern char MissionAvailable(short n);

static void line(short x0, short y0, short x1, short y1)
{
    DrawLine(x0, y0, x1, y1, 8);
}

/* icon_blank_glyph (00B9D6): an 8 x 8 glyph of colour 15. */
static const uint8_t blank_glyph[32] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};

/* Port: sprites from the menu tiles (ROM 0x1C07D0 at tile 2) */
static void from_menu_tiles(void)
{
    sprite_source(host_sheet(0x1C07D0), 2);
}

/* Port: the menu button, drawn like the strategy icons (a 24 x 24 sprite, colours of palette line 1): three
   bars in a dull frame, or the raised frame when selected; a sprite sheet of its own for each. Frame rows
   6-22, columns 1-18, ' ' = inside. */
static void menu_button(int16_t x, int16_t y, int selected)
{
    static const char frames[2][17][19] = {
        {"9aaaaaaaaaaaaaaaab", "accccccccccccccccbc", "ac              ac", "ac              ac", "ac              ac",
         "ac              ac", "ac              ac", "ac              ac", "ac              ac", "ac              ac",
         "ac              ac", "ac              ac", "ac              ac", "ac              ac", "ac              ac",
         "abaaaaaaaaaaaaaa9c", "bccccccccccccccccc"},
        {"578888888888888889", "7a9999999999999999", "89              89", "89              89", "89              89",
         "89              89", "89              89", "89              89", "89              89", "89              89",
         "89              89", "89              89", "89              89", "89              89", "89              79",
         "898888888888888759", "99999999999999999a"},
    };
    static int sheets[2] = {-1, -1};
    static const int16_t cells[18] = {0, 0, 0, 1, 0, 2, 1, 0, 1, 1, 1, 2, 2, 0, 2, 1, 2, 2}; /* down the columns */
    if (sheets[selected] < 0) {
        uint8_t image[24 * 24] = {0};
        int r, c;
        for (r = 0; r < 17; r++)
            for (c = 0; c < 18; c++) {
                int ch = frames[selected][r][c], ir = r - 2, ic = c - 2;
                if (ch == ' ')
                    ch = ir < 11 && (ir & 3) && (ir & 3) != 3 && ic >= 2 && ic < 12 ? '9' : 'b';
                image[(r + 6) * 24 + c + 1] = (uint8_t)(ch <= '9' ? ch - '0' : ch - 'a' + 10);
            }
        sheets[selected] = gfx_sheet(image, 24, 24, cells, 9);
    }
    sprite_source(sheets[selected], 0);
    queue_sprite_hw(0x6C4, x, y, 0x2000);
    sprite_source(-1, 0);
}

/* MissionSelectIcons (00B868): the strategy menu's 7 icons: which screens can be chosen (not the current
   one; 7 needs a squad, 2 and 7 an available mission), up/down moves strategy_sel, and the column frame,
   the current screen's icon (piece 0x6C4), the selected icon's highlight (overlay glyphs from ROM 0x2B65C)
   and the unavailable icons blanked. Port: selection 8 is the save/load menu button in the title bar above
   the icons, after 7. */
void MissionSelectIcons(void)
{
    uint16_t avail = 0x1FE;
    char ok;
    int16_t x = 0x84, y = 0x9B;
    int i;

    if (!strategy_sel) {
        strategy_sel = cur_screen;
        if (!strategy_sel)
            strategy_sel = 1;
    }
    ok = MissionAvailable(map_sel);
    if (strategy_sel == cur_screen && (strategy_sel != 1 || ok))
        strategy_sel++;
    avail &= (uint16_t)~(1u << (cur_screen & 31));
    if (!squad_size)
        avail &= 0xFF7F;
    if (!ok)
        avail &= 0xFF7B;
    if (!menu_focus && !(avail & (1u << (strategy_sel & 31))))
        strategy_sel = 1;
    can_start = (avail & 0x80) ? 0xFF : 0;
    if (pad_dir < 0)
        pad_lock = 0;
    else if (!menu_focus && !pad_lock && !(abort_flag | btn_a | btn_b | btn_c) && (pad_dir == 0 || pad_dir == 4)) {
        int8_t step = pad_dir == 0 ? -1 : 1;
        uint8_t s = strategy_sel;
        pad_lock = 0xFF;
        do
            s = (uint8_t)((s + step + 9) % 9);
        while (!(avail & (1u << s)));
        strategy_sel = s;
    }
    if (!menu_focus) {
        line(2, 0x1E, 0x19, 0x1E);
        line(0x19, 0xAD, 0x19, 0x1E);
        line(0x19, 0xAD, 2, 0xAD);
        line(2, 0x1E, 2, 0xAD);
    }
    menu_button(x, 0x7F, strategy_sel == 8 && !menu_focus);
    for (i = 1; i <= 7; i++, y += 0x14) {
        if (i == cur_screen) {
            from_menu_tiles();
            queue_sprite_hw(0x6C4, x, y, (uint16_t)(0x2002 + 9 * i));
            sprite_source(-1, 0);
        }
        else if (i == strategy_sel) {
            if (!menu_focus) {
                uint32_t g = 0x2B65C;
                g = overlay_glyph((short)(x - 0x80), (short)(y - 0x80), g, 0x18);
                g = overlay_glyph((short)(x - 0x80 + 8), (short)(y - 0x80), g, 0x18);
                overlay_glyph((short)(x - 0x80 + 0x10), (short)(y - 0x80), g, 0x18);
            }
        } else if (!(avail & (1u << i))) {
            short by = (short)(y - 0x79);
            int k;
            for (k = 0; k < 2; k++, by += 7) {
                overlay_glyph_data(6, by, blank_glyph, 8);
                overlay_glyph_data(0xE, by, blank_glyph, 8);
            }
        }
    }
}

/* DrawIconFrame (00BA58): a frame of overlay lines top and bottom, with sides of sprites (piece 0x6A8, tile
   0xA04E) or, when x is 0xFA, of lines. */
void DrawIconFrame(short x, short y, short w, short h)
{
    w--;
    h--;
    if (x == 0xFA) {
        line(x, y, x, (short)(y + h));
        line((short)(x + w), y, (short)(x + w), (short)(y + h));
    } else {
        struct spr s;
        short n = (short)(h + 1), k;
        s.attr = 0xA04E;
        s.piece = 0x6A8;
        from_menu_tiles();
        s.x = (int16_t)(x + 0x80);
        s.y = (int16_t)(y + 0x80);
        if (n & 0x1F) {
            int16_t y0 = s.y;
            s.y = (int16_t)(s.y + n - 0x20);
            spr_hw(&s);
            s.piece -= 4;
            s.x += w;
            spr_hw(&s);
            s.piece -= 4;
            s.x -= w;
            s.y = y0;
        }
        for (k = (short)((uint16_t)n >> 5); k > 0; k--) {
            spr_hw(&s);
            s.piece -= 4;
            s.x += w;
            spr_hw(&s);
            s.piece -= 4;
            s.x -= w;
            s.y += 0x20;
        }
        sprite_source(-1, 0);
    }
    line((short)(x + 1), y, (short)(x + w - 1), y);
    line((short)(x + 1), (short)(y + h), (short)(x + w - 1), (short)(y + h));
}

/* InitMapDisplay (00BB24): the world map screen: palettes ROM 0x1C1F8C, menu tiles, the map (tiles ROM
   0x1C200C, map ROM 0x1C3F18) into tile_buf2 with band palettes, font 0x13, VRAM for the territory icons
   (ROM 0x1C456C, screen_tile_base), icon colours reset, an overlay of 0xC8 tiles in _grid. */
void InitMapDisplay(void)
{
    extern short grid[];
    uint32_t a;
    uint16_t first;
    int i;

    init_screen(0);
    for (i = 0; i < 4; i++)
        pal_src[i] = 0x1C1F8C + i * 0x20;
    unpack_tiles_at(0x1C07D0, 2);
    vram_alloc(0x54);
    first = unpack_tiles_map(0x1C200C, 0x1C3F18, tile_buf2, 0);
    set_band_palettes();
    gfx_layer_picture(LAYER_B, 0, host_picture(0x1C3F18), first); /* port: the plane's picture */
    load_font(0x13);
    a = 0x1C456C + (int16_t)ROM16(0x1C456C + 0x62);
    screen_tile_base = vram_alloc((uint16_t)((ROM16(a - 2) >> 3) + ROM16(a + 6)));
    for (i = 0; i < 50; i++)
        map_icon_state[i] = 0x31;
    overlay_setup((uint16_t)(vram_alloc(0xC8) | 0xA000), (uint8_t *)grid, 0x2800);
}

/* QueueSprite (00BBCA): the map cursor (piece 0x6B0, tile 0x8052). */
void QueueSprite(short x, short y)
{
    from_menu_tiles();
    queue_sprite(0x6B0, x, y, 0x8052);
    sprite_source(-1, 0);
}

/* territory_icon (00BC46): icon n in colour c (0 or less: none): its sprites at offset dx, dy. The original
   expanded its 1-bit tiles (ROM 0x1C456C) into VRAM in that colour when the colour changed; the port draws
   them from the 1-bit sprite sheet in colour c. */
static void territory_icon(uint16_t n, int8_t c, int16_t dx, int16_t dy)
{
    uint32_t a = 0x1C456C + (int16_t)ROM16(0x1C456C + n * 2);
    struct spr s;
    if (c <= 0)
        return;
    map_icon_state[n] = (uint8_t)c;
    s.piece = a;
    s.x = (int16_t)(spr_word(&s) + dx - 1);
    s.y = (int16_t)(spr_word(&s) + dy);
    if ((uint16_t)s.x >= 0x64)
        s.x -= 6;
    s.x += 3;
    s.y += 1;
    s.attr = screen_tile_base;
    sprite_source(host_sheet_ink(0x1C4892, c), screen_tile_base);
    spr_q(&s);
    s.x += spr_word(&s);
    while (s.x >= 0) {
        s.y += spr_word(&s);
        s.attr = (uint16_t)((s.attr & 0x6000) + screen_tile_base);
        spr_hw(&s);
        s.x += spr_word(&s);
    }
    sprite_source(-1, 0);
}

/* UploadMapIcons (00BBDC): every territory's icon in its colour from terr_colors (a negative colour is
   stored positive and the icon skipped this time). */
void UploadMapIcons(void)
{
    int i;
    for (i = 0; i < 50; i++) {
        int8_t c = terr_colors[i];
        if (c < 0) {
            terr_colors[i] = (signed char)-c;
            c = 0;
        }
        territory_icon((uint16_t)i, c, 0, 0);
    }
}

/* UploadTerritoryIcon (00BC0A): icon of territory n at its map position. */
void UploadTerritoryIcon(short n)
{
    struct terr_info *t = &terr_map[n];
    int8_t c = terr_colors[t->country];
    if (c < 0)
        c = (int8_t)-c;
    territory_icon(t->country, c, (int16_t)(0x11B - t->x), (int16_t)(0x8E - t->y));
}
