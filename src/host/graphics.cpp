// The ROM's graphics as indexed PNG files in data/gfx: tile data (8x8 pixels, 4 bits a pixel) as colour
// indices 0-15, 16 tiles a row unless an asset lays them out otherwise (a frame per row, down columns of
// `rows` tiles, or as the game's sprites); index 255 fills the other cells. The palette in a file is for viewing
// only: the game sets its own colours. Packed graphics are stored unpacked; the bin keeps their length
// word and the unpacked data before the tiles (head) where the packed data was.
#include "graphics.hpp"
#include "../port.h"
#include "gfx.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>

namespace graphics {

namespace {

enum Kind {
    RAW,    // size bytes of tile data at addr
    PACKED, // LZSS data (the game's unpack) after its length word at addr
    BITS,   // size bytes of 1-bit tiles (a byte a row) at addr; colour index 1 = set
    LOGO,   // the logo picture: unpacked size (little-endian word), 2 bytes, LZSS with a window of spaces
};

struct Gfx {
    uint32_t addr;
    std::string name;
    Kind kind;
    uint32_t size = 0; // RAW, BITS
    uint32_t pal = 0;  // ROM address of 16 colours to show them with (0: grey)
    int cols = 16;     // tiles a row
    int rows = 0;      // > 0: tiles go down columns of this many
    uint32_t head = 0; // PACKED, LOGO: bytes of the unpacked data before the tiles
    int vram = 0;      // > 0: sprite tiles loaded at this VRAM tile, laid out as the game's sprites (at)
    std::vector<std::pair<int, int>> at; // file cell of each tile
};

// The game's palettes as swatches in gfx/palettes (a row of 16 squares a palette line), blanked in the bins.
const struct {
    uint32_t addr;
    const char *name;
    int lines;
} palettes[] = {
    {0x02B7A2, "map_1", 4}, // by map_palette (1-9)
    {0x02B822, "map_2", 4},
    {0x02B8A2, "map_3", 4},
    {0x02B922, "map_4", 4},
    {0x02B9A2, "map_5", 4},
    {0x02BA22, "map_6", 4},
    {0x02BAA2, "map_7", 4},
    {0x02BB22, "map_8", 4},
    {0x02BBA2, "map_9", 4},
    {0x1B8C9A, "intro", 5}, // a line a palette cue
    {0x1BF43A, "menu", 3},
    {0x1C0750, "screens", 4},
    {0x1C1F8C, "world_map", 4},
    {0x1E31AE, "brief_a", 1},
    {0x1E38AA, "brief_b", 1},
};
const int SWATCH = 16; // pixels a square

// Palettes the files are shown with.
const uint32_t PAL_MENU = 0x1BF45A, PAL_PANEL = 0x1C0770, PAL_WORLD = 0x1C1F8C, PAL_MAP = 0x2B822,
               PAL_PEOPLE = 0x2B842, PAL_HUD = 0x2B882, PAL_BRIEF = 0x1E31AE;

const Gfx fixed[] = {
    {0x00070C, "font_small", RAW, 0xC80, PAL_MENU},
    {0x00138C, "font", RAW, 0xE40, PAL_MENU},
    {0x0021CC, "font_big", RAW, 0xF00, PAL_MENU, 16, 2},
    {0x0030CC, "font_hud", RAW, 0x720, PAL_HUD},
    {0x02B65C, "strategy_highlight", RAW, 0x120, PAL_WORLD, 16, 3},
    {0x02BC22, "people", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x428},
    {0x02DC48, "statics_1", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x531},
    {0x02DDC6, "statics_2", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x531},
    {0x02DEF8, "statics_3", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x531},
    {0x02E08E, "vehicles_0", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x78A},
    {0x02E72C, "vehicles_1", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x78A},
    {0x02ED6A, "vehicles_2", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x78A},
    {0x02F35E, "vehicles_3", PACKED, 0, PAL_PEOPLE, 16, 0, 0, 0x78A},
    {0x02F9F4, "agent_1", PACKED, 0, PAL_PEOPLE},
    {0x02FAA2, "agent_2", PACKED, 0, PAL_PEOPLE},
    {0x02FB50, "agent_3", PACKED, 0, PAL_PEOPLE},
    {0x02FBFE, "agent_4", PACKED, 0, PAL_PEOPLE},
    {0x03073E, "logo", LOGO, 0, 0, 29, 0, 0x26},
    {0x03303E, "map_tiles", RAW, 0xE0C0, PAL_MAP},
    {0x1B8D3A, "menu_background", PACKED, 0, PAL_MENU},
    {0x1BFCBA, "title_picture", PACKED, 0, PAL_MENU},
    {0x1C01FC, "title_logo", PACKED, 0, PAL_MENU},
    {0x1C06D8, "menu_box", PACKED, 0, PAL_MENU},
    {0x1C07D0, "menu_tiles", PACKED, 0, PAL_MENU},
    {0x1C10CA, "panels", PACKED, 0, PAL_PANEL},
    {0x1C200C, "world_map", PACKED, 0, PAL_WORLD},
    {0x1C4892, "territory_icons", BITS, 0xBD8, PAL_WORLD},
    {0x1D0000, "hud", RAW, 0x1500, PAL_HUD},
    {0x1D8874, "scenery_packed_0", PACKED, 0, PAL_MAP, 16, 0, 0x16},
    {0x1D8DCC, "scenery_packed_1", PACKED, 0, PAL_MAP, 16, 0, 0x16},
    {0x1D959C, "scenery_packed_2", PACKED, 0, PAL_MAP, 16, 0, 0x16},
    {0x1DA7E6, "weapon_01", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DAA86, "weapon_02", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DACE4, "weapon_03", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DAF60, "weapon_04", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DB148, "weapon_05", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DB2F2, "weapon_06", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DB51A, "weapon_07", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DB776, "weapon_08", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DBACC, "weapon_09", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DBCC0, "weapon_10", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DBF26, "weapon_11", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DC140, "weapon_12", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DC3CA, "weapon_13", PACKED, 0, PAL_PANEL, 16, 5},
    {0x1DC5EC, "panel_extra", PACKED, 0, PAL_PANEL},
    {0x1DC8B2, "body_male", PACKED, 0, PAL_PANEL},
    {0x1DDE02, "body_female", PACKED, 0, PAL_PANEL},
    {0x1DF220, "portrait_parts", PACKED, 0, PAL_PANEL},
    {0x1DF4D4, "portraits_male", PACKED, 0, PAL_PANEL},
    {0x1DFAB4, "portraits_female", PACKED, 0, PAL_PANEL},
    {0x1DFFA8, "brief_pictures", PACKED, 0, PAL_BRIEF},
};

// The static screens, composed as pictures (colour indices 0-63: palette line << 4 | colour) from their maps
// (which stay in the bin) and tile sets with the cell words the game makes of them: the palette-0 cells plus
// `add`, title picture 2's cells on palette 0 with priority but its tile-0 cells (left to the menu), or the
// world map's palette bands. A set's tiles are kept as the pictures show them, the ones no picture shows in
// "<set>_rest" (in tile order, 16 a row).
enum Form { AS_IS, PAL0_ADD, TITLE, BANDS };
struct Pic {
    uint32_t map, set;
    const char *name;
    Form form;
    uint16_t add;
    uint32_t pal[4]; // the palette lines the screen shows (for viewing)
};
#define MENU_PALS {0x1BF47A, 0x1BF43A, 0x1BF45A, 0x1BF45A}
#define PANEL_PALS {0x1C0750, 0x1C0770, 0x1C0790, 0x1C07B0}
const Pic pics[] = {
    {0x1D9AAC, 0x1B8D3A, "screen_menu_background", PAL0_ADD, 0xA000, MENU_PALS},
    {0x1BF49A, 0x1B8D3A, "screen_menu", PAL0_ADD, 0xC000, MENU_PALS},
    {0x1DA036, 0x1B8D3A, "screen_menu_2", PAL0_ADD, 0xC000, MENU_PALS},
    {0x1C0052, 0x1BFCBA, "screen_title_picture", TITLE, 0, MENU_PALS},
    {0x1C3F18, 0x1C200C, "screen_world_map", BANDS, 0, {0x1C1F8C, 0x1C1FAC, 0x1C1FCC, 0x1C1FEC}},
    {0x1E2A74, 0x1DFFA8, "screen_brief_a", PAL0_ADD, 0x4000, {0x1C0750, 0x1C0770, 0x1E31AE, 0x1C07B0}},
    {0x1E31CE, 0x1DFFA8, "screen_brief_b", PAL0_ADD, 0x4000, {0x1C0750, 0x1C0770, 0x1E38AA, 0x1C07B0}},
    {0x1C5A1A, 0x1C10CA, "panel_portraits", AS_IS, 0, PANEL_PALS},
    {0x1C5D36, 0x1C10CA, "panel_roster", AS_IS, 0, PANEL_PALS},
    {0x1C546A, 0x1C10CA, "panel_brief", AS_IS, 0, PANEL_PALS},
    {0x1C6370, 0x1C10CA, "panel_info", AS_IS, 0, PANEL_PALS},
    {0x1C6056, 0x1C10CA, "panel_mods", AS_IS, 0, PANEL_PALS},
    {0x1C5700, 0x1C10CA, "panel_list", AS_IS, 0, PANEL_PALS},
    {0x1C66AA, 0x1C10CA, "panel_research", AS_IS, 0, PANEL_PALS},
};
const int PIC_W = 320, PIC_H = 200;

bool has_pictures(uint32_t set) {
    for (const Pic &p : pics)
        if (p.set == set) return true;
    return false;
}

// The intro movie: frames of 32 x 16 tiles (down columns) after its long length; the palette cues.
const uint32_t movie_addr = 0x1596D8, intro_cues = 0x1B8C68;

uint16_t be16(const uint8_t *p) { return uint16_t(p[0] << 8 | p[1]); }

// The sprite size (w, h tiles) at each VRAM tile, from the pieces draw.c queues: the body and carried
// frames of people's anims, effects' frames (anims from the frames effects use), and the fixed pieces
// (troopers, doors, statics, markers, vehicles); the largest where pieces share a tile.
std::map<int, std::pair<int, int>> sprite_sizes(const uint8_t *r) {
    std::map<int, std::pair<int, int>> m;
    auto s16 = [&](uint32_t a) { return int16_t(be16(r + a)); };
    auto ended = [](int x) { return int16_t(x + 0x1000) < 0; };
    auto piece = [&](uint32_t p, int attr) {
        int size = be16(r + p), w = (size >> 10 & 3) + 1, h = (size >> 8 & 3) + 1;
        auto &e = m[(attr + be16(r + p + 2)) & 0x7FF];
        if (w * h > e.first * e.second) e = {w, h};
    };
    // frame_pieces: dx, then (dy, piece, dx) until x ends
    auto pieces = [&](uint32_t p, int attr) {
        int x = s16(p);
        do {
            piece(p + 4, attr);
            p += 8;
            x += s16(p);
        } while (!ended(x));
    };
    std::set<int> people, effects;
    for (int f = 0; f < 1986; f++) {
        std::set<int> &s = f == 0xF3 || f == 0xF4 || (f >= 0x16F && f <= 0x18B) ? effects : people;
        for (int a = be16(r + 0x320BA + f * 2); a > 1 && s.insert(a).second; a = be16(r + 0x30B32 + a * 8 + 6)) {}
    }
    for (int a : people) {
        const uint8_t *p = r + 0x30B32 + a * 8;
        for (uint32_t set : {0x2AC1C, 0x2AE6C}) {
            uint32_t q = set + s16(set + p[1]);
            piece(q + 2, be16(p + 2));
            if (ended(s16(q + 6))) piece(q + 10, 0);
        }
        if (p[0]) pieces(0x2B0C8 + s16(0x2B0C8 + p[0]), 0);
    }
    for (int a : effects) {
        const uint8_t *p = r + 0x30B32 + a * 8;
        pieces(0x2B560 + s16(0x2B560 + be16(p)), be16(p + 2));
    }
    static const uint16_t fixed[][2] = {
        {0x6AC, 0x48C}, {0x6B4, 0x48E}, {0x6B4, 0x494}, {0x6B0, 0x581}, {0x6B0, 0x585}, {0x6B0, 0x589},
        {0x6B0, 0x527}, {0x6B0, 0x52B}, {0x6AC, 0x52F}, {0x6B0, 0x541}, {0x6B8, 0x531}, {0x6B8, 0x539},
        {0x6B0, 0x571}, {0x6B0, 0x575}, {0x6B0, 0x579}, {0x6B0, 0x5AC}, {0x6B0, 0x5B0}, {0x6B0, 0x5B4},
        {0x6B0, 0x5B8}, {0x6B0, 0x5BC}, {0x6D0, 0x78A}, {0x6D8, 0x792}, {0x6D8, 0x7A2}, {0x6D8, 0x7B2},
        {0x6D8, 0x7C2},
    };
    for (auto &f : fixed) piece(f[0], f[1]);
    return m;
}

// The sprite size at each tile (from the first) of the screens' sprite sheets, by sheet: the pieces of the
// title logo, the menu tiles' icons, the panel extras, the body figures with their mods, the portraits'
// parts and the territory icons.
std::map<uint32_t, std::map<int, std::pair<int, int>>> screen_sizes(const uint8_t *r) {
    std::map<uint32_t, std::map<int, std::pair<int, int>>> m;
    auto s16 = [&](uint32_t a) { return int16_t(be16(r + a)); };
    auto piece = [&](uint32_t sheet, uint32_t p, int attr, int base) {
        int size = be16(r + p), w = (size >> 10 & 3) + 1, h = (size >> 8 & 3) + 1;
        auto &e = m[sheet][((attr + be16(r + p + 2)) & 0x7FF) - base];
        if (w * h > e.first * e.second) e = {w, h};
    };
    static const uint16_t title[][2] = {
        {0x6C8, 0x680}, {0x6D8, 0x68C}, {0x6D8, 0x69C}, {0x6C4, 0x6AC}, {0x6D4, 0x6B5}, {0x6D4, 0x6C1}, {0x6D4, 0x6CD},
    };
    for (auto &f : title) piece(0x1C01FC, f[0], f[1], 0x680);
    static const uint16_t menu[][2] = {
        {0x6A8, 0x4E}, {0x6B0, 0x52}, {0x6C0, 0x71}, {0x6A0, 0x77}, {0x69C, 0x7B},
        {0x69C, 0x7E}, {0x69C, 0x7F}, {0x6AC, 0x80}, {0x6AC, 0x82},
    };
    for (auto &f : menu) piece(0x1C07D0, f[0], f[1], 2);
    for (int i = 0; i < 8; i++) piece(0x1C07D0, 0x6C4, 2 + 9 * i, 2); // strategy icons, buttons, cursor
    for (int t = 1; t <= 0xD; t++) piece(0x1C07D0, 0x6C0, 0x7E + t * 6, 2); // weapon slots
    for (int t : {0x68E, 0x69A, 0x6A6})
        for (int level = 1; level <= 3; level++) piece(0x1DC5EC, 0x6B0, t + level * 4, 0x692);
    // body figures: the bare figure (x, y, piece until x ends), then arms, chest, legs (y, then a level's
    // tile offset and the pieces)
    for (uint32_t a : {0x1DC81C, 0x1DDD6C}) {
        uint32_t sheet = a + s16(a);
        auto pieces = [&](uint32_t p, int ofs) {
            for (; int16_t(0xCA + s16(p)) >= 0; p += 8) piece(sheet, p + 4, ofs, 0);
        };
        pieces(a + s16(a + 2), 0);
        for (uint32_t part : {4, 8, 12}) {
            uint32_t p = a + s16(a + part + 2);
            for (int level = 1; level <= 3; level++) pieces(p + 2, (level - 1) * be16(r + p));
        }
    }
    // portraits: each part's choice word, x, then (y, piece, dx) until x ends; tiles from 0x770 the parts,
    // from 0x790 the male or the female set
    uint32_t a = 0x1DEF60, parts = a + s16(a);
    for (int fem : {0, 2}) {
        uint32_t set = a + s16(a + 2 + fem);
        for (int part = 0; part < 0x58; part += 4) {
            uint32_t p = a + s16(a + 6 + part + fem);
            if (s16(p) < 0) continue;
            int x = int16_t(0x185 + s16(p + 2));
            for (p += 6; x >= 0; p += 8) {
                bool own = ((0x770 + be16(r + p + 2)) & 0x7FF) >= 0x790;
                piece(own ? set : parts, p, 0x770, own ? 0x790 : 0x770);
                x = int16_t(x + s16(p + 4));
            }
        }
    }
    // territory icons: x, y, piece, then (dx, dy, piece) until x ends
    for (int n = 0; n < 50; n++) {
        uint32_t p = 0x1C456C + s16(0x1C456C + n * 2);
        int x = int16_t(s16(p) + 0x82);
        for (p += 4; x >= 0; p += 8) {
            piece(0x1C4892, p, 0, 0);
            x = int16_t(x + s16(p + 4));
        }
    }
    return m;
}

// The cells of the tiles from VRAM tile base: in tile order, each sprite (its tiles down columns as the
// VDP's) or lone tile left to right in rows 16 tiles wide, a row as high as its highest sprite.
std::vector<std::pair<int, int>> sprite_layout(const std::map<int, std::pair<int, int>> &sizes, int base) {
    int n = 0x800 - base, x = 0, y = 0, row_h = 0;
    std::vector<std::pair<int, int>> at(size_t(n), {-1, -1});
    for (int t = 0; t < n; t++) {
        if (at[size_t(t)].first >= 0) continue;
        auto it = sizes.find(base + t);
        int w = it == sizes.end() ? 1 : it->second.first, h = it == sizes.end() ? 1 : it->second.second;
        for (int k = 0; k < w * h; k++)
            if (t + k >= n || at[size_t(t + k)].first >= 0) w = h = 1;
        if (x + w > 16) {
            x = 0;
            y += row_h;
            row_h = 0;
        }
        for (int k = 0; k < w * h; k++) at[size_t(t + k)] = {x + k / h, y + k % h};
        x += w;
        row_h = std::max(row_h, h);
    }
    return at;
}

// The fixed list and the scenery animations, read from their headers (which stay in the bin): from
// 0x1D1500 up to 0x1D886E (the 6-byte table at 0x1D5826 between them), each a word, the tile groups and
// blocks less one, an offset per frame, then the frames' tiles.
std::vector<Gfx> list(const uint8_t *r) {
    std::vector<Gfx> l(std::begin(fixed), std::end(fixed));
    auto sizes = sprite_sizes(r);
    auto screens = screen_sizes(r);
    for (Gfx &g : l)
        if (g.vram)
            g.at = sprite_layout(sizes, g.vram);
        else if (screens.count(g.addr))
            g.at = sprite_layout(screens[g.addr], 0);
    for (uint32_t s = 0x1D1500; s < 0x1D886E;) {
        if (s == 0x1D5826) {
            s += 6;
            continue;
        }
        uint32_t per = (be16(r + s + 2) + 1) * (be16(r + s + 4) + 1), first = be16(r + s + 6), size = first / 2 * per * 32;
        char name[32];
        std::snprintf(name, sizeof name, "scenery_%06x", s);
        l.push_back({s + 6 + first, name, RAW, size, PAL_MAP, int(per)});
        s += 6 + first + size;
    }
    return l;
}

std::string file(const std::string &dir, const std::string &name) { return dir + "gfx/" + name + ".png"; }

// LZSS as the game's: 4 KB window from 0xFEE (cleared unless kept), flag bit set = literal, clear = 12-bit
// position + 4-bit length - 3. Returns the end of the packed data.
template <class F> const uint8_t *lzss(const uint8_t *src, size_t len, uint8_t *win, F out) {
    const uint8_t *end = src + len;
    unsigned r = 0xFEE, flags = 0;
    for (;;) {
        flags >>= 1;
        if (!(flags & 0x100)) {
            if (src >= end) return src;
            flags = 0xFF00 | *src++;
        }
        if (flags & 1) {
            if (src >= end) return src;
            out(win[r] = *src++);
            r = (r + 1) & 0xFFF;
        } else {
            if (end - src < 2) return src;
            unsigned pos = (src[1] << 4 & 0xF00) | src[0], n = (src[1] & 0xF) + 3;
            src += 2;
            for (; n; n--) {
                out(win[r] = win[pos]);
                pos = (pos + 1) & 0xFFF;
                r = (r + 1) & 0xFFF;
            }
        }
    }
}

// The logo's LZSS: n bytes out, flags a byte at a time, window of spaces; returns the end of the data.
const uint8_t *logo_lzss(const uint8_t *src, size_t n, std::vector<uint8_t> *out) {
    uint8_t win[0x1000];
    std::memset(win, 0x20, sizeof win);
    unsigned r = 0xFEE, flags = 0, bits = 0;
    while (out->size() < n) {
        if (!bits--) {
            flags = *src++;
            bits = 7;
        }
        if (flags & 1) {
            out->push_back(win[r] = *src++);
            r = (r + 1) & 0xFFF;
        } else {
            unsigned pos = src[0] | (src[1] & 0xF0) << 4, k = (src[1] & 0xF) + 3;
            src += 2;
            for (; k && out->size() < n; k--) {
                out->push_back(win[r] = win[pos]);
                pos = (pos + 1) & 0xFFF;
                r = (r + 1) & 0xFFF;
            }
        }
        flags >>= 1;
    }
    return src;
}

// The cell words picture p shows, 40 x 25 (tiles from 0; 0xFFFF: none).
std::vector<uint16_t> pic_cells(const uint8_t *r, const Pic &p) {
    std::vector<uint8_t> u;
    uint8_t win[0x1000] = {};
    lzss(r + p.map + 2, be16(r + p.map), win, [&](uint8_t b) { u.push_back(b); });
    std::vector<uint16_t> c(size_t(PIC_W / 8 * (PIC_H / 8)), 0xFFFF);
    for (size_t i = 0; i < c.size() && i * 2 + 1 < u.size(); i++) {
        uint16_t v = be16(&u[i * 2]);
        int k = (int(i) - 0x370) % 40;
        if (p.form == PAL0_ADD && !(v & 0x6000))
            v = uint16_t(v + p.add);
        else if (p.form == TITLE)
            v = v & 0x9FFF ? uint16_t((v & 0x9FFF) | 0x8000) : 0xFFFF;
        else if (p.form == BANDS)
            v = uint16_t((v & 0x1FFF) | (i < 0x370 ? 0x2000 : k < 9 ? 0 : k < 18 ? 0x2000 : k < 31 ? 0x4000 : 0x6000));
        c[i] = v;
    }
    return c;
}

// Write the picture of cells from tiles (n of 32 bytes) as an indexed PNG with the palette lines pal.
bool save_picture(const std::string &path, const std::vector<uint16_t> &cells, const uint8_t *tiles, size_t n,
                  const uint8_t *r, const uint32_t pal[4]) {
    SDL_Surface *s = SDL_CreateSurface(PIC_W, PIC_H, SDL_PIXELFORMAT_INDEX8);
    if (!s) return false;
    SDL_Color c[256] = {};
    static const uint8_t lv[8] = {0, 52, 87, 116, 144, 172, 206, 255};
    for (int i = 0; i < 64; i++) {
        uint16_t v = be16(r + pal[i >> 4] + (i & 15) * 2);
        c[i] = {lv[(v >> 1) & 7], lv[(v >> 5) & 7], lv[(v >> 9) & 7], 255};
    }
    c[255] = {255, 0, 255, 255};
    for (int i = 64; i < 255; i++) c[i].a = 255;
    SDL_SetPaletteColors(SDL_CreateSurfacePalette(s), c, 0, 256);
    auto *px = static_cast<uint8_t *>(s->pixels);
    for (int y = 0; y < PIC_H; y++) std::memset(px + y * s->pitch, 255, PIC_W);
    for (size_t i = 0; i < cells.size(); i++) {
        uint16_t v = cells[i];
        if (v == 0xFFFF || (v & 0x7FF) >= n) continue;
        const uint8_t *t = tiles + (v & 0x7FF) * 32;
        int cx = int(i) % 40, cy = int(i) / 40;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                int sx = v & 0x800 ? 7 - x : x, sy = v & 0x1000 ? 7 - y : y;
                px[(cy * 8 + y) * s->pitch + cx * 8 + x] = uint8_t((v >> 9 & 0x30) | (t[sy * 4 + sx / 2] >> (sx & 1 ? 0 : 4) & 0xF));
            }
    }
    bool ok = SDL_SavePNG(s, path.c_str());
    SDL_DestroySurface(s);
    return ok;
}

// The pixels of a picture's PNG.
bool load_picture(const std::string &path, std::vector<uint8_t> *pix) {
    SDL_Surface *s = SDL_LoadPNG(path.c_str());
    if (!s) return false;
    bool ok = s->format == SDL_PIXELFORMAT_INDEX8 && s->w == PIC_W && s->h == PIC_H;
    const auto *px = static_cast<const uint8_t *>(s->pixels);
    pix->clear();
    for (int y = 0; ok && y < PIC_H; y++) pix->insert(pix->end(), px + y * s->pitch, px + y * s->pitch + PIC_W);
    SDL_DestroySurface(s);
    return ok;
}

// Tile position of tile t in the file.
void place(const Gfx &g, size_t t, int *x, int *y) {
    if (!g.at.empty()) {
        *x = t < g.at.size() ? g.at[t].first : -1;
        *y = t < g.at.size() ? g.at[t].second : -1;
    } else if (g.rows) {
        *x = int(t / g.rows);
        *y = int(t % g.rows);
    } else {
        *x = int(t % g.cols);
        *y = int(t / g.cols);
    }
}

// Write tile data (32 bytes a tile; 1-bit tiles as 8 bytes a tile when bits) as an indexed PNG.
bool save(const std::string &path, const Gfx &g, const uint8_t *d, size_t bytes, const uint8_t *pal, bool bits) {
    size_t n = bytes / (bits ? 8 : 32);
    int w = g.rows ? int((n + g.rows - 1) / g.rows) : g.cols, h = g.rows ? g.rows : int((n + g.cols - 1) / g.cols);
    if (!g.at.empty()) {
        w = h = 0;
        for (size_t t = 0; t < n; t++) {
            w = std::max(w, g.at[t].first + 1);
            h = std::max(h, g.at[t].second + 1);
        }
    }
    SDL_Surface *s = SDL_CreateSurface(std::max(w, 1) * 8, std::max(h, 1) * 8, SDL_PIXELFORMAT_INDEX8);
    if (!s) return false;
    SDL_Color c[256] = {};
    static const uint8_t lv[8] = {0, 52, 87, 116, 144, 172, 206, 255};
    for (int i = 0; i < 16; i++) {
        uint16_t v = pal ? be16(pal + i * 2) : uint16_t(i / 2 * 0x222);
        c[i] = {lv[(v >> 1) & 7], lv[(v >> 5) & 7], lv[(v >> 9) & 7], 255};
    }
    if (bits) c[1] = {255, 255, 255, 255};
    c[255] = {255, 0, 255, 255};
    for (int i = 16; i < 255; i++) c[i].a = 255;
    SDL_SetPaletteColors(SDL_CreateSurfacePalette(s), c, 0, 256);
    auto *px = static_cast<uint8_t *>(s->pixels);
    for (int y = 0; y < s->h; y++) std::memset(px + y * s->pitch, 255, size_t(s->w));
    for (size_t t = 0; t < n; t++) {
        int tx, ty;
        place(g, t, &tx, &ty);
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                uint8_t v = bits ? (d[t * 8 + y] >> (7 - x)) & 1 : (d[t * 32 + y * 4 + x / 2] >> (x & 1 ? 0 : 4)) & 0xF;
                px[(ty * 8 + y) * s->pitch + tx * 8 + x] = v;
            }
    }
    bool ok = SDL_SavePNG(s, path.c_str());
    SDL_DestroySurface(s);
    return ok;
}

