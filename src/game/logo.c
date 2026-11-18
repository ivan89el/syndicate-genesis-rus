/* The Electronic Arts logo, from tail_code.s: run once at boot with its own VDP set-up. The picture
   slides in by line scroll while three shapes (sprites over tiles built at start) are revealed in turn;
   any button ends it. Its data (ROM 0x30708-0x30B13) is in the extracted assets. The original's VDP
   writes are kept as they are, including the single-word address writes that keep the upper address bits
   of the command before (after a CRAM write they land in VRAM 0x1Cxx, not in the sprite table). */
#include <string.h>
#include "sys.h"

#define BAR_ROWS 0x30708 /* bars per row of a shape (9 bytes) */
#define BAR_EDGE 0x30711 /* edge offsets per step (27) */
#define BAR_LEAD 0x3072C /* lead-in lengths (9) */
#define BAR_TAIL 0x30735 /* tail lengths (9) */
#define PICTURE 0x3073E  /* unpacked size (little-endian word), 2 bytes, LZSS data */

/* The logo's RAM at 0xFFC000. */
static int16_t done, scroll, step, delay, shape;
static uint32_t pattern;
static uint16_t spr_y[3][18], spr_attr[3][18]; /* per shape: 0xFFC012/36, 0xFFC0A2/C6, 0xFFC05A/7E */
static uint32_t buf[3][0x240];                 /* 0xFFC0EA, 0xFFC9EA, 0xFFD2EA: 72 tiles each */
static uint8_t picture[0xC00];                 /* 0xFFDBEA */

/* logo_hspan (03026A): fill pixels x1 to x2 (16.16 fixed point) of the tile row at long index row of b
   with the pattern. */
static void hspan(uint32_t *b, int row, int32_t f1, int32_t f2)
{
    int16_t x1 = (int16_t)(f1 >> 16), x2 = (int16_t)(f2 >> 16), i1, i2;
    uint32_t first, last;
    if (f2 < f1)
        return;
    i2 = (int16_t)((x2 >> 3) * 8);
    last = pattern << (28 - (x2 & 7) * 4);
    i1 = (int16_t)((x1 >> 3) * 8);
    first = pattern >> ((x1 & 7) * 4);
    if (i1 == i2) {
        b[row + i1] = first & last;
        return;
    }
    b[row + i1] = first;
    for (i1 += 8; i1 != i2; i1 += 8)
        b[row + i1] = pattern;
    b[row + i2] = last;
}

/* logo_flash (0302B4): on step 0x18 colour c to CRAM 0x12 and a darker one (0xE86 as 0xE22) to CRAM 2. */
static void flash(uint16_t c)
{
    if (step != 0x18)
        return;
    vdp_ctrl_w32(0xC0120000);
    vdp_data_w16(c);
    vdp_ctrl_w32(0xC0020000);
    if (c == 0xE86)
        c = 0xE22;
    vdp_data_w16(c & 0x666);
}

/* logo_sprite_tiles (02FE38): n pairs of consecutive link words from l, then l and end (palette 3 size). */
static void sprite_links(int16_t n, uint16_t l, uint16_t end)
{
    l |= 0xC00;
    end |= 0xC00;
    for (; n > 0; n--) {
        vdp_data_w16(l++);
        vdp_data_w16(l++);
    }
    vdp_data_w16(l);
    vdp_data_w16(end);
}

/* logo_sprite_y (02FE16) / logo_sprite_y_centred (02FDEA): 9 word pairs a, b. */
static void sprite_pairs(int16_t a, int16_t b)
{
    int i;
    for (i = 0; i < 9; i++) {
        vdp_data_w16((uint16_t)a);
        vdp_data_w16((uint16_t)b);
    }
}

/* logo_draw_bars (0302E2): the bars of the shape being revealed into buf[2], left edge x1, right x2. */
static void draw_bars(int16_t x1, int16_t x2)
{
    uint32_t edge = BAR_EDGE, tail = BAR_TAIL;
    int16_t d7 = 0, n = 0;
    int r, i, row = 0;
    for (r = 0; r < 9; r++, row += 0x3A) {
        int16_t left = (int8_t)ROM8(BAR_ROWS + r);
        for (i = 5; i >= 0; i--, row++, left--) {
            pattern = 0xAAAAAAAA;
            if (n < 0x1B)
                d7 = (int8_t)ROM8(edge++);
            else if (n > 0x1B)
                d7 = (int8_t)-(int8_t)ROM8(--edge);
            x1 -= d7;
            x2 += d7;
            n++;
            if (left > 0) {
                int16_t a = x1;
                if (left == 1)
                    pattern = 0x33333333;
                if (i == 5) {
                    pattern = 0xDDDDDDDD;
                    if (a < 8)
                        a = 8;
                }
                hspan(buf[2], row, (int32_t)a << 16, (int32_t)x2 << 16);
            } else if (left == 0) {
                pattern = 0x33333333;
                hspan(buf[2], row, (int32_t)x1 << 16, (int32_t)(int16_t)((int8_t)ROM8(tail++) + x1) << 16);
            }
        }
    }
}

