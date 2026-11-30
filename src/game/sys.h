/* System layer (system.s, gfx.s): VDP access, DMA queue, palettes, fades, sprites, text, LZSS, pads,
   interrupts. RAM variables used by it. */
#ifndef SYS_H
#define SYS_H

#include "../port.h"

#pragma pack(push, 2)

/* Sprite attribute table entry as the VDP takes it. */
struct hw_sprite {
    uint16_t y;
    uint16_t size_link;     /* size << 8 | link */
    uint16_t attr;
    uint16_t x;
};

/* Queued VRAM transfer (vdp_queue, 0xFFFFCC70-0xFFFFCD38). */
struct dma_entry {
    uint32_t src;           /* 68000 address */
    uint32_t cmd;           /* VDP command, second word << 16 | first word */
    uint16_t words;
};

/* Per-font state at the font descriptor address - 0x3978 (0xFFFFCD64 + 6 * font). */
struct font_state {
    uint16_t attr;          /* tile attribute added to each glyph */
    uint16_t attr1;         /* attribute for colour code 1 */
    uint16_t attr2;         /* attribute for colour code 2 */
};

#pragma pack(pop)

/* Fonts (byte offsets into font_table, as the C code passes them). */
enum { FONT_SMALL = 0, FONT_DEFAULT = 8, FONT_WIDE = 0x10, FONT_BIG = 0x18, FONT_BITMAP = 0x20 };

extern uint8_t boot_vars[];
extern uint32_t exit_sp;
extern uint16_t tile_buf[0x400];
extern uint16_t tile_buf2[0x400];
extern uint8_t grid_bytes[] __asm__("grid");
extern uint16_t refresh_hz;
extern unsigned char is_pal;
extern uint8_t vbl_wait;
extern unsigned char vbl_refresh;
extern short vbl_count;
extern short anim_ticks;
extern uint8_t ntsc_step;
extern unsigned char ntsc_cycle;
extern uint8_t snd_busy;
extern uint8_t vdp_busy;
extern uint32_t pal_src[4];
extern short palette[64];
extern uint16_t vdp_planes[2];
extern uint16_t vdp_window;
extern uint16_t plane_a_attr;
extern uint16_t plane_b_attr;
extern int16_t hscroll_a, hscroll_b, vscroll_a;
extern short vscroll_b;
extern uint16_t plane_size;
extern uint16_t plane_pitch;
extern uint16_t vram_next;
extern uint16_t vdp_queue_end;
extern struct dma_entry vdp_queue[20];
extern unsigned char pad_new;
extern short pad_dir;
extern unsigned char pad2_new;
extern short pad2_dir;
extern unsigned char abort_flag;
extern unsigned char btn_a, btn_b, btn_c;
extern uint8_t pad2_start_b __asm__("pad2_start");
extern uint8_t pad2_btn_a, pad2_btn_b, pad2_btn_c;
extern uint8_t latches[8] __asm__("start_latch");
extern uint32_t clock_ticks __asm__("clock");
extern unsigned char frame_ticks;
extern uint8_t hint_count;
extern uint16_t text_col, text_row;
extern uint32_t text_ptr;
extern uint16_t text_x;
extern short text_y;
extern uint16_t text_left;
extern struct font_state font_states[8] __asm__("font_states");
extern uint16_t sprite_len;
/* The sprite list (RAM 0xFFFFB674, 80 entries, in the original): sprite_len is the byte offset of the
   last entry. Queueing stops SPRITE_ROOM entries before the end. */
extern struct hw_sprite sprite_list[GFX_SPRITES];
enum { SPRITE_ROOM = 10 };
/* Port: the picture of each sprite in the list: a sprite queued after sprite_source(sheet, base) shows the tiles
   of sprite sheet `sheet` (host_sheet or gfx_sheet) from its cell word's tile - base on; sheet -1: none. */
extern struct gfx_sprite_src sprite_src[GFX_SPRITES];
void sprite_source(int sheet, uint16_t base);
void sprite_src_set(uint16_t attr);
extern uint16_t ram_CD86;

/* Font descriptors in ROM (6 bytes each from 0x6DC): first character, glyph width, cell step or glyph
   data address, glyph data offset. */
struct font {
    uint16_t desc;
    void (*put)(const struct font *f, uint16_t c);
};
extern const struct font font_table[8];