// The tiles of an indexed PNG, up to the first cell with an index above 15 (as 1-bit tiles when bits); the
// image itself into image (w pixels a row) when given.
bool read(const std::string &path, const Gfx &g, std::vector<uint8_t> *out, bool bits, std::vector<uint8_t> *image = nullptr,
          int *w = nullptr) {
    SDL_Surface *s = SDL_LoadPNG(path.c_str());
    if (!s) return false;
    bool ok = s->format == SDL_PIXELFORMAT_INDEX8;
    const auto *px = static_cast<const uint8_t *>(s->pixels);
    out->clear();
    if (ok && image) {
        image->clear();
        for (int y = 0; y < s->h; y++) image->insert(image->end(), px + y * s->pitch, px + y * s->pitch + s->w);
        *w = s->w;
    }
    for (size_t t = 0; ok; t++) {
        int tx, ty;
        place(g, t, &tx, &ty);
        if (tx < 0 || (tx + 1) * 8 > s->w || (ty + 1) * 8 > s->h) break;
        uint8_t tile[32] = {};
        bool used = true;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                uint8_t v = px[(ty * 8 + y) * s->pitch + tx * 8 + x];
                if (v > 15) used = false;
                if (bits)
                    tile[y] |= uint8_t((v ? 1 : 0) << (7 - x));
                else
                    tile[y * 4 + x / 2] |= uint8_t((v & 0xF) << (x & 1 ? 0 : 4));
            }
        if (!used) break;
        out->insert(out->end(), tile, tile + (bits ? 8 : 32));
    }
    SDL_DestroySurface(s);
    return ok;
}