/* logo_frame (02FE5C): one frame. While scroll counts down from 150 the picture slides in (112 line pairs
   of horizontal scroll, the planes moving apart); every 2 frames a step of the current shape (0, 1, 2; 0x18
   steps): bars, colours and the shape's sprites sliding into place; after the third a pause of 0x50. */
static void logo_frame(void)
{
    static const uint16_t spr_vram[3] = {0x5C00, 0x5C90, 0x5D20};
    int16_t d1, d7;
    int i;

    if (done)
        return;
    if (scroll >= 0) {
        int16_t s = scroll--;
        vdp_ctrl_w32(0x60000000);
        for (i = 0; i < 0x70; i++) {
            vdp_data_w16((uint16_t)-s);
            vdp_data_w16(0x140);
            vdp_data_w16((uint16_t)s);
            vdp_data_w16(0x140);
        }
    }
    if (--delay >= 0)
        goto end;
    delay = 1;
    if (!step && scroll < 0) {
        done = 1;
        return;
    }
    d7 = ++step;
    vdp_ctrl_w32(0x49200001);
    for (i = 0; i < 0x240; i++)
        vdp_data_w32(buf[2][i]);
    if (d7 > 0x18) {
        step = 0;
        if (++shape > 2) {
            shape = 0;
            delay = 0x50;
        }
        goto end;
    }
    vdp_ctrl_w32(0x40000003);
    vdp_ctrl_w16(0x8F08);
    if (d7 < 0xD || d7 == 0x14) {
        /* colours per shape (CRAM address, value) on steps 7 and 0x14, then bit 12 of the attributes */
        static const uint16_t cols[2][3][6] = {
            {{0x0C, 0xA0, 0x08, 0xA0, 0x0A, 0x4E4}, {0x14, 0xA42, 0x1A, 0xA42, 0x06, 0xE86},
             {0x16, 0x8A, 0x1C, 0x8A, 0x04, 0xCE}},
            {{0x0C, 0x4E4, 0x08, 0x8E8, 0x0A, 0xA0}, {0x14, 0xE86, 0x1A, 0xECA, 0x06, 0xA42},
             {0x16, 0xCE, 0x1C, 0x8EE, 0x04, 0x8A}},
        };
        if (d7 == 7 || d7 == 0x14) {
            const uint16_t *c = cols[d7 == 0x14][shape];
            uint16_t prio = d7 == 7 ? 0x1000 : 0;
            for (i = 0; i < 6; i += 2) {
                vdp_ctrl_w32(0xC0000000 | (uint32_t)c[i] << 16);
                vdp_data_w16(c[i + 1]);
            }
            vdp_ctrl_w16((uint16_t)(spr_vram[shape] + 4));
            for (i = 0; i < 18; i++)
                vdp_data_w16((uint16_t)((spr_attr[shape][i] & 0xEFFF) | prio));
        }
        d1 = d7 < 0xD ? -1 : 1;
    } else
        d1 = 1;

    /* logo_shift_sprites (02FDC2): the 9 sprite pairs' y by a growing step */
    {
        int16_t d = (int16_t)(-4 * d1);
        vdp_ctrl_w16(spr_vram[shape]);
        for (i = 0; i < 18; i += 2, d += d1) {
            spr_y[shape][i] += d;
            vdp_data_w16(spr_y[shape][i]);
            spr_y[shape][i + 1] += d;
            vdp_data_w16(spr_y[shape][i + 1]);
        }
    }
    d1 = (int16_t)((uint16_t)d7 / 3);
    if (shape == 0) {
        int16_t y = (int16_t)(0x68 - d7), h = (int16_t)((0x20 - d1 * 4) >> 1);
        vdp_ctrl_w16(0x5C06);
        sprite_pairs((int16_t)(y + h + 0x80), (int16_t)(y + 0x20 - h + 0x80));
        vdp_ctrl_w16(0x5C02);
        sprite_links(d1, 1, 0);
        flash(0x4E4);
    } else if (shape == 2) {
        int16_t y = (int16_t)(0x98 + d7);
        vdp_ctrl_w16(0x5D26);
        sprite_pairs((int16_t)(y + 0x80), (int16_t)(y + 0xA0));
        vdp_ctrl_w16(0x5D1A);
        vdp_data_w16(0xC24);
        sprite_links(d1, 0x25, 0);
        flash(0xCE);
    } else {
        int16_t w;
        vdp_ctrl_w16(0x5C8A);
        vdp_data_w16(0xC12);
        sprite_links(d1, 0x13, 0);
        flash(0xE86);
        memset(buf[2], 0, sizeof buf[2]);
        w = (int16_t)(d1 * 2 + 4);
        if (w > 0x10)
            w = 0x10;
        w = (int16_t)(0x10 - w);
        draw_bars((int16_t)(0x20 + w), (int16_t)(0x1F - w));
    }
end:
    vdp_ctrl_w16(0x8F02);
}

