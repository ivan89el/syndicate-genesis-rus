/* The Electronic Arts logo, from tail_code.s: run once at boot with its own VDP set-up. The picture
   slides in by line scroll while three shapes (sprites over tiles built at start) are revealed in turn;
   any button ends it. Its data (ROM 0x30708-0x30B13) is in the extracted assets. Planes A and B share
   their cells (B is scrolled out of view), 128x32 cells. The original's sprite table writes use
   single-word addresses that keep the upper address bits of the command before: after a CRAM write they
   land in tile data at 0x1Cxx instead (put()). */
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
static int16_t line_hs[2][224];                /* the line scroll table */

/* Port: the shapes' sprites come from a sprite sheet of their tiles (tiles 0x201 on: buf[0], buf[2],
   buf[1]), a sprite (4 tiles) a row. */
static int sheet = -1;
static uint8_t sheet_pix[32 * 54 * 8];

static void sheet_from(int part, const uint32_t *b)
{
    int t, y, x;
    for (t = 0; t < 72; t++)
        for (y = 0; y < 8; y++)
            for (x = 0; x < 8; x++)
                sheet_pix[((part * 18 + t / 4) * 8 + y) * 32 + (t & 3) * 8 + x] = (uint8_t)(b[t * 8 + y] >> (28 - x * 4) & 0xF);
}

/* Sprite table writes: offset, bytes between words, into tile data 0x1C00 on instead. */
static uint16_t cur;
static unsigned stride = 2;
static int to_tiles;

static void put(uint16_t v)
{
    if (to_tiles)
        gfx_tile_word((uint32_t)(0x1C00 + cur), v);
    else
        ((uint16_t *)gfx_sprite_table())[(cur >> 1) % (80 * 4)] = v;
    cur += stride;
}

static void colour(uint16_t cram, uint16_t c)
{
    gfx_palette[(cram >> 1) & 0x3F] = c & 0xEEE;
    to_tiles = 1;
}

/* A cell into both planes at plane offset ofs. */
static void put_cell(uint16_t ofs, uint16_t c)
{
    gfx_put(LAYER_A, (ofs & 0xFF) >> 1, ofs >> 8, c);
    gfx_put(LAYER_B, (ofs & 0xFF) >> 1, ofs >> 8, c);
}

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
    colour(0x12, c);
    if (c == 0xE86)
        c = 0xE22;
    colour(0x02, c & 0x666);
}

/* logo_sprite_tiles (02FE38): n pairs of consecutive link words from l, then l and end (palette 3 size). */
static void sprite_links(int16_t n, uint16_t l, uint16_t end)
{
    l |= 0xC00;
    end |= 0xC00;
    for (; n > 0; n--) {
        put(l++);
        put(l++);
    }
    put(l);
    put(end);
}

