// Mega Drive VDP: the register/address protocol, VRAM/CRAM/VSRAM, DMA (68k transfer, fill, copy)
// and a per-line renderer (planes, window, sprites with link list and masking, priority,
// shadow/highlight). DMA is instant, so the status register never reports it busy.
#include "vdp.h"

#include <cstring>

uint8_t vdp_vram[0x10000];
uint16_t vdp_cram[64];
uint16_t vdp_vsram[40];
uint8_t vdp_regs[24];

static uint16_t addr;
static uint8_t code;
static bool pending;
static bool fill_pending;

void vdp_reset() {
    std::memset(vdp_vram, 0, sizeof vdp_vram);
    std::memset(vdp_cram, 0, sizeof vdp_cram);
    std::memset(vdp_vsram, 0, sizeof vdp_vsram);
    std::memset(vdp_regs, 0, sizeof vdp_regs);
    addr = 0;
    code = 0;
    pending = fill_pending = false;
}

static unsigned inc() { return vdp_regs[15]; }

static void write_word(uint16_t v) {
    switch (code & 0xF) {
    case 1: {
        uint16_t a = addr;
        if (a & 1) v = uint16_t(v << 8 | v >> 8);
        vdp_vram[a & 0xFFFE] = uint8_t(v >> 8);
        vdp_vram[a | 1] = uint8_t(v);
        break;
    }
    case 3: vdp_cram[(addr >> 1) & 0x3F] = v & 0xEEE; break;
    case 5:
        if (((addr >> 1) & 0x3F) < 40) vdp_vsram[(addr >> 1) & 0x3F] = v & 0x7FF;
        break;
    }
    addr = uint16_t(addr + inc());
}

static unsigned dma_len() {
    unsigned n = vdp_regs[19] | vdp_regs[20] << 8;
    return n ? n : 0x10000;
}

static void dma_68k() {
    uint32_t src = (vdp_regs[21] | vdp_regs[22] << 8 | (vdp_regs[23] & 0x7F) << 16) << 1;
    unsigned n = dma_len();
    for (unsigned i = 0; i < n; i++) {
        write_word(bus_read16(src));
        // the source wraps inside its 128 KB block
        src = (src & 0xFE0000) | ((src + 2) & 0x1FFFF);
    }
    uint32_t s = src >> 1;
    vdp_regs[21] = uint8_t(s);
    vdp_regs[22] = uint8_t(s >> 8);
    vdp_regs[19] = vdp_regs[20] = 0;
}

static void dma_copy() {
    uint16_t src = uint16_t(vdp_regs[21] | vdp_regs[22] << 8);
    unsigned n = dma_len();
    for (unsigned i = 0; i < n; i++) {
        vdp_vram[addr] = vdp_vram[src];
        src++;
        addr = uint16_t(addr + inc());
    }
    vdp_regs[21] = uint8_t(src);
    vdp_regs[22] = uint8_t(src >> 8);
    vdp_regs[19] = vdp_regs[20] = 0;
}

void vdp_ctrl_w16(uint16_t v) {
    if (pending) {
        addr = uint16_t((addr & 0x3FFF) | (v & 3) << 14);
        code = uint8_t((code & 3) | ((v >> 2) & 0x3C));
        pending = false;
        if ((code & 0x20) && (vdp_regs[1] & 0x10)) {
            switch (vdp_regs[23] >> 6) {
            case 2: fill_pending = true; break;
            case 3: dma_copy(); break;
            default: dma_68k(); break;
            }
        }
        return;
    }
    if ((v & 0xC000) == 0x8000) {
        unsigned r = (v >> 8) & 0x1F;
        if (r < 24) vdp_regs[r] = uint8_t(v);
        return;
    }
    addr = uint16_t((addr & 0xC000) | (v & 0x3FFF));
    code = uint8_t((code & 0x3C) | v >> 14);
    pending = true;
}

void vdp_ctrl_w32(uint32_t v) {
    vdp_ctrl_w16(uint16_t(v >> 16));
    vdp_ctrl_w16(uint16_t(v));
}

void vdp_data_w16(uint16_t v) {
    pending = false;
    if (fill_pending) {
        fill_pending = false;
        write_word(v);
        unsigned n = dma_len();
        for (unsigned i = 0; i < n; i++) {
            vdp_vram[addr ^ 1] = uint8_t(v >> 8);
            addr = uint16_t(addr + inc());
        }
        vdp_regs[19] = vdp_regs[20] = 0;
        return;
    }
    write_word(v);
}

void vdp_data_w32(uint32_t v) {
    vdp_data_w16(uint16_t(v >> 16));
    vdp_data_w16(uint16_t(v));
}