/* logo_sprite_column (030224): the 18 sprites of a shape (9 rows of 2, 4 cells wide, 6 lines apart),
   links from *link (the last one end), tiles 0x201 + tile, at x, y. */
static void sprite_column(int s, uint16_t *link, int16_t x, int16_t y, uint16_t tile, uint16_t end)
{
    int i;
    for (i = 0; i < 18; i++) {
        if (i == 17)
            *link = end;
        spr_y[s][i] = (uint16_t)(0x80 + y);
        vdp_data_w16(spr_y[s][i]);
        vdp_data_w16((uint16_t)(0xC00 | (*link)++));
        spr_attr[s][i] = (uint16_t)(0x8201 + tile);
        tile += 4;
        vdp_data_w16(spr_attr[s][i]);
        vdp_data_w16((uint16_t)(0x80 + x + (i & 1) * 0x20));
        if (i & 1)
            y += 6;
    }
}

/* logo_unpack (03067A): LZSS with a 4 KB window of spaces from 0xFEE: n bytes from src to dst. */
static void logo_unpack(uint32_t src, uint8_t *dst, uint32_t n)
{
    uint8_t win[0x1000];
    uint16_t r = 0xFEE, flags = 0;
    int bits = 0;
    memset(win, 0x20, sizeof win);
    for (;;) {
        if (!bits--) {
            flags = ROM8(src++);
            bits = 7;
        }
        if (flags & 1) {
            uint8_t b = ROM8(src++);
            flags >>= 1;
            *dst++ = b;
            if (!--n)
                return;
            win[r] = b;
            r = (r + 1) & 0xFFF;
        } else {
            uint16_t pos = ROM8(src), k;
            uint8_t hi = ROM8(src + 1);
            src += 2;
            flags >>= 1;
            pos |= (uint16_t)((hi & 0xF0) << 4);
            for (k = (hi & 0xF) + 3; k; k--) {
                uint8_t b = win[pos];
                pos = (pos + 1) & 0xFFF;
                *dst++ = b;
                if (!--n)
                    return;
                win[r] = b;
                r = (r + 1) & 0xFFF;
            }
        }
    }
}

/* logo_build_tiles (030428): the shapes' bar tiles (colours 4-6) and outlines, their sprites, the logo
   picture (palette, tiles, map into plane A) and the scroll-in. */