void c_start(void);
void ClearBootVars(void);
void putchx(uint16_t c);
void boot_main(void);
void pad_axes(short *x, short *y);
void hw_start(void);
void vdp_init(void);
void WaitFrame(void);
void fade_to_black(void);
void palette_dim_step(void);
void ShadowOn(void);
void ShadowOff(void);
void set_plane_size(uint16_t big);
void RefreshVdp(void);
void ClearPlaneBuf(short buf);
void FillPlaneBuf(short buf, uint16_t tile);
void window_fill_1(void);
void window_fill_0(void);
void UploadPlane(short buf);
void upload_plane_rows(short buf, short rows);
void dma_plane_rows(const uint16_t *src, uint16_t cmd, short rows, uint16_t pitch);
void plane_add_by_palette(short buf, uint16_t pal, uint16_t add);
void plane_add_from_tile(short buf, uint16_t first, uint16_t add);
void plane_add_from_tile_at(uint16_t *p, short count, uint16_t first, uint16_t add);
uint16_t buf_cell_offset(uint16_t x, uint16_t y);
uint16_t plane_cell_offset(uint16_t x, uint16_t y);
void ApplyPalettes(void);
void UploadPalette(void);
void apply_palette_line(short line);
void set_palette_line(short line, uint32_t src);
void read_cram(void);
void BlankDisplay(void);
void clear_cram_tiles(void);
void FadeIn(void);
void fade_in_step(void);
void FadeOut(void);
void fade_out_step(void);
void half_bright(void);
void vram_alloc_reset(void);
uint16_t vram_alloc(uint16_t tiles);
void dma_to_tile(uint32_t src, uint16_t tile, uint16_t words);
void dma_vram(uint32_t src, uint32_t cmd, uint16_t words);
void ResetDmaQueue(void);
void dma_queue_add(uint32_t src, uint32_t cmd, uint16_t words);
void FlushDma(void);
void vdp_fill(uint16_t value, uint32_t cmd, short count);
void WaitDmaClear(void);
void WaitVBlankAll(void);
void WaitVBlank(void);
void FrameEnd(void);
/* After a caller's own VBlank wait: the VDP work (when vdp_work) and sound update the interrupt left. */
void vblank_tail(int vdp_work);
void vblank_handler(void);
void hblank_handler(void);
void pad_init(void);
void LatchPadState(void);
void read_pads(void);
void wait_or_start(short periods);
void wait_ticks(short periods);
void BeginSprites(void);
void ResetSprites(void);
void LinkSprites(void);
void EndSprites(void);
void dma_sprite_list(void);
unsigned hud_sprites(uint16_t fixed);
uint32_t queue_sprite(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_hw(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_bottom(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_yflip_bottom(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_yflip(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_lim(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_hw_lim(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_bottom_lim(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_yflip_bottom_lim(uint32_t piece, short x, short y, uint16_t tile);
uint32_t queue_sprite_yflip_lim(uint32_t piece, short x, short y, uint16_t tile);
void text_reset(void);
void load_font(short font);
void TextAt(short x, short row);
void TextColor(short font, short colour);
void TextFlags(short font, short flags);
char *PrintAt(short x, short y, short font, char *s);
char *Print(short font, char *s);
char *PrintWrap(short font, char *s, short width);
void PrintVertical(short x, short y, short font, char *s);
void PutChar(short font, short c);
void TextCursor(short x, short y);
void FillRect(short x, short row, short w, short h, uint16_t tile);
const uint8_t *lzss_decode(const uint8_t *src, uint32_t len, int clear, void (*out)(void *ctx, uint8_t b),
                           void *ctx);
uint8_t *unpack(const uint8_t *src, uint32_t len, uint8_t *dst);
int32_t Unpack(void *src, int32_t len, void *dst);
void *UnpackToBuffer(void *src, int32_t len);
uint16_t unpack_to_vram(const uint8_t *src, uint32_t len, uint16_t vram);
int clip_line(short *x0, short *y0, short *dx, short *dy);
void line_bitmap(short x0, short y0, short dx, short dy, uint8_t *bitmap, uint32_t colours);
void NopSaveRestore(void);

/* A sprite being queued piece by piece with the original's register effects: queue_sprite_hw adds the
   piece's tile word to attr and moves to the next piece; queue_sprite first adds 0x80 to x and y. */
struct spr {
    int16_t x, y;
    uint16_t attr;
    uint32_t piece;
};
void spr_hw(struct spr *s);
void spr_q(struct spr *s);
/* The next word of the piece data (dx/dy words between pieces). */
int16_t spr_word(struct spr *s);

/* VRAM addresses as the game's code and data give them: tile data at tile * 32, the sprite table at
   0xB800, the planes and the window from 0xC000 (which depends on the screen set-up). */
void vram_w16(uint16_t addr, uint16_t v);
/* The address of a VDP command long (first word << 16 | second word), and the command for an address. */
static inline uint16_t cmd_addr(uint32_t cmd) { return (uint16_t)(((cmd >> 16) & 0x3FFF) | (cmd & 3) << 14); }
static inline uint32_t vdp_vram_write(uint16_t addr) { return (uint32_t)(0x4000 | (addr & 0x3FFF)) << 16 | addr >> 14; }
/* VDP command in the halves order dma_vram takes (second word << 16 | first word). */
static inline uint32_t vram_write_cmd(uint16_t addr) { return (uint32_t)(addr >> 14) << 16 | 0x4000 | (addr & 0x3FFF); }
/* Tile data words from 68000 address src to tile store byte offset ofs. */
void tiles_from(uint32_t ofs, uint32_t src, unsigned words);

/* The current map's tile shapes (ROM): a word offset per row, then a shape byte per tile. */
extern uint32_t tile_map;
#define TILE_AT(row, col) ROM8(tile_map + (uint16_t)ROM16(tile_map + (uint32_t)(row) * 2) + (col))
#define TILE_SHAPE(x, y) TILE_AT((unsigned short)(y) >> 8, (unsigned short)(x) >> 8)

extern short sin_table[256], cos_table[256];

/* The program's exit (the console resets). */
void game_exit(void);

/* Elsewhere (other modules). */
void main_entry(void);
void logo_intro(void);
void vblank_vdp_work(void);
void snd_update(void);
uint32_t overlay_glyph(short x, short y, uint32_t glyph, short rows);
void overlay_glyph_data(short x, short y, const uint8_t *g, short rows);

#endif
