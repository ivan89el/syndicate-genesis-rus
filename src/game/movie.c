/* Movies, from movie.s: full frames (LZSS) and delta frames (LZSS bytes XORed into the frame, a 0 byte
   followed by a skip count) decoded into a 512-tile bitmap at _objects, shown double-buffered on plane B. */
#include <string.h>
#include "sys.h"
#include "movie.h"

extern char objects[];
extern uint16_t screen_tile_base;
extern uint32_t movie_ptr, movie_end;
extern short movie_frame;

/* Map a 32x16-cell picture at cell 4, 2 with tiles numbered down the columns from tile. */
static void map_picture(uint16_t tile)
{
    uint16_t *col = tile_buf2 + 0x148 / 2;
    int x, y;
    for (x = 0; x < 32; x++, col++)
        for (y = 0; y < 16; y++)
            col[y * 40] = tile++;
}

/* movie_init (004DC8): reserve 0x400 tiles and map two copies of the picture on plane B (the second 0x200
   tiles on and 32 rows lower) for double buffering. */
void MovieInit(void)
{
    ClearPlaneBuf(1);
    screen_tile_base = vram_alloc(0x400);
    map_picture(screen_tile_base + 0x4000);
    UploadPlane(1);
    map_picture(screen_tile_base + 0x4200);
    dma_plane_rows(tile_buf2, (uint16_t)((0x4000 | plane_b_attr) + (plane_pitch << 5)), 24, plane_pitch);
}

/* movie_show (004E4E): copy the frame bitmap to the copy not on screen and flip vscroll_b by 256 lines. */
void MovieShow(void)
{
    uint16_t tile = screen_tile_base;
    const uint8_t *p = (const uint8_t *)objects;
    int i;

    vscroll_b ^= 0x100;
    if (vscroll_b & 0x100)
        tile += 0x200;
    vdp_ctrl_w16(0x8F02);
    vdp_ctrl_w32(vdp_vram_write((uint16_t)(tile << 5)));
    for (i = 0; i < 0x4000; i += 2)
        vdp_data_w16(be16(p + i));
}

static void out_mem(void *ctx, uint8_t b)
{
    uint8_t **d = ctx;
    *(*d)++ = b;
}

/* movie_key_frame (004F3A): unpack the full frame (word length, LZSS) into _objects. */
static const uint8_t *key_frame(const uint8_t *src)
{
    uint8_t *dst = (uint8_t *)objects;
    return lzss_decode(src + 2, be16(src), 1, out_mem, &dst);
}

static uint32_t align2(const uint8_t *p)
{
    return (A68(p) + 1) & ~1u;
}

/* movie_open (004ECA): start the movie at addr (long length, then the frames). */
void MovieOpen(uint32_t addr)
{
    const uint8_t *p = P68(addr);
    movie_end = addr + 4 + be32(p);
    movie_ptr = align2(key_frame(p + 4));
    movie_frame = 0;
}

struct delta {
    uint8_t *dst;
    int skip;
};

static void out_delta(void *ctx, uint8_t b)
{
    struct delta *d = ctx;
    if (d->skip) {
        d->dst += b;
        d->skip = 0;
    } else if (!b)
        d->skip = 1;
    else
        *d->dst++ ^= b;
}

/* movie_delta_frame (004F48): word start offset, word length, LZSS bytes (window kept from the last
   frame): each byte is XORed into the frame; a 0 makes the next byte a count of bytes left as they are. */
static const uint8_t *delta_frame(const uint8_t *src)
{
    struct delta d;
    d.dst = (uint8_t *)objects + be16(src);
    d.skip = 0;
    return lzss_decode(src + 4, (uint32_t)(int16_t)be16(src + 2), 0, out_delta, &d);
}

/* movie_step (004EEE): decode the next frame; returns its number, -1 after the last. */
short MovieStep(void)
{
    const uint8_t *p;
    if (movie_ptr >= movie_end)
        return -1;
    p = P68(movie_ptr);
    if (be16(p) == 0xFFFF)
        movie_ptr = align2(key_frame(p + 2));
    else
        movie_ptr = align2(delta_frame(p));
    return ++movie_frame;
}
