// Native renderer: tile store, layers, sprites, palette; composed a line at a time with the game's
// priority and shadow/highlight rules (on the 320 x 224 screens also its sprite masking).
#include "gfx.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

static uint8_t tiles[GFX_TILES][64];
// tiles written since the map images were last brought up to date (gap: of the gaps tile store)
static bool tile_dirty[GFX_TILES], gap_dirty[GFX_TILES], tiles_changed;

struct Picture {
    std::vector<uint8_t> pix;
    int w, h;
    std::vector<uint16_t> cells;
};
static std::vector<Picture> pictures;

struct Layer {
    int w = 64, h = 64;
    std::vector<uint16_t> cells = std::vector<uint16_t>(64 * 64);
    int hs = 0, vs = 0;
    struct {
        int pic = -1, first = 0;
    } pics[2];
    // the mission map layers (A, B, the gaps layer) as images: their cells' pixels (as tile_pixel gives them),
    // the cells to repaint
    std::vector<uint8_t> img, stale;
    bool any_stale = false;
};
static Layer layers[4];
static const int16_t *line_hs[2];
static int line_count;
static int win_src = LAYER_W, win_row = 28;

static gfx_sprite sat[GFX_SPRITES];
static gfx_sprite_src sat_src[GFX_SPRITES];

// Sprite sheets: an indexed image (colour indices 0-15, others empty) and the cell of each of its tiles.
struct Sheet {
    std::vector<uint8_t> pix;
    int w;
    std::vector<int16_t> cells;
};
static std::vector<Sheet> sheets;
static unsigned hud_first = GFX_SPRITES;
uint16_t gfx_palette[64];
static int backdrop;
static bool shadow, display, mission;
static int hint_lines = -1;
static int out_w = 320, out_h = 224;
int view_ex, view_above, view_below = 48;

void gfx_tile_word(uint32_t ofs, uint16_t w) {
    uint8_t *p = &tiles[(ofs >> 5) & (GFX_TILES - 1)][(ofs & 31) * 2 & ~3];
    for (int i = 0; i < 4; i++) p[i] = (w >> (12 - i * 4)) & 0xF;
    tile_dirty[(ofs >> 5) & (GFX_TILES - 1)] = tiles_changed = true;
}

static uint8_t gap_tiles[GFX_TILES][64];

void gfx_gap_tile_word(uint32_t ofs, uint16_t w) {
    uint8_t *p = &gap_tiles[(ofs >> 5) & (GFX_TILES - 1)][(ofs & 31) * 2 & ~3];
    for (int i = 0; i < 4; i++) p[i] = (w >> (12 - i * 4)) & 0xF;
    gap_dirty[(ofs >> 5) & (GFX_TILES - 1)] = tiles_changed = true;
}

void gfx_tile_bytes(uint32_t ofs, const uint8_t *data, unsigned bytes) {
    for (unsigned i = 0; i < bytes; i++, ofs++) {
        uint8_t *p = &tiles[(ofs >> 5) & (GFX_TILES - 1)][(ofs & 31) * 2];
        p[0] = data[i] >> 4;
        p[1] = data[i] & 0xF;
        tile_dirty[(ofs >> 5) & (GFX_TILES - 1)] = tiles_changed = true;
    }
}

void gfx_tiles_clear() {
    std::memset(tiles, 0, sizeof tiles);
    std::fill(std::begin(tile_dirty), std::end(tile_dirty), true);
    tiles_changed = true;
}

void gfx_layer_size(int l, int w, int h) {
    layers[l].w = w;
    layers[l].h = h;
    layers[l].cells.assign(size_t(w * h), 0);
    for (auto &p : layers[l].pics) p.pic = -1;
    layers[l].img.assign(mission && l != LAYER_W ? size_t(w * h * 64) : 0, 0);
    layers[l].stale.assign(layers[l].img.empty() ? 0 : size_t(w * h), 1);
    layers[l].any_stale = !layers[l].img.empty();
}

int gfx_picture(const uint8_t *pix, int w, int h, const uint16_t *cells) {
    pictures.push_back({std::vector<uint8_t>(pix, pix + w * h), w, h, std::vector<uint16_t>(cells, cells + w / 8 * (h / 8))});
    return int(pictures.size() - 1);
}

void gfx_layer_picture(int l, int slot, int pic, int first) {
    layers[l].pics[slot].pic = pic;
    layers[l].pics[slot].first = first;
}

void gfx_put(int l, int x, int y, uint16_t cell) {
    Layer &L = layers[l];
    size_t i = size_t(((y % L.h + L.h) % L.h) * L.w + (x % L.w + L.w) % L.w);
    L.cells[i] = cell;
    if (!L.img.empty()) L.stale[i] = L.any_stale = true;
}