/* logo_sprite_y (02FE16) / logo_sprite_y_centred (02FDEA): 9 word pairs a, b. */
static void sprite_pairs(int16_t a, int16_t b)
{
    int i;
    for (i = 0; i < 9; i++) {
        put((uint16_t)a);
        put((uint16_t)b);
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
    static const uint16_t spr_vram[3] = {0x000, 0x090, 0x120};  /* sprite table offsets of the shapes */
    int16_t d1, d7;
    int i;

    if (done)
        return;
    to_tiles = 0;
    if (scroll >= 0) {
        int16_t s = scroll--;
        for (i = 0; i < 0x70; i++) {
            line_hs[0][i * 2] = (int16_t)-s;
            line_hs[1][i * 2] = 0x140;
            line_hs[0][i * 2 + 1] = s;
            line_hs[1][i * 2 + 1] = 0x140;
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
    sheet_from(1, buf[2]);
    gfx_sheet_pixels(sheet, sheet_pix);
    if (d7 > 0x18) {
        step = 0;
        if (++shape > 2) {
            shape = 0;
            delay = 0x50;
        }
        goto end;
    }
    stride = 8;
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
            for (i = 0; i < 6; i += 2)
                colour(c[i], c[i + 1]);
            cur = (uint16_t)(spr_vram[shape] + 4);
            for (i = 0; i < 18; i++)
                put((uint16_t)((spr_attr[shape][i] & 0xEFFF) | prio));
        }
        d1 = d7 < 0xD ? -1 : 1;
    } else
        d1 = 1;

    /* logo_shift_sprites (02FDC2): the 9 sprite pairs' y by a growing step */
    {
        int16_t d = (int16_t)(-4 * d1);
        cur = spr_vram[shape];
        for (i = 0; i < 18; i += 2, d += d1) {
            spr_y[shape][i] += d;
            put(spr_y[shape][i]);
            spr_y[shape][i + 1] += d;
            put(spr_y[shape][i + 1]);
        }
    }
    d1 = (int16_t)((uint16_t)d7 / 3);
    if (shape == 0) {
        int16_t y = (int16_t)(0x68 - d7), h = (int16_t)((0x20 - d1 * 4) >> 1);
        cur = 6;
        sprite_pairs((int16_t)(y + h + 0x80), (int16_t)(y + 0x20 - h + 0x80));
        cur = 2;
        sprite_links(d1, 1, 0);
        flash(0x4E4);
    } else if (shape == 2) {
        int16_t y = (int16_t)(0x98 + d7);
        cur = 0x126;
        sprite_pairs((int16_t)(y + 0x80), (int16_t)(y + 0xA0));
        cur = 0x11A;
        put(0xC24);
        sprite_links(d1, 0x25, 0);
        flash(0xCE);
    } else {
        int16_t w;
        cur = 0x8A;
        put(0xC12);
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
    stride = 2;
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
        put(spr_y[s][i]);
        put((uint16_t)(0xC00 | (*link)++));
        spr_attr[s][i] = (uint16_t)(0x8201 + tile);
        tile += 4;
        put(spr_attr[s][i]);
        put((uint16_t)(0x80 + x + (i & 1) * 0x20));
        if (i & 1)
            y += 6;
    }
}

/* logo_unpack (03067A): the picture's n unpacked bytes (the LZSS data is in gfx/logo.png). */
static void logo_unpack(uint8_t *dst, uint32_t n)
{
    uint32_t size;
    const uint8_t *g = host_unpacked(PICTURE, &size);
    memcpy(dst, g, n < size ? n : size);
}

/* logo_build_tiles (030428): the shapes' bar tiles (colours 4-6) and outlines, their sprites, the logo
   picture (palette, tiles, map into plane A) and the scroll-in. */
static void build_tiles(void)
{
    uint16_t link = 1, rows, cols, tiles, t;
    int32_t x1 = 0x200000, x2 = 0x200000, x3 = 0x200000;
    uint32_t lead = BAR_LEAD, cell = 0;
    int r, i, k, row;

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
    sheet_from(0, buf[0]);
    sheet_from(1, buf[2]);
    sheet_from(2, buf[1]);
    if (sheet < 0) {
        static int16_t cells[216 * 2];
        for (i = 0; i < 216; i++) {
            cells[i * 2] = (int16_t)(i & 3);
            cells[i * 2 + 1] = (int16_t)(i >> 2);
        }
        sheet = gfx_sheet(sheet_pix, 32, 54 * 8, cells, 216);
    } else
        gfx_sheet_pixels(sheet, sheet_pix);
    for (i = 0; i < GFX_SPRITES; i++) {
        gfx_sprite_table_src()[i].sheet = (int16_t)(i < 54 ? sheet : -1);
        gfx_sprite_table_src()[i].index = (uint16_t)(i * 4);
    }

    cur = 0;
    sprite_column(0, &link, 0x50, 0x48, 0, 0x12);
    sprite_column(1, &link, 0x88, 0x48, 0x48, 0x24);
    sprite_column(2, &link, 0xB0, 0x46, 0x90, 0);

    logo_unpack(picture, (uint32_t)(ROM8(PICTURE + 1) << 8 | ROM8(PICTURE)));
    tiles = be16(picture);
    rows = be16(picture + 2);
    cols = be16(picture + 4);
    for (i = 0; i < 16; i++)
        gfx_palette[i] = be16(picture + 6 + i * 2) & 0xEEE;
    for (i = 0; i < tiles * 16; i++)
        gfx_tile_word(0x20 + i * 2, be16(picture + 0x26 + i * 2));
    /* the cells at plane offsets 0x120C + r * 0x100 (the planes at VRAM 0xA000), then 7 more */
    t = 0x8001;
    for (r = 0; r < rows; r++)
        for (i = 0; i < cols; i++)
            put_cell((uint16_t)(0x120C + r * 0x100 + i * 2), t++);
    put_cell(0x1044, t++);
    put_cell(0x1046, t++);
    put_cell(0x1144, t++);
    put_cell(0x1146, t++);
    put_cell(0x110C, t++);
    put_cell(0x110E, t++);
    put_cell(0x1136, t);
    scroll = 0x96;
}

/* logo_init (03038A): clear RAM, the logo's display set-up (display off, no HBlank interrupt, H40, both
   planes 128x32 sharing their cells, line scroll, no window), clear VRAM, then build_tiles. */
static void logo_init(void)
{
    done = scroll = step = delay = shape = 0;
    pattern = 0;
    memset(spr_y, 0, sizeof spr_y);
    memset(spr_attr, 0, sizeof spr_attr);
    memset(buf, 0, sizeof buf);
    memset(line_hs, 0, sizeof line_hs);
    memset(ram, 0, 0x3FF7 * 4);
    gfx_hint(-1);
    gfx_display(0);
    gfx_layer_size(LAYER_A, 128, 32);
    gfx_layer_size(LAYER_B, 128, 32);
    gfx_scroll(LAYER_A, 0, 0);
    gfx_scroll(LAYER_B, 0, 0);
    gfx_line_scroll(line_hs[0], line_hs[1], 224);
    gfx_window(LAYER_W, 28);
    gfx_backdrop(0);
    gfx_shadow(0);
    gfx_tiles_clear();
    memset(gfx_sprite_table(), 0, 80 * sizeof(struct gfx_sprite));
    stride = 2;
    to_tiles = 0;
    build_tiles();
}

/* logo_intro (02FCAC): logo_init, display on, then a logo_frame per VBlank until a button is pressed on
   either pad or it ends; logo_exit (0x30B14): wait a frame, read CRAM into the palette and fade out. */
void logo_intro(void)
{
    logo_init();
    gfx_display(1);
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