static void build_tiles(void)
{
    uint16_t link = 1, rows, cols, tiles, t;
    int32_t x1 = 0x200000, x2 = 0x200000, x3 = 0x200000;
    uint32_t lead = BAR_LEAD, cell = 0;
    int r, i, k, row;

    vdp_data_w16(0);
    vdp_data_w16(0);
    for (r = 0; r < 9; r++) {
        int n = ROM8(BAR_ROWS + r), b;
        uint32_t c = 0;
        for (b = 0; b < n; b++) {
            c = b ? 0x66666666 : 0x44444444;
            for (k = 0; k < 8; k++) {
                if (b == n - 1 && c != 0x44444444)
                    c = 0x55555555;
                buf[0][(cell + b * 4 + k * 0x20) / 4] = c;
            }
        }
        if (r == 8)
            break;
        buf[0][(cell + n * 4) / 4] = 0x55555555;
        buf[0][(cell + n * 4 + 0x20) / 4] = 0x55555555;
        cell += 0x100;
    }
    vdp_ctrl_w32(0x40200001);
    for (i = 0; i < 0x240; i++)
        vdp_data_w32(buf[0][i]);

    for (r = 0, row = 2; r < 9; r++, row += 0x3A) {
        int16_t left = (int8_t)ROM8(BAR_ROWS + r);
        for (i = 5; i >= 0; i--, row++, left--) {
            pattern = 0xBBBBBBBB;
            if (left > 0) {
                if (left == 1)
                    pattern = 0x22222222;
                if (i == 5)
                    pattern = 0xEEEEEEEE;
                hspan(buf[1], row, x1, x2);
            }
            if (left == 0) {
                uint8_t l;
                pattern = 0x22222222;
                if ((l = ROM8(lead++)))
                    hspan(buf[1], row, x1, x1 + ((int32_t)l << 16));
                hspan(buf[1], row, x3, x2);
            }
            x1 -= 0x97B4;
            x2 += 0x97B4;
            x3 += 0x4BDA;
        }
    }
    vdp_ctrl_w32(0x52200001);
    for (i = 0; i < 0x240; i++)
        vdp_data_w32(buf[1][i]);

    vdp_ctrl_w32(0x5C000003);
    sprite_column(0, &link, 0x50, 0x48, 0, 0x12);
    sprite_column(1, &link, 0x88, 0x48, 0x48, 0x24);
    sprite_column(2, &link, 0xB0, 0x46, 0x90, 0);

    logo_unpack(PICTURE + 4, picture, (uint32_t)(ROM8(PICTURE + 1) << 8 | ROM8(PICTURE)));
    tiles = be16(picture);
    rows = be16(picture + 2);
    cols = be16(picture + 4);
    vdp_ctrl_w32(0xC0000000);
    for (i = 0; i < 16; i++)
        vdp_data_w16(be16(picture + 6 + i * 2));
    vdp_ctrl_w32(0x40200000);
    for (i = 0; i < tiles * 16; i++)
        vdp_data_w16(be16(picture + 0x26 + i * 2));
    vdp_ctrl_w32(0x40000002);
    t = 0x8001;
    for (r = 0; r < rows; r++) {
        vdp_ctrl_w16((uint16_t)(0x720C + r * 0x100));
        for (i = 0; i < cols; i++)
            vdp_data_w16(t++);
    }
    vdp_ctrl_w16(0x7044);
    vdp_data_w16(t++);
    vdp_data_w16(t++);
    vdp_ctrl_w16(0x7144);
    vdp_data_w16(t++);
    vdp_data_w16(t++);
    vdp_ctrl_w16(0x710C);
    vdp_data_w16(t++);
    vdp_data_w16(t++);
    vdp_ctrl_w16(0x7136);
    vdp_data_w16(t);
    scroll = 0x96;
}

/* logo_init (03038A): clear RAM, the VDP registers for the logo (H40, planes at 0xA000, sprites 0xDC00,
   line scroll), clear VRAM, then build_tiles (it starts with VSRAM 0). */
static void logo_init(void)
{
    static const uint16_t regs[] = {0x8004, 0x8134, 0x8228, 0x8330, 0x8405, 0x856E, 0x8700, 0x8B03,
                                    0x9003, 0x8C81, 0x8D08, 0x8F02, 0x9100, 0x9200, 0x8A01};
    unsigned i;
    done = scroll = step = delay = shape = 0;
    pattern = 0;
    memset(spr_y, 0, sizeof spr_y);
    memset(spr_attr, 0, sizeof spr_attr);
    memset(buf, 0, sizeof buf);
    memset(ram, 0, 0x3FF7 * 4);
    for (i = 0; i < sizeof regs / sizeof regs[0]; i++)
        vdp_ctrl_w16(regs[i]);
    vdp_ctrl_w32(0x40000000);
    for (i = 0; i < 0x4000; i++)
        vdp_data_w32(0);
    vdp_ctrl_w32(0x40000010);
    build_tiles();
    vdp_ctrl_w32(0x60000000);
}

/* logo_intro (02FCAC): logo_init, display on, then a logo_frame per VBlank until a button is pressed on
   either pad or it ends; logo_exit (0x30B14): wait a frame, read CRAM into the palette and fade out. */
void logo_intro(void)
{
    logo_init();
    vdp_ctrl_w16(0x8174);
    for (;;) {
        host_frame();
        if ((host_buttons(0) | host_buttons(1)) & 0xFF)
            break;
        logo_frame();
        if (done)
            break;
    }
    WaitFrame();
    read_cram();
    fade_to_black();
}