uint16_t gfx_get(int l, int x, int y) {
    const Layer &L = layers[l];
    return L.cells[size_t(((y % L.h + L.h) % L.h) * L.w + (x % L.w + L.w) % L.w)];
}

void gfx_layer_clear(int l) {
    Layer &L = layers[l];
    std::fill(L.cells.begin(), L.cells.end(), 0);
    std::fill(L.stale.begin(), L.stale.end(), 1);
    L.any_stale = !L.img.empty();
}

void gfx_scroll(int l, int x, int y) {
    layers[l].hs = x;
    layers[l].vs = y;
}

void gfx_line_scroll(const int16_t *a, const int16_t *b, int lines) {
    line_hs[0] = a;
    line_hs[1] = b;
    line_count = lines;
}

void gfx_window(int src, int row) {
    win_src = src;
    win_row = row;
}

void gfx_sprites(const gfx_sprite *list, const gfx_sprite_src *src, unsigned count, unsigned hud) {
    count = std::min<unsigned>(count, GFX_SPRITES);
    std::memcpy(sat, list, count * sizeof *list);
    std::memcpy(sat_src, src, count * sizeof *src);
    hud_first = hud;
}

gfx_sprite *gfx_sprite_table() { return sat; }

gfx_sprite_src *gfx_sprite_table_src() { return sat_src; }

int gfx_sheet(const uint8_t *pix, int w, int h, const int16_t *cells, int tiles) {
    sheets.push_back({std::vector<uint8_t>(pix, pix + w * h), w, std::vector<int16_t>(cells, cells + tiles * 2)});
    return int(sheets.size() - 1);
}

void gfx_sheet_pixels(int sheet, const uint8_t *pix) {
    Sheet &s = sheets[size_t(sheet)];
    std::copy(pix, pix + s.pix.size(), s.pix.begin());
}

void gfx_backdrop(int c) { backdrop = c & 0x3F; }
void gfx_shadow(int on) { shadow = on; }
void gfx_display(int on) { display = on; }
void gfx_hint(int lines) { hint_lines = lines; }

static uint8_t scan[96 * 96];
static int scan_w, scan_h;

// a new mission's scanner starts black (not the previous mission's) until the game draws it
void gfx_mission(int on) {
    mission = on;
    if (on) std::memset(scan, 15, sizeof scan);
}

void gfx_scanner(const uint8_t *pix, int w, int h) {
    scan_w = w;
    scan_h = h;
    std::memcpy(scan, pix, size_t(w * h));
}

void gfx_output(int w, int h) {
    out_w = std::max(w, 320);
    out_h = std::max(h, 224);
    view_ex = (out_w - 320) / 2;
    view_above = (out_h - 224) / 2;
    view_below = out_h - view_above - 176;
}

// ---- composing ----

static uint32_t rgb[3][8]; // normal, shadow, highlight levels

static void init_levels() {
    static const uint8_t lv[8] = {0, 52, 87, 116, 144, 172, 206, 255};
    static const uint8_t sh[8] = {0, 29, 52, 70, 87, 101, 116, 130};
    static const uint8_t hl[8] = {130, 144, 158, 172, 187, 206, 228, 255};
    for (int i = 0; i < 8; i++) {
        rgb[0][i] = lv[i];
        rgb[1][i] = sh[i];
        rgb[2][i] = hl[i];
    }
}

static uint32_t colour(unsigned idx, int mode) {
    uint16_t c = gfx_palette[idx & 0x3F];
    uint32_t r = rgb[mode][(c >> 1) & 7], g = rgb[mode][(c >> 5) & 7], b = rgb[mode][(c >> 9) & 7];
    return 0xFF000000u | r << 16 | g << 8 | b;
}

// pixel: bits 0-5 colour, bit 6 priority; 0 in the colour bits = transparent
static inline uint8_t tile_pixel(uint16_t cell, unsigned px, unsigned py, const uint8_t (*store)[64] = tiles) {
    if (cell & 0x0800) px = 7 - px;
    if (cell & 0x1000) py = 7 - py;
    unsigned c = store[cell & 0x7FF][py * 8 + px];
    if (!c) return 0;
    return uint8_t(c | ((cell >> 9) & 0x30) | ((cell >> 9) & 0x40));
}

