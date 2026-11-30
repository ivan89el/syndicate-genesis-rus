/* Movies, from movie.s: the frames (gfx/intro/; in the ROM full and delta LZSS frames) copied into a
   512-tile bitmap at _objects, shown double-buffered on plane B. */
#include <string.h>
#include "sys.h"
#include "movie.h"

extern char objects[];
extern uint16_t screen_tile_base;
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
    for (i = 0; i < 0x4000; i += 2)
        gfx_tile_word((uint32_t)(tile << 5) + i, be16(p + i));
}

/* movie_open (004ECA): start the movie at addr (its frames are in gfx/intro/), frame 0 into _objects. */
void MovieOpen(uint32_t addr)
{
    memcpy(objects, host_movie_frame(0), 0x4000);
    movie_frame = 0;
}

/* movie_step (004EEE): the next frame into _objects; returns its number, -1 after the last. */
short MovieStep(void)
{
    if (movie_frame + 1 >= host_movie_frames())
        return -1;
    memcpy(objects, host_movie_frame(movie_frame + 1), 0x4000);
    return ++movie_frame;
}
