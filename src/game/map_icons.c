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

/* MissionSelectIcons (00B868): the strategy menu's 7 icons: which screens can be chosen (not the current
   one; 7 needs a squad, 2 and 7 an available mission), up/down moves strategy_sel, and the column frame,
   the current screen's icon (piece 0x6C4), the selected icon's highlight (overlay glyphs from ROM 0x2B65C)
   and the unavailable icons blanked. */
void MissionSelectIcons(void)
{
    uint16_t avail = 0xFE;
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
            s = (uint8_t)((s + step) & 7);
        while (!(avail & (1u << s)));
        strategy_sel = s;
    }
    if (!menu_focus) {
        line(2, 0x1E, 0x19, 0x1E);
        line(0x19, 0xAD, 0x19, 0x1E);
        line(0x19, 0xAD, 2, 0xAD);
        line(2, 0x1E, 2, 0xAD);
    }
    for (i = 1; i <= 7; i++, y += 0x14) {
        if (i == cur_screen)
            queue_sprite_hw(0x6C4, x, y, (uint16_t)(0x2002 + 9 * i));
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
    int i;

    init_screen(0);
    for (i = 0; i < 4; i++)
        pal_src[i] = 0x1C1F8C + i * 0x20;
    unpack_tiles_at(0x1C07D0, 2);
    vram_alloc(0x54);
    unpack_tiles_map(0x1C200C, 0x1C3F18, tile_buf2, 0);
    set_band_palettes();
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
    queue_sprite(0x6B0, x, y, 0x8052);
}

/* territory_icon (00BC46): icon n in colour c (0 or less: none): when its colour changed, expand its 1-bit
   tiles (ROM 0x1C456C) into VRAM in that colour; then its sprites at offset dx, dy. */
static void territory_icon(uint16_t n, int8_t c, int16_t dx, int16_t dy)
{
    uint32_t a = 0x1C456C + (int16_t)ROM16(0x1C456C + n * 2);
    struct spr s;
    if (c <= 0)
        return;
    if (map_icon_state[n] != (uint8_t)c) {
        uint32_t bits = 0x1C456C + (int16_t)ROM16(0x1C456C + 0x64);
        uint16_t first = ROM16(a + 6), rows = ROM16(a - 2), r;
        map_icon_state[n] = (uint8_t)c;
        bits += (uint32_t)first * 8;
        vdp_ctrl_w16(0x8F02);
        vdp_ctrl_w32(vdp_vram_write((uint16_t)((first + screen_tile_base) << 5)));
        for (r = 0; r < rows; r++) {
            uint8_t b = ROM8(bits + r);
            uint32_t v = 0;
            int k;
            for (k = 0; k < 8; k++, b <<= 1)
                v = v << 4 | ((b & 0x80) ? (uint8_t)c : 0);
            vdp_data_w32(v);
        }
    }
    s.piece = a;
    s.x = (int16_t)(spr_word(&s) + dx - 1);
    s.y = (int16_t)(spr_word(&s) + dy);
    if ((uint16_t)s.x >= 0x64)
        s.x -= 6;
    s.x += 3;
    s.y += 1;
    s.attr = screen_tile_base;
    spr_q(&s);
    s.x += spr_word(&s);
    while (s.x >= 0) {
        s.y += spr_word(&s);
        s.attr = (uint16_t)((s.attr & 0x6000) + screen_tile_base);
        spr_hw(&s);
        s.x += spr_word(&s);
    }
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