// Pixel (px, py) of tile k of sprite i (from its first tile, down its columns), with its palette and priority;
// nothing without a sheet (the masking and blank sprites).
static uint8_t sprite_pixel(unsigned i, unsigned k, unsigned px, unsigned py) {
    const gfx_sprite &s = sat[i];
    const gfx_sprite_src &src = sat_src[i];
    if (src.sheet < 0) return 0;
    const Sheet &sh = sheets[size_t(src.sheet)];
    size_t t = size_t(src.index + k) * 2;
    if (t + 1 >= sh.cells.size()) return 0;
    unsigned c = sh.pix[size_t((sh.cells[t + 1] * 8 + int(py)) * sh.w + sh.cells[t] * 8 + int(px))];
    if (!c || c > 15) return 0;
    return uint8_t(c | ((s.attr >> 9) & 0x30) | ((s.attr >> 9) & 0x40));
}

// Pixel (px, py) of layer L's cell (cx, cy): from a picture of the layer whose cell it is there, else from
// its tile.
static inline uint8_t cell_pixel(const Layer &L, int cx, int cy, unsigned px, unsigned py) {
    uint16_t cell = L.cells[size_t(cy * L.w + cx)];
    for (auto &a : L.pics) {
        if (a.pic < 0) continue;
        const Picture &P = pictures[size_t(a.pic)];
        int cw = P.w / 8;
        if (cx >= cw || cy >= P.h / 8) continue;
        uint16_t e = P.cells[size_t(cy * cw + cx)];
        if (e == 0xFFFF || uint16_t(e + a.first) != cell) continue;
        unsigned c = P.pix[size_t((cy * 8 + int(py)) * P.w + cx * 8 + int(px))];
        return c & 0xF ? uint8_t((c & 0x3F) | ((cell >> 9) & 0x40)) : 0;
    }
    return tile_pixel(cell, px, py);
}

// One line of a layer on the screen, sw pixels wide (the 320 in the middle).
static void render_layer(uint8_t *line, int y, int l, int sw) {
    const Layer &L = layers[l];
    int hs = line_hs[l] && y < line_count ? line_hs[l][y] : L.hs;
    int pw = L.w * 8, ph = L.h * 8, ex = (sw - 320) / 2;
    int py = ((y + L.vs) % ph + ph) % ph;
    for (int x = 0; x < sw; x++) {
        int px = ((x - ex - hs) % pw + pw) % pw;
        line[x] = cell_pixel(L, px >> 3, py >> 3, px & 7, py & 7);
    }
}

// Pixels x0 to x1 of window line y.
static void render_window(uint8_t *line, int y, int x0, int x1) {
    const Layer &L = layers[win_src];
    for (int x = x0; x < x1; x++) line[x - x0] = cell_pixel(L, (x >> 3) % L.w, (y >> 3) % L.h, x & 7, y & 7);
}

// One line of the sprites on the screen, sw pixels wide (the 320 in the middle): link order, a sprite at x 0
// masks the ones after it.
static void render_sprites(uint8_t *line, int y, int sw) {
    unsigned n = 0, link = 0;
    bool seen_nonzero = false, masked = false;
    int ex = (sw - 320) / 2;
    std::memset(line, 0, size_t(sw));
    do {
        const gfx_sprite &s = sat[link];
        int sy = int(s.y & 0x1FF) - 128;
        unsigned size = s.size_link >> 8;
        link = s.size_link & 0x7F;
        int sx = int(s.x & 0x1FF) - 128;
        unsigned cw = ((size >> 2) & 3) + 1, ch = (size & 3) + 1;
        if (y >= sy && y < sy + int(ch * 8)) {
            if (sx == -128) {
                if (seen_nonzero) masked = true;
            } else
                seen_nonzero = true;
            int row = y - sy;
            if (s.attr & 0x1000) row = int(ch * 8) - 1 - row;
            for (unsigned c = 0; c < cw * 8; c++) {
                if (masked) continue;
                int x = sx + int(c) + ex;
                if (x < 0 || x >= sw) continue;
                unsigned col = (s.attr & 0x0800) ? cw * 8 - 1 - c : c;
                uint8_t p = sprite_pixel(&s - sat, (col >> 3) * ch + unsigned(row >> 3), col & 7, unsigned(row) & 7);
                if (p && !(line[x] & 0x3F)) line[x] = p;
            }
        }
    } while (link && ++n < 80);
}