// Write the palette lines at p (0BGR words) as a swatch.
bool save_swatch(const std::string &path, const uint8_t *p, int lines) {
    SDL_Surface *s = SDL_CreateSurface(16 * SWATCH, lines * SWATCH, SDL_PIXELFORMAT_RGB24);
    if (!s) return false;
    static const uint8_t lv[8] = {0, 52, 87, 116, 144, 172, 206, 255};
    auto *px = static_cast<uint8_t *>(s->pixels);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            uint16_t v = be16(p + (y / SWATCH * 16 + x / SWATCH) * 2);
            uint8_t *o = px + y * s->pitch + x * 3;
            o[0] = lv[(v >> 1) & 7];
            o[1] = lv[(v >> 5) & 7];
            o[2] = lv[(v >> 9) & 7];
        }
    bool ok = SDL_SavePNG(s, path.c_str());
    SDL_DestroySurface(s);
    return ok;
}

// The palette lines of a swatch (each square's centre, to the nearest colour level) into p.
bool load_swatch(const std::string &path, uint8_t *p, int lines) {
    SDL_Surface *f = SDL_LoadPNG(path.c_str());
    if (!f) return false;
    SDL_Surface *s = SDL_ConvertSurface(f, SDL_PIXELFORMAT_RGB24);
    SDL_DestroySurface(f);
    if (!s) return false;
    bool ok = s->w == 16 * SWATCH && s->h == lines * SWATCH;
    static const uint8_t lv[8] = {0, 52, 87, 116, 144, 172, 206, 255};
    auto level = [&](int c) {
        int best = 0;
        for (int i = 1; i < 8; i++)
            if (std::abs(c - lv[i]) < std::abs(c - lv[best])) best = i;
        return best;
    };
    const auto *px = static_cast<const uint8_t *>(s->pixels);
    for (int i = 0; ok && i < lines * 16; i++) {
        const uint8_t *c = px + (i / 16 * SWATCH + SWATCH / 2) * s->pitch + (i % 16 * SWATCH + SWATCH / 2) * 3;
        uint16_t v = uint16_t(level(c[2]) << 9 | level(c[1]) << 5 | level(c[0]) << 1);
        p[i * 2] = uint8_t(v >> 8);
        p[i * 2 + 1] = uint8_t(v);
    }
    SDL_DestroySurface(s);
    return ok;
}