uint16_t vdp_data_r16() {
    pending = false;
    uint16_t v = 0;
    switch (code & 0xF) {
    case 0: v = uint16_t(vdp_vram[addr & 0xFFFE] << 8 | vdp_vram[addr | 1]); break;
    case 8: v = vdp_cram[(addr >> 1) & 0x3F]; break;
    case 4: v = ((addr >> 1) & 0x3F) < 40 ? vdp_vsram[(addr >> 1) & 0x3F] : 0; break;
    }
    addr = uint16_t(addr + inc());
    return v;
}

uint32_t vdp_data_r32() {
    uint32_t hi = vdp_data_r16();
    return hi << 16 | vdp_data_r16();
}

uint16_t vdp_status() {
    pending = false;
    return 0x3400; // FIFO empty, not in VBlank, no DMA, NTSC
}

int vdp_width() { return (vdp_regs[12] & 0x81) ? 320 : 256; }
int vdp_height() { return (vdp_regs[1] & 0x08) ? 240 : 224; }

// ---- renderer ----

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
    uint16_t c = vdp_cram[idx & 0x3F];
    uint32_t r = rgb[mode][(c >> 1) & 7], g = rgb[mode][(c >> 5) & 7], b = rgb[mode][(c >> 9) & 7];
    return 0xFF000000u | r << 16 | g << 8 | b;
}

// pixel: bits 0-5 colour, bit 6 priority; 0 in the colour bits = transparent
static inline uint8_t tile_pixel(uint16_t entry, unsigned px, unsigned py) {
    if (entry & 0x0800) px = 7 - px;
    if (entry & 0x1000) py = 7 - py;
    uint32_t a = ((entry & 0x7FF) << 5) + py * 4 + (px >> 1);
    uint8_t b = vdp_vram[a & 0xFFFF];
    unsigned c = (px & 1) ? (b & 0xF) : (b >> 4);
    if (!c) return 0;
    return uint8_t(c | ((entry >> 9) & 0x30) | ((entry >> 9) & 0x40));
}

static unsigned plane_cells(unsigned bits) { return bits == 0 ? 32 : bits == 1 ? 64 : bits == 3 ? 128 : 32; }

static void render_plane(uint8_t *line, int y, int width, bool plane_b, const bool *in_window) {
    unsigned pw = plane_cells(vdp_regs[16] & 3), ph = plane_cells((vdp_regs[16] >> 4) & 3);
    uint32_t base = plane_b ? (vdp_regs[4] & 7) << 13 : (vdp_regs[2] & 0x38) << 10;
    uint32_t hs = (vdp_regs[13] & 0x3F) << 10;
    unsigned hline = 0;
    switch (vdp_regs[11] & 3) {
    case 2: hline = y & ~7; break;
    case 3: hline = y; break;
    }
    uint32_t ha = hs + hline * 4 + (plane_b ? 2 : 0);
    int hscroll = (vdp_vram[ha & 0xFFFF] << 8 | vdp_vram[(ha + 1) & 0xFFFF]) & 0x3FF;
    bool col_vs = vdp_regs[11] & 4;
    for (int x = 0; x < width; x++) {
        if (in_window && in_window[x]) continue;
        unsigned vs = vdp_vsram[(col_vs ? (x >> 4) * 2 : 0) + (plane_b ? 1 : 0)] & 0x3FF;
        unsigned px = unsigned(x - hscroll) & (pw * 8 - 1);
        unsigned py = unsigned(y + vs) & (ph * 8 - 1);
        uint32_t ea = base + ((py >> 3) * pw + (px >> 3)) * 2;
        uint16_t entry = uint16_t(vdp_vram[ea & 0xFFFF] << 8 | vdp_vram[(ea + 1) & 0xFFFF]);
        line[x] = tile_pixel(entry, px & 7, py & 7);
    }
}

static void render_window(uint8_t *line, int y, int width, const bool *in_window) {
    bool h40 = width == 320;
    uint32_t base = (vdp_regs[3] & (h40 ? 0x3C : 0x3E)) << 10;
    unsigned pw = h40 ? 64 : 32;
    for (int x = 0; x < width; x++) {
        if (!in_window[x]) continue;
        uint32_t ea = base + ((y >> 3) * pw + (x >> 3)) * 2;
        uint16_t entry = uint16_t(vdp_vram[ea & 0xFFFF] << 8 | vdp_vram[(ea + 1) & 0xFFFF]);
        line[x] = tile_pixel(entry, x & 7, y & 7);
    }
}