// Layers A (or the window), B and the sprites of a line to colours.
static void compose(uint32_t *o, const uint8_t *a, const uint8_t *b, const uint8_t *s, int n) {
    for (int x = 0; x < n; x++) {
        uint8_t pa = a[x], pb = b[x], ps = s[x];
        unsigned c = unsigned(backdrop);
        if (pb & 0x3F) c = pb;
        if ((pa & 0x3F) && ((pa & 0x40) || !(c & 0x40))) c = pa;
        bool spr = false;
        if ((ps & 0x3F) && ((ps & 0x40) || !(c & 0x40))) {
            c = ps;
            spr = true;
        }
        int mode = 0;
        if (shadow) {
            bool hi = ((pa | pb) & 0x40) != 0;
            mode = hi ? 0 : 1;
            if (spr && (ps & 0x3F) == 0x3E) { // highlight operator
                c = (pa & 0x3F) && ((pa & 0x40) || !(pb & 0x40)) ? pa : (pb & 0x3F) ? pb : unsigned(backdrop);
                mode = mode == 1 ? 0 : 2;
            } else if (spr && (ps & 0x3F) == 0x3F) { // shadow operator
                c = (pa & 0x3F) && ((pa & 0x40) || !(pb & 0x40)) ? pa : (pb & 0x3F) ? pb : unsigned(backdrop);
                mode = 1;
            } else if (spr && (ps & 0x40))
                mode = 0;
            else if (spr && (ps & 0x0F) == 0x0E)
                mode = 0;
        }
        o[x] = colour(c, mode);
    }
}

// The 224-line screen, sw pixels wide (the 320 in the middle).
static void render_screen(uint32_t *out, int sw) {
    std::vector<uint8_t> a(static_cast<size_t>(sw)), b(a), s(a);
    for (int y = 0; y < 224; y++) {
        uint32_t *o = out + y * sw;
        if (!display) {
            for (int x = 0; x < sw; x++) o[x] = colour(unsigned(backdrop), 0);
            continue;
        }
        render_layer(b.data(), y, LAYER_B, sw);
        if (y >= win_row * 8)
            render_window(a.data() + (sw - 320) / 2, y, 0, 320);
        else
            render_layer(a.data(), y, LAYER_A, sw);
        render_sprites(s.data(), y, sw);
        compose(o, a.data(), b.data(), s.data(), sw);
    }
}

// Repaint a map layer's image where its cells or their tiles changed (gaps: the gaps layer, whose cells with
// bit 15 take their tile from the gaps tile store and whose cell 0 is nothing).
static void refresh(Layer &L, bool gaps) {
    if (L.img.empty() || (!L.any_stale && !tiles_changed)) return;
    int w = L.w * 8;
    for (size_t i = 0; i < L.cells.size(); i++) {
        uint16_t cell = L.cells[i];
        bool gap = gaps && (cell & 0x8000);
        if (!L.stale[i] && !(gap ? gap_dirty : tile_dirty)[cell & 0x7FF]) continue;
        L.stale[i] = 0;
        uint8_t *o = &L.img[size_t(int(i) / L.w * 8 * w + int(i) % L.w * 8)];
        for (unsigned y = 0; y < 8; y++)
            for (unsigned x = 0; x < 8; x++)
                o[y * unsigned(w) + x] = gaps && !cell ? 0 : gap ? tile_pixel(cell & 0x7FFF, x, y, gap_tiles) : tile_pixel(cell, x, y);
    }
    L.any_stale = false;
}

// One line Y of a map layer: the original view's pixel (X - view_ex, Y - view_above), nothing outside
// the map.
static void map_line(uint8_t *line, int Y, int l) {
    const Layer &L = layers[l];
    int py = Y - view_above + L.vs;
    std::memset(line, 0, size_t(out_w));
    if (py < 0 || py >= L.h * 8) return;
    const uint8_t *row = &L.img[size_t(py * L.w * 8)];
    for (int X = 0; X < out_w; X++) {
        int px = X - view_ex - L.hs;
        if (px >= 0 && px < L.w * 8) line[X] = row[px];
    }
}

// The walls over layer P (the outline of all the interior floor, as below), remade when stale.
static std::vector<uint8_t> walls;
static int walls_w, walls_h;
static bool walls_stale;

// The blocks' shapes (interior 0x1D and up), 16 x 8 map pixels each, and the agents' (row * 96 + col).
static std::vector<uint8_t> shapes;
static std::vector<uint16_t> inside;
static std::vector<uint8_t> ug_area; // the underground area's blocks (kept while fading back)

void gfx_walls_clear() {
    walls_w = layers[LAYER_G].w * 8;
    walls_h = layers[LAYER_G].h * 8;
    shapes.assign(96 * 96, 0);
    inside.clear();
    walls_stale = true;
}

void gfx_shape(int col, int row, int shape) { shapes[size_t(row * 96 + col)] = uint8_t(shape); }

void gfx_agents_inside(const uint16_t *blocks, int n) { inside.assign(blocks, blocks + n); }