// The pictures of set g (its tiles, bytes long) and the tiles none shows.
bool save_set(const std::string &dir, const uint8_t *r, const Gfx &g, const uint8_t *tiles, size_t bytes) {
    size_t n = bytes / 32;
    std::vector<bool> shown(n);
    const uint32_t *pal = nullptr;
    for (const Pic &p : pics) {
        if (p.set != g.addr) continue;
        std::vector<uint16_t> cells = pic_cells(r, p);
        if (!save_picture(file(dir, p.name), cells, tiles, n, r, p.pal)) return false;
        for (uint16_t v : cells)
            if (v != 0xFFFF && (v & 0x7FF) < n) shown[v & 0x7FF] = true;
        pal = pal ? pal : p.pal;
    }
    std::vector<uint8_t> rest;
    for (size_t t = 0; t < n; t++)
        if (!shown[t]) rest.insert(rest.end(), tiles + t * 32, tiles + t * 32 + 32);
    Gfx f = {0, "", RAW};
    return save(file(dir, g.name + "_rest"), f, rest.data(), rest.size(), r + pal[0], false);
}

std::map<uint32_t, int> picture_ids;

// The tiles of set g from its pictures (each shown tile as the first cell showing it has it) and its rest
// file; the pictures go to the renderer.
bool load_set(const std::string &dir, const uint8_t *r, const Gfx &g, std::vector<uint8_t> *out) {
    std::vector<std::vector<uint8_t>> tiles;
    for (const Pic &p : pics) {
        if (p.set != g.addr) continue;
        std::vector<uint16_t> cells = pic_cells(r, p);
        std::vector<uint8_t> pix;
        if (!load_picture(file(dir, p.name), &pix)) return false;
        for (size_t i = 0; i < cells.size(); i++) {
            uint16_t v = cells[i];
            size_t t = v & 0x7FF;
            if (v == 0xFFFF) continue;
            if (tiles.size() <= t) tiles.resize(t + 1);
            if (!tiles[t].empty()) continue;
            tiles[t].assign(32, 0);
            int cx = int(i) % 40, cy = int(i) / 40;
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    int sx = v & 0x800 ? 7 - x : x, sy = v & 0x1000 ? 7 - y : y;
                    tiles[t][size_t(sy * 4 + sx / 2)] |= uint8_t((pix[size_t((cy * 8 + y) * PIC_W + cx * 8 + x)] & 0xF) << (sx & 1 ? 0 : 4));
                }
        }
        picture_ids[p.map] = gfx_picture(pix.data(), PIC_W, PIC_H, cells.data());
    }
    std::vector<uint8_t> rest;
    Gfx f = {0, "", RAW};
    if (!read(file(dir, g.name + "_rest"), f, &rest, false)) return false;
    out->clear();
    size_t k = 0;
    for (size_t t = 0; t < tiles.size() || k < rest.size(); t++) {
        if (t < tiles.size() && !tiles[t].empty())
            out->insert(out->end(), tiles[t].begin(), tiles[t].end());
        else if (k < rest.size()) {
            out->insert(out->end(), rest.begin() + long(k), rest.begin() + long(k) + 32);
            k += 32;
        } else
            return false;
    }
    return true;
}