static void render_sprites(uint8_t *line, int y, int width) {
    bool h40 = width == 320;
    uint32_t sat = (vdp_regs[5] & (h40 ? 0x7E : 0x7F)) << 9;
    unsigned max_sprites = h40 ? 80 : 64, per_line = h40 ? 20 : 16, max_px = h40 ? 320 : 256;
    unsigned n = 0, link = 0, on_line = 0, pixels = 0;
    bool seen_nonzero = false, masked = false;
    std::memset(line, 0, size_t(width));
    do {
        uint32_t e = (sat + link * 8) & 0xFFFF;
        auto w = [&](unsigned o) { return unsigned(vdp_vram[(e + o) & 0xFFFF] << 8 | vdp_vram[(e + o + 1) & 0xFFFF]); };
        int sy = int(w(0) & 0x1FF) - 128;
        unsigned size = vdp_vram[(e + 2) & 0xFFFF];
        link = vdp_vram[(e + 3) & 0xFFFF] & 0x7F;
        uint16_t attr = uint16_t(w(4));
        int sx = int(w(6) & 0x1FF) - 128;
        unsigned cw = ((size >> 2) & 3) + 1, ch = (size & 3) + 1;
        if (y >= sy && y < sy + int(ch * 8)) {
            if (++on_line > per_line) break;
            if (sx == -128) {
                if (seen_nonzero) masked = true;
            } else
                seen_nonzero = true;
            int row = y - sy;
            if (attr & 0x1000) row = int(ch * 8) - 1 - row;
            for (unsigned c = 0; c < cw * 8; c++) {
                if (pixels++ >= max_px) break;
                if (masked) continue;
                int x = sx + int(c);
                if (x < 0 || x >= width) continue;
                unsigned col = (attr & 0x0800) ? cw * 8 - 1 - c : c;
                uint16_t tile = uint16_t((attr & 0x7FF) + (col >> 3) * ch + (row >> 3));
                uint8_t p = tile_pixel(uint16_t((attr & 0xE000) | (tile & 0x7FF)), col & 7, unsigned(row) & 7);
                if (p && !(line[x] & 0x3F)) line[x] = p;
            }
            if (pixels >= max_px) break;
        }
    } while (link && ++n < max_sprites);
}

void vdp_render(uint32_t *out, int pitch, void (*hint)(void)) {
    static bool levels = false;
    if (!levels) {
        init_levels();
        levels = true;
    }
    int width = vdp_width(), height = vdp_height();
    bool display = vdp_regs[1] & 0x40;
    bool sh = vdp_regs[12] & 0x08;
    int hcount = vdp_regs[10];
    uint8_t a[320], b[320], s[320];
    bool win[320];
    for (int y = 0; y < height; y++) {
        uint32_t *o = out + y * pitch;
        if (hcount-- == 0) {
            hcount = vdp_regs[10];
            if ((vdp_regs[0] & 0x10) && hint) hint();
        }
        if (!display) {
            for (int x = 0; x < width; x++) o[x] = colour(vdp_regs[7], 0);
            continue;
        }
        // window area: whole line by the vertical position, else columns by the horizontal one
        unsigned vp = (vdp_regs[18] & 0x1F) * 8, hp = (vdp_regs[17] & 0x1F) * 16;
        bool vwin = (vdp_regs[18] & 0x80) ? y >= int(vp) : y < int(vp);
        bool any_win = false;
        for (int x = 0; x < width; x++) {
            bool hwin = (vdp_regs[17] & 0x80) ? x >= int(hp) : x < int(hp);
            win[x] = vwin || hwin;
            any_win |= win[x];
        }
        std::memset(a, 0, sizeof a);
        render_plane(b, y, width, true, nullptr);
        render_plane(a, y, width, false, any_win ? win : nullptr);
        if (any_win) render_window(a, y, width, win);
        render_sprites(s, y, width);
        for (int x = 0; x < width; x++) {
            uint8_t pa = a[x], pb = b[x], ps = s[x];
            unsigned c = vdp_regs[7] & 0x3F;
            if (pb & 0x3F) c = pb;
            if ((pa & 0x3F) && ((pa & 0x40) || !(c & 0x40))) c = pa;
            bool spr = false;
            if ((ps & 0x3F) && ((ps & 0x40) || !(c & 0x40))) {
                c = ps;
                spr = true;
            }
            int mode = 0;
            if (sh) {
                bool hi = ((pa | pb) & 0x40) != 0;
                mode = hi ? 0 : 1;
                if (spr && (ps & 0x3F) == 0x3E) { // highlight operator
                    c = (pa & 0x3F) && ((pa & 0x40) || !(pb & 0x40)) ? pa : (pb & 0x3F) ? pb : vdp_regs[7];
                    mode = mode == 1 ? 0 : 2;
                } else if (spr && (ps & 0x3F) == 0x3F) { // shadow operator
                    c = (pa & 0x3F) && ((pa & 0x40) || !(pb & 0x40)) ? pa : (pb & 0x3F) ? pb : vdp_regs[7];
                    mode = 1;
                } else if (spr && (ps & 0x40))
                    mode = 0;
                else if (spr && (ps & 0x0F) == 0x0E)
                    mode = 0;
            }
            o[x] = colour(c, mode);
        }
    }
}