// Whether map pixel (x, y) is walkable, as CanStandAt (move.c) at the same place in its block.
static bool stand(int x, int y) {
    static const signed char kinds[42] = {
        1, 2, 0, 3, 4, 5, 2, 0, 3, 4, 5, 1, 1, 1, 1, 1, 1, 2, 0, 3, 4,
        5, 1, 1, 1, 1, 6, 7, 8, 1, 2, 3, 4, 5, 1, 1, 1, 1, 2, 3, 4, 5,
    };
    int sh = shapes[size_t((y >> 3) * 96 + (x >> 4))];
    uint8_t lx = uint8_t((x & 15) * 16 + 8), ly = uint8_t((y & 7) * 32 + 16);
    switch (sh < 42 ? kinds[sh] : 1) {
    case 1: return true;
    case 0: return false;
    case 2: return ly >= lx;
    case 3: return uint8_t(~ly) <= lx;
    case 4: return uint8_t(~ly) >= lx;
    case 5: return ly <= lx;
    case 6: if (uint8_t(lx - 0x50) >= 0xA0) return true; break;
    case 7: if (lx <= 0x90) return true; break;
    case 8: if (lx >= 0x70) return true; break;
    }
    return uint8_t(ly - 0x30) >= 0xC0;
}

// The map pixels of the interior blocks in `area`: 1 floor, their walkable pixels; 2 wall, the floor's outline
// (the pixels within |dx| + 2|dy| <= 16 of it, so it runs along the 16 x 8 block diagonals and meets in sharp
// corners) on pixels that are not walkable (so doorways and other ways in stay open).
static void outline(const std::vector<uint8_t> &area, std::vector<uint8_t> &pix) {
    pix.assign(size_t(walls_w * walls_h), 0);
    for (int y = 0; y < walls_h; y++)
        for (int x = 0; x < walls_w; x++)
            if (area[size_t((y >> 3) * 96 + (x >> 4))]) pix[size_t(y * walls_w + x)] = stand(x, y);
    // h: the distance across to the nearest floor pixel in the line (up to 17)
    std::vector<uint8_t> h(pix.size(), 17);
    for (int y = 0; y < walls_h; y++) {
        uint8_t *row = &h[size_t(y * walls_w)];
        for (int x = 0, d = 17; x < walls_w; x++) row[x] = uint8_t(d = pix[size_t(y * walls_w + x)] == 1 ? 0 : std::min(d + 1, 17));
        for (int x = walls_w - 1, d = 17; x >= 0; x--) row[x] = uint8_t(std::min<int>(row[x], d = row[x] ? std::min(d + 1, 17) : 0));
    }
    for (int y = 0; y < walls_h; y++)
        for (int x = 0; x < walls_w; x++)
            for (int dy = std::max(0, y - 8); dy <= std::min(walls_h - 1, y + 8) && !pix[size_t(y * walls_w + x)]; dy++)
                if (h[size_t(dy * walls_w + x)] <= 16 - 2 * std::abs(dy - y) && !stand(x, y)) pix[size_t(y * walls_w + x)] = 2;
}

// Map pixel (x, y) on a wall of pix raised 4 pixels: 1 top, 2 side, 0 none.
static int wall_at(const std::vector<uint8_t> &pix, int x, int y) {
    for (int k = 4; k >= 0; k--)
        if (y + k < walls_h && pix[size_t((y + k) * walls_w + x)] == 2) return k == 4 ? 1 : 2;
    return 0;
}

// Layer G over line Y of layer B (scrolled as B).
static void gaps_line(uint8_t *line, int Y) {
    const Layer &G = layers[LAYER_G], &B = layers[LAYER_B];
    int py = Y - view_above + B.vs;
    if (py < 0 || py >= G.h * 8) return;
    const uint8_t *row = &G.img[size_t(py * G.w * 8)];
    for (int X = 0; X < out_w; X++) {
        int px = X - view_ex - B.hs;
        if (px >= 0 && px < G.w * 8 && (row[px] & 0x3F)) line[X] = row[px];
    }
}

// A sprite coordinate on the original screen: the game sets bit 15 in some (the VDP only takes 9 bits);
// the picture needs more than 9, so 15 bits signed.
static int coord(uint16_t v) { return ((v & 0x7FFF) ^ 0x4000) - 0x4000 - 128; }