std::string frame_name(int n) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "intro/%03d", n);
    return buf;
}

const Gfx movie_gfx = {movie_addr, "", RAW, 0x4000, 0, 16, 16};

std::map<uint32_t, std::vector<uint8_t>> unpacked;
std::vector<std::vector<uint8_t>> frames;
struct Sheet {
    int id, w;
    std::vector<uint8_t> image;
    std::vector<int16_t> cells;
};
std::map<uint32_t, Sheet> sheets;
std::map<std::pair<uint32_t, int>, int> inked;

} // namespace

bool extract(std::vector<uint8_t> &d, const std::string &dir, std::string *err) {
    std::error_code ec;
    std::filesystem::create_directories(dir + "gfx/intro", ec);
    std::filesystem::create_directories(dir + "gfx/palettes", ec);
    auto fail = [&](const std::string &name) {
        *err = "Cannot write " + file(dir, name);
        return false;
    };
    for (const Gfx &g : list(d.data())) {
        const uint8_t *pal = g.pal ? d.data() + g.pal : nullptr;
        std::vector<uint8_t> u;
        if (g.kind == RAW || g.kind == BITS) {
            if (!save(file(dir, g.name), g, d.data() + g.addr, g.size, pal, g.kind == BITS)) return fail(g.name);
            std::memset(d.data() + g.addr, 0, g.size);
            continue;
        }
        uint8_t *p = d.data() + g.addr;
        const uint8_t *end;
        if (g.kind == PACKED) {
            uint8_t win[0x1000] = {};
            end = lzss(p + 2, be16(p), win, [&](uint8_t b) { u.push_back(b); });
            p += 2;
        } else {
            end = logo_lzss(p + 4, size_t(p[1] << 8 | p[0]), &u);
            p += 4;
            pal = u.data() + 6;
        }
        if (has_pictures(g.addr) ? !save_set(dir, d.data(), g, u.data() + g.head, u.size() - g.head)
                                 : !save(file(dir, g.name), g, u.data() + g.head, u.size() - g.head, pal, false))
            return fail(g.name);
        std::memcpy(p, u.data(), g.head);
        std::memset(p + g.head, 0, size_t(end - p) - g.head);
    }
    // the movie: a full frame (LZSS) after the length, then full frames (0xFFFF, LZSS) and delta frames
    // (start offset, LZSS bytes XORed in, 0 then a count of bytes to skip; the window kept), each aligned
    const uint8_t *p = d.data() + movie_addr + 4, *end = p + (p[-4] << 24 | p[-3] << 16 | p[-2] << 8 | p[-1]);
    uint8_t frame[0x4000] = {}, win[0x1000] = {};
    auto align = [&](const uint8_t *q) { return d.data() + ((q - d.data() + 1) & ~1); };
    auto full = [&](const uint8_t *q) {
        size_t i = 0;
        std::memset(win, 0, sizeof win);
        return align(lzss(q + 2, be16(q), win, [&](uint8_t b) { frame[i++ & 0x3FFF] = b; }));
    };
    p = full(p);
    for (int n = 0;; n++) {
        uint32_t pal = be16(d.data() + intro_cues + 2) << 16 | be16(d.data() + intro_cues + 4);
        for (int k = 1; k < 32; k++) {
            const uint8_t *c = d.data() + intro_cues + k * 6;
            if (!be16(c) || be16(c) > n) break;
            pal = be16(c + 2) << 16 | be16(c + 4);
        }
        if (!save(file(dir, frame_name(n)), movie_gfx, frame, sizeof frame, d.data() + pal, false))
            return fail(frame_name(n));
        if (p >= end) break;
        if (be16(p) == 0xFFFF) {
            p = full(p + 2);
            continue;
        }
        size_t i = be16(p);
        bool skip = false;
        p = align(lzss(p + 4, size_t(int16_t(be16(p + 2))), win, [&](uint8_t b) {
            if (skip) {
                i += b;
                skip = false;
            } else if (!b)
                skip = true;
            else
                frame[i++ & 0x3FFF] ^= b;
        }));
    }
    for (const auto &pal : palettes) {
        std::string name = std::string("palettes/") + pal.name;
        if (!save_swatch(file(dir, name), d.data() + pal.addr, pal.lines)) return fail(name);
        std::memset(d.data() + pal.addr, 0, size_t(pal.lines) * 32);
    }
    return true;
}

