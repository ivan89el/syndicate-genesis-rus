/* Native renderer: a store of 8x8 tiles, three cell layers (A, B and the window), a sprite list and a
   64-colour palette, drawn by host_frame. Cells and sprites use the game's words: a cell is tile | hflip
   0x800 | vflip 0x1000 | palette line << 13 | priority 0x8000; colours are 0BGR with 3 bits each.

   The picture is gfx_output's size. The game's screens are 320 x 224, drawn scaled by the largest whole
   factor that fits and centred. On the mission screen (gfx_mission) the layers hold the whole map and are
   drawn at their own pixel size around the original 320 x 176 view, which stays in the middle of the
   picture; the HUD (window lines 176-210: the agent panels, then the message line) is at the bottom centre,
   1.5 times its size when the picture is 480 or wider, with the scanner between the panels. */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { GFX_TILES = 0x800 };
enum { LAYER_A, LAYER_B, LAYER_W, LAYER_G };

/* Tiles. Pixel data is 4 bits a pixel, left pixel in the high nibble, 32 bytes a tile; ofs is a byte
   offset in the store (tile * 32 + row * 4 + column / 2). */
void gfx_tile_bytes(uint32_t ofs, const uint8_t *data, unsigned bytes);
void gfx_tile_word(uint32_t ofs, uint16_t w);
void gfx_tiles_clear(void);
void gfx_gap_tile_word(uint32_t ofs, uint16_t w);

/* Layers: size in cells (cells wrap around, but for the map), cells, scroll (x: pixels the layer moves
   right, y: pixels it moves up). On the mission screen LAYER_G (the gaps layer, the ground under the
   buildings, scrolled as B) is drawn over B where layer A is cut away: its cells with bit 15 set take their tile
   from the gaps tile store (gfx_gap_tile_word, as gfx_tile_word), the others from the tile store. Walls are
   drawn over it: the outline of the interior floor (gfx_shape) where it is not walkable, 4 pixels high in colours
   0x25 (top) and 0x23 (side), from the map palette's ground shades. */
void gfx_layer_size(int layer, int w, int h);
void gfx_put(int layer, int x, int y, uint16_t cell);
uint16_t gfx_get(int layer, int x, int y);
void gfx_layer_clear(int layer);
void gfx_walls_clear(void);
/* gfx_shape gives map block (col, row)'s collision shape (16 x 8 map pixels, as LAYER_G; interior floor 0x1D and
   up; cleared by gfx_walls_clear); gfx_agents_inside gives the blocks (row * 96 + col) of the agents on one. When
   most of an agent's interior area (the interior blocks joined to its block) has no layer A over it, the map
   view fades to black with the area's floor, its walls and the sprites but GFX_SURFACE ones (underground). */
void gfx_shape(int col, int row, int shape);
void gfx_agents_inside(const uint16_t *blocks, int n);
void gfx_scroll(int layer, int x, int y);
/* Per-line horizontal scroll of A and B (lines values each; NULL: whole layer). */
void gfx_line_scroll(const int16_t *a, const int16_t *b, int lines);
/* The window: from cell row `row` down the screen shows layer `src` unscrolled (row >= 28: none). */
void gfx_window(int src, int row);
/* Pictures: a w x h image of colour indices 0-63 (palette line << 4 | colour; colour 0 transparent) and the
   cell word it shows at each of its cells (w / 8 a row; tiles from 0; 0xFFFF: none). Returns its number. A
   layer shows up to 2 pictures (slots 0 and 1) from its cell 0, 0 with their tiles from `first`: a layer cell
   that is the picture's cell there is drawn from the picture, the others from the tile store. pic < 0: none;
   gfx_layer_size clears them. */
int gfx_picture(const uint8_t *pix, int w, int h, const uint16_t *cells);
void gfx_layer_picture(int layer, int slot, int pic, int first);

/* Sprites as the game lists them: y + 128, size << 8 | link, cell word, x + 128; drawn from entry 0
   along the links. On the mission screen entries from `hud` on are placed with the HUD, and the building
   (layer A) at a map sprite with GFX_XRAY or GFX_INSIDE in its size word fades to see-through. A map
   sprite with GFX_HIDDEN shows only where a building is cut away or the underground shows, one with
   GFX_SURFACE (an object above ground) not in the underground, one with GFX_INTERIOR (both: any other object
   inside, as a door) everywhere but in the underground away from its area. */
enum { GFX_SPRITES = 256, GFX_XRAY = 0x8000, GFX_INSIDE = 0x4000, GFX_HIDDEN = 0x2000, GFX_SURFACE = 0x1000,
       GFX_INTERIOR = GFX_HIDDEN | GFX_SURFACE };
struct gfx_sprite {
    uint16_t y, size_link, attr, x;
};
/* Where a sprite's picture comes from: tiles index, index + 1, ... (down its columns) of sprite sheet `sheet`
   (gfx_sheet), with the palette line, priority and flips of its cell word; sheet < 0: none (nothing drawn). */
struct gfx_sprite_src {
    int16_t sheet;
    uint16_t index;
};
void gfx_sprites(const struct gfx_sprite *list, const struct gfx_sprite_src *src, unsigned count, unsigned hud);
/* The sprite table and its entries' sources, for writing entries directly. */
struct gfx_sprite *gfx_sprite_table(void);
struct gfx_sprite_src *gfx_sprite_table_src(void);
/* Add a sprite sheet: a w x h image of colour indices (above 15: nothing) and the cell (x, y; 8 x 8 pixels)
   of each of its tiles. Returns its number. */
int gfx_sheet(const uint8_t *pix, int w, int h, const int16_t *cells, int tiles);
/* New pixels for a sheet (same size). */
void gfx_sheet_pixels(int sheet, const uint8_t *pix);

/* Palette and display. */
extern uint16_t gfx_palette[64];
void gfx_backdrop(int colour);
void gfx_shadow(int on);
void gfx_display(int on);

/* The HBlank interrupt every `lines` + 1 lines of the 224 (negative: off). */
void gfx_hint(int lines);

/* Picture size, the mission screen, and how much more than the original 320 x 176 the mission view
   shows: pixels at the left and at the right, above, and below (to the bottom of the picture). */
void gfx_output(int w, int h);
void gfx_mission(int on);
/* The mission scanner: w x h colour indices of palette line 0 (at most 96 x 96), one pixel a map tile,
   drawn 2 x 1 pixels a pixel when the picture is 640 or wider, else 1 x 1. */
void gfx_scanner(const uint8_t *pix, int w, int h);
extern int view_ex, view_above, view_below;

/* Render the frame into out (gfx_output's size, pitch pixels a row, XRGB8888); hint is called for each
   HBlank interrupt. */
void gfx_render(uint32_t *out, int pitch, void (*hint)(void));

#ifdef __cplusplus
}
#endif

#endif