// One line Y of the mission sprites in link order, x0, y0 from their original screen place: the HUD's (from
// hud_first) or the map's; the masking and blank sprites (x 0 or 1, tile 0: off the original screen) are
// left out, the GFX_HIDDEN ones unless `hidden`; `underground`: the GFX_SURFACE ones too, and the GFX_HIDDEN and
// GFX_INTERIOR ones but those over ug_area (a block of the 4 rows from the sprite's bottom down, a column to each side).
static void sprite_line(uint8_t *line, int width, int Y, bool hud, int x0, int y0, bool hidden = false, bool underground = false) {
    std::memset(line, 0, size_t(width));
    unsigned link = 0, n = 0;
    do {
        unsigned i = link;
        const gfx_sprite &s = sat[i];
        link = s.size_link & 0xFF;
        unsigned tag = s.size_link & GFX_INTERIOR;
        if ((s.x <= 1 && !s.attr) || (i >= hud_first) != hud || (tag == GFX_HIDDEN && !hidden) ||
            (tag == GFX_SURFACE && underground)) continue;
        int sx = coord(s.x) + x0, sy = coord(s.y) + y0;
        unsigned size = s.size_link >> 8, cw = ((size >> 2) & 3) + 1, ch = (size & 3) + 1;
        if (underground && (tag == GFX_HIDDEN || tag == GFX_INTERIOR)) {
            int bx = (coord(s.x) - layers[LAYER_B].hs + int(cw) * 4) >> 4, by = (coord(s.y) + layers[LAYER_B].vs + int(ch) * 8) >> 3;
            bool over = false;
            for (int j = by; j < by + 4; j++)
                for (int i = bx - 1; i <= bx + 1; i++)
                    over |= i >= 0 && j >= 0 && i < 96 && j < 96 && ug_area.size() == 96 * 96 && ug_area[size_t(j * 96 + i)];
            if (!over) continue;
        }
        if (Y < sy || Y >= sy + int(ch * 8)) continue;
        int row = Y - sy;
        if (s.attr & 0x1000) row = int(ch * 8) - 1 - row;
        for (unsigned c = 0; c < cw * 8; c++) {
            int X = sx + int(c);
            if (X < 0 || X >= width) continue;
            unsigned col = (s.attr & 0x0800) ? cw * 8 - 1 - c : c;
            uint8_t p = sprite_pixel(i, (col >> 3) * ch + unsigned(row >> 3), col & 7, unsigned(row) & 7);
            if (p && !(line[X] & 0x3F)) line[X] = p;
        }
    } while (link && link < GFX_SPRITES && ++n < GFX_SPRITES);
}