bool load(const std::string &dir, uint8_t *rom, std::string *err) {
    unpacked.clear();
    frames.clear();
    sheets.clear();
    inked.clear();
    for (const auto &pal : palettes)
        if (!load_swatch(file(dir, std::string("palettes/") + pal.name), rom + pal.addr, pal.lines)) {
            *err = "Missing or wrong-sized palette " + file(dir, std::string("palettes/") + pal.name);
            return false;
        }
    for (const Gfx &g : list(rom)) {
        if (has_pictures(g.addr)) {
            if (!load_set(dir, rom, g, &unpacked[g.addr])) {
                *err = "Missing or wrong pictures of " + file(dir, g.name);
                return false;
            }
            continue;
        }
        std::vector<uint8_t> t, image;
        int w = 0;
        bool ok = read(file(dir, g.name), g, &t, g.kind == BITS, &image, &w);
        if (ok) { // every graphic is a sprite sheet too
            std::vector<int16_t> cells;
            for (size_t k = 0; k < t.size() / (g.kind == BITS ? 8 : 32); k++) {
                int x, y;
                place(g, k, &x, &y);
                cells.push_back(int16_t(x));
                cells.push_back(int16_t(y));
            }
            int id = gfx_sheet(image.data(), w, int(image.size()) / w, cells.data(), int(cells.size() / 2));
            sheets[g.addr] = {id, w, std::move(image), std::move(cells)};
        }
        if (ok && (g.kind == RAW || g.kind == BITS)) {
            ok = t.size() == g.size;
            if (ok) std::memcpy(rom + g.addr, t.data(), t.size());
        } else if (ok) {
            const uint8_t *h = rom + g.addr + (g.kind == PACKED ? 2 : 4);
            std::vector<uint8_t> &u = unpacked[g.addr];
            u.assign(h, h + g.head);
            u.insert(u.end(), t.begin(), t.end());
            if (g.kind == LOGO) ok = u.size() == size_t(rom[g.addr + 1] << 8 | rom[g.addr]);
        }
        if (!ok) {
            *err = "Missing or wrong-sized graphic " + file(dir, g.name);
            return false;
        }
    }
    for (int n = 0; std::filesystem::exists(file(dir, frame_name(n))); n++) {
        frames.emplace_back();
        if (!read(file(dir, frame_name(n)), movie_gfx, &frames.back(), false) || frames.back().size() != 0x4000) {
            *err = "Wrong-sized graphic " + file(dir, frame_name(n));
            return false;
        }
    }
    if (frames.empty()) {
        *err = "Missing graphic " + file(dir, frame_name(0));
        return false;
    }
    return true;
}

} // namespace graphics

extern "C" const uint8_t *host_unpacked(uint32_t addr, uint32_t *bytes) {
    auto it = graphics::unpacked.find(addr);
    if (it == graphics::unpacked.end()) return nullptr;
    *bytes = uint32_t(it->second.size());
    return it->second.data();
}

extern "C" int host_sheet(uint32_t addr) { return graphics::sheets.at(addr).id; }

extern "C" int host_picture(uint32_t map) { return graphics::picture_ids.at(map); }

extern "C" int host_sheet_ink(uint32_t addr, int colour) {
    auto key = std::make_pair(addr, colour);
    auto it = graphics::inked.find(key);
    if (it != graphics::inked.end()) return it->second;
    const graphics::Sheet &s = graphics::sheets.at(addr);
    std::vector<uint8_t> image(s.image);
    for (uint8_t &v : image)
        if (v && v <= 15) v = uint8_t(colour);
    int id = gfx_sheet(image.data(), s.w, int(image.size()) / s.w, s.cells.data(), int(s.cells.size() / 2));
    graphics::inked[key] = id;
    return id;
}

extern "C" int host_movie_frames(void) { return int(graphics::frames.size()); }

extern "C" const uint8_t *host_movie_frame(int n) { return graphics::frames[size_t(n)].data(); }