// The mission screen at the picture's size. The HUD is scaled by k2 / 2 from its original 320 x 35 (lines
// 176 to 210: the message line's glyphs have 3 blank lines above, 3 more below); on the panel lines and
// above (the HUD sprites) the scanner (sk x 1 pixels a map tile) replaces columns 144-175 and the panels
// move to its sides; it rises above the panels when taller. The message line's black spans the panels.
static void render_mission(uint32_t *out, int pitch) {
    refresh(layers[LAYER_A], false);
    refresh(layers[LAYER_B], false);
    refresh(layers[LAYER_G], true);
    std::fill(std::begin(tile_dirty), std::end(tile_dirty), false);
    std::fill(std::begin(gap_dirty), std::end(gap_dirty), false);
    tiles_changed = false;
    std::vector<uint8_t> a(static_cast<size_t>(out_w)), b(a), s(a);
    uint8_t w[320], hs[320];
    int k2 = out_w >= 480 ? 3 : 2, sk = out_w >= 640 ? 2 : 1, pw = 144 * k2 / 2, sw = scan_w * sk;
    int hud_w = 2 * pw + sw, hud_x = (out_w - hud_w) / 2, msg_x = (out_w - 320 * k2 / 2) / 2;
    int top = out_h - (35 * k2 + 1) / 2, scan_x = hud_x + pw, scan_y = top + 24 * k2 / 2 - scan_h;
    // the original HUD column at picture column X on HUD line oy, -1 for none
    auto column = [&](int X, int oy) {
        int r = X - (oy < 200 ? hud_x : msg_x);
        if (r < 0) return -1;
        if (oy < 200 && r >= pw) {
            r -= sw;
            if (r < pw) return -1;
            r += 32 * k2 / 2;
        }
        return r * 2 / k2 < 320 ? r * 2 / k2 : -1;
    };
    // the layer A cells cut away, where the gaps layer shows: the building (the layer A cells joined to the one
    // at an agent) of the agents inside or behind one (GFX_XRAY or GFX_INSIDE)
    const Layer &A = layers[LAYER_A];
    std::vector<uint8_t> cut(size_t(A.w * A.h));
    std::vector<int> todo;
    unsigned link = 0, n = 0;
    do {
        const gfx_sprite &sp = sat[link];
        if (link < hud_first && (sp.size_link & (GFX_XRAY | GFX_INSIDE))) {
            unsigned size = sp.size_link >> 8;
            int x = coord(sp.x) + view_ex + int(((size >> 2) & 3) + 1) * 4;
            int y = coord(sp.y) + view_above + int((size & 3) + 1) * 4;
            int cx = (x - view_ex - A.hs) >> 3, cy = (y - view_above + A.vs) >> 3;
            for (int r = 0; r <= 2 && todo.empty(); r++)
                for (int j = cy - r; j <= cy + r && todo.empty(); j++)
                    for (int i = cx - r; i <= cx + r && todo.empty(); i++)
                        if (i >= 0 && j >= 0 && i < A.w && j < A.h && A.cells[size_t(j * A.w + i)]) todo.push_back(j * A.w + i);
            while (!todo.empty()) {
                int i = todo.back();
                todo.pop_back();
                if (cut[size_t(i)]) continue;
                cut[size_t(i)] = 1;
                int ci = i % A.w, cj = i / A.w;
                if (ci > 0 && A.cells[size_t(i - 1)]) todo.push_back(i - 1);
                if (ci < A.w - 1 && A.cells[size_t(i + 1)]) todo.push_back(i + 1);
                if (cj > 0 && A.cells[size_t(i - A.w)]) todo.push_back(i - A.w);
                if (cj < A.h - 1 && A.cells[size_t(i + A.w)]) todo.push_back(i + A.w);
            }
        }
        link = sp.size_link & 0xFF;
    } while (link && ++n < GFX_SPRITES);
    // the cut-away cells fade to 0.2 opacity (over the gaps layer) and back in 0.3 s (18 frames)
    static std::vector<float> fade;
    const float step = 1.f / 18;
    if (fade.size() != cut.size()) fade.assign(cut.size(), 0.f);
    for (size_t i = 0; i < cut.size(); i++) fade[i] = std::clamp(fade[i] + (cut[i] ? step : -step), 0.f, 1.f);
    // underground: an agent's interior area (the interior blocks joined to its block) mostly without layer A
    // over it, or with many such blocks (map 50: its tunnels and the buildings over them are one area); the map
    // view fades (as the cut-away) to the area's floor, its walls and the sprites
    auto open = [&](int i) { return !A.cells[size_t(i / 96 * A.w + i % 96 * 2)] && !A.cells[size_t(i / 96 * A.w + i % 96 * 2 + 1)]; };
    std::vector<uint8_t> area(shapes.size()), ug(shapes.size());
    bool underground = false;
    for (int i : inside) {
        if (area[size_t(i)] || shapes[size_t(i)] < 0x1D) continue;
        std::vector<int> blocks;
        int opened = 0;
        todo.push_back(i);
        while (!todo.empty()) {
            int j = todo.back();
            todo.pop_back();
            if (area[size_t(j)] || shapes[size_t(j)] < 0x1D) continue;
            area[size_t(j)] = 1;
            blocks.push_back(j);
            opened += open(j);
            if (j % 96 > 0) todo.push_back(j - 1);
            if (j % 96 < 95) todo.push_back(j + 1);
            if (j >= 96) todo.push_back(j - 96);
            if (j < 96 * 95) todo.push_back(j + 96);
        }
        if (2 * opened > int(blocks.size()) || opened >= 256) {
            underground = true;
            for (int j : blocks) ug[size_t(j)] = 1;
        }
    }
    static float ug_fade;
    if (underground || ug_area.size() != ug.size()) ug_area = ug;
    ug_fade = std::clamp(ug_fade + (underground ? step : -step), 0.f, 1.f);
    if (walls_stale) {
        std::vector<uint8_t> all(shapes.size());
        for (size_t i = 0; i < all.size(); i++) all[i] = shapes[i] >= 0x1D;
        outline(all, walls);
        walls_stale = false;
    }
    // the area's floor and walls, remade when the area changes
    static std::vector<uint8_t> ug_pix, ug_pix_area;
    if (ug_pix_area != ug_area || ug_pix.size() != walls.size()) {
        ug_pix_area = ug_area;
        outline(ug_area, ug_pix);
    }
    std::vector<uint8_t> u(a), g(a), gb(a), wall(a), su(a);
    const Layer &B = layers[LAYER_B];
    std::vector<float> fa(a.size()), fu(a.size());
    std::vector<uint32_t> under(a.size());
    for (int Y = 0; Y < out_h; Y++) {
        int d = Y - top, oy = 176 + (d >= 0 ? d * 2 / k2 : -((k2 - 1 - 2 * d) / k2));
        bool any = false;
        map_line(b.data(), Y, LAYER_B);
        std::fill(g.begin(), g.end(), 0);
        gaps_line(g.data(), Y);
        map_line(a.data(), Y, LAYER_A);
        sprite_line(s.data(), out_w, Y, false, view_ex, view_above);
        sprite_line(hs, 320, oy, true, 0, 0);
        if (Y >= top) render_window(w, oy, 0, 320);
        for (int X = 0; X < out_w; X++) {
            int c = column(X, oy);
            // the cut-away, the gaps layer under it
            int mx = X - view_ex - A.hs, my = Y - view_above + A.vs;
            fa[X] = mx >= 0 && my >= 0 && mx < A.w * 8 && my < A.h * 8 ? fade[size_t((my >> 3) * A.w + (mx >> 3))] : 0.f;
            int wx = X - view_ex - B.hs, wy = Y - view_above + B.vs;
            bool in = wx >= 0 && wy >= 0 && wx < walls_w && wy < walls_h;
            fu[X] = ug_fade;
            gb[X] = fu[X] > 0 ? 0 : fa[X] > 0 && (g[X] & 0x3F) ? g[X] : b[X];
            // 1 wall top, 2 wall side, 3 underground floor
            wall[X] = !in ? 0 : fu[X] > 0 ? (wall_at(ug_pix, wx, wy) ? wall_at(ug_pix, wx, wy) : ug_pix[size_t(wy * walls_w + wx)] ? 3 : 0)
                                          : fa[X] > 0 ? wall_at(walls, wx, wy) : 0;
            if (Y >= scan_y && Y < scan_y + scan_h && X >= scan_x && X < scan_x + sw) {
                a[X] = uint8_t(scan[(Y - scan_y) * scan_w + (X - scan_x) / sk] | 0x40);
                s[X] = 0;
                fa[X] = fu[X] = 0;
            } else if (Y >= scan_y - 1 && Y < top && X >= scan_x - 1 && X <= scan_x + sw) {
                // a line (grey, as the panels' edge) round the scanner where it rises above the panels
                a[X] = 6 | 0x40;
                s[X] = 0;
                fa[X] = fu[X] = 0;
            } else if (Y >= top && (c >= 0 || (oy >= 200 && X >= hud_x && X < hud_x + hud_w))) {
                a[X] = w[c >= 0 ? c : 0];
                s[X] = 0;
                fa[X] = fu[X] = 0;
            }
            if (c >= 0 && hs[c]) {
                s[X] = hs[c];
                fa[X] = fu[X] = 0;
            }
            u[X] = fa[X] > 0 || fu[X] > 0 ? 0 : a[X];
            any |= fa[X] > 0 || fu[X] > 0;
        }
        uint32_t *o = out + Y * pitch;
        compose(o, a.data(), b.data(), s.data(), out_w);
        if (!any) continue;
        // the cut-away with the hidden sprites
        sprite_line(su.data(), out_w, Y, false, view_ex, view_above, true, ug_fade > 0);
        compose(under.data(), u.data(), gb.data(), su.data(), out_w);
        for (int X = 0; X < out_w; X++)
            if (!(su[X] & 0x3F))
                under[X] = wall[X] == 1 ? colour(0x25, 0) : wall[X] == 2 ? colour(0x23, 0) : wall[X] == 3 ? 0xFF283040u
                           : fu[X] > 0 ? 0xFF000000u : under[X];
        for (int X = 0; X < out_w; X++) {
            // layer A to 0.2, the rest (sprites, floor) whole; underground all
            int k = int(256 * std::max(fa[X] * ((a[X] & 0x3F) && !(su[X] & 0x3F) ? 0.8f : 1.f), fu[X]));
            uint32_t c = 0xFF000000u;
            for (int sh = 0; sh < 24; sh += 8) {
                int p = (o[X] >> sh) & 0xFF, q = (under[X] >> sh) & 0xFF;
                c |= uint32_t(p + (q - p) * k / 256) << sh;
            }
            o[X] = c;
        }
    }
}

void gfx_render(uint32_t *out, int pitch, void (*hint)(void)) {
    static bool levels = false;
    if (!levels) {
        init_levels();
        levels = true;
    }
    if (hint && hint_lines >= 0)
        for (int n = 224 / (hint_lines + 1); n > 0; n--) hint();
    if (mission && display) {
        render_mission(out, pitch);
        return;
    }
    // the screen with per-line scroll (the logo, sliding in from the sides) as wide as the picture
    int k = std::max(1, std::min(out_w / 320, out_h / 224)), sw = line_count ? out_w / k : 320;
    int x0 = (out_w - sw * k) / 2, y0 = (out_h - 224 * k) / 2;
    std::vector<uint32_t> screen(size_t(sw * 224));
    render_screen(screen.data(), sw);
    for (int Y = 0; Y < out_h; Y++) {
        uint32_t *o = out + Y * pitch;
        int y = (Y - y0) / k;
        for (int X = 0; X < out_w; X++) {
            int x = (X - x0) / k;
            o[X] = Y >= y0 && X >= x0 && x < sw && y < 224 ? screen[size_t(y * sw + x)] : 0xFF000000u;
        }
    }
}
