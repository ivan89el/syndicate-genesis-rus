/* Mission screen renderer state (scroll.s, scenery.s, sound.s/util.s object drawing, panel.s). */
#ifndef RENDER_H
#define RENDER_H

#include "sys.h"
#include "syn.h"

/* Player agent draw record (0x1C bytes, 4 of them at 0xFFFFCDD6 and 0xFFFFCE46, draw_buf_ofs selects the
   set being drawn): screen move still to apply to its sprites and the list of their sprite_list offsets
   for the smooth scroll. */
struct agent_draw_rec {
    uint16_t flag;          /* 0x00 nonzero = drawn this frame */
    int16_t x, y;           /* 0x02 world position at the last scroll */
    int16_t rest_x, rest_y; /* 0x06 move left for the last scroll step */
    int16_t step_x, step_y; /* 0x0A move spread over the scroll steps */
    uint16_t list_end;      /* 0x0E RAM offset of the next free list entry */
    uint16_t list[6];       /* 0x10 sprite_len before each of its sprites; 0xFFxx ends */
};

/* Scenery script (16 bytes each from 0xFFFFF3BA, 0-timer ends). */
#pragma pack(push, 2)
struct scenery_script {
    uint16_t timer;
    uint32_t cur;           /* next frame byte (68000 address) */
    uint32_t loop;          /* first frame byte */
    uint32_t frames;        /* frame set: tile groups, block count, frame offsets, tile data */
    uint16_t blocks;        /* offset in scenery_data of the VRAM block commands */
};
#pragma pack(pop)

extern short view_cell_x, view_cell_y;
extern unsigned short cam_x, cam_y;
extern short cam_min_x, cam_min_y, cam_max_x, cam_max_y;
extern short scroll_min_x, scroll_min_y, scroll_max_x, scroll_max_y;
extern int16_t view_org_x, view_org_y;
extern int16_t scroll_prev[2];
extern uint16_t map_scroll_x, map_scroll_y, map_last_x, map_last_y;
extern int16_t scroll_step[2];
extern short scroll_busy;
extern int16_t scroll_pending[2];
extern int16_t scroll_delta[2];
extern int16_t scroll_frames;
extern uint8_t scroll_on, scroll_moved;
extern unsigned short draw_buf_ofs;
extern uint16_t draw_buf_a, draw_buf_b;
extern uint16_t fixed_sprite_len, scroll_sprite_len;
extern uint32_t scenery_data;
extern int32_t map_tiles, map_packed, map_blocks;
extern short map_palette;
extern short scenery_id;
extern int16_t draw_hscroll, draw_vscroll;
extern char map_buf[];
extern struct scenery_script scenery_scripts[17];
extern uint16_t anim1_time, anim1_frame;
extern uint32_t anim1_pal, anim1_pal2;
extern uint16_t anim2_time, anim2_frame;
extern uint32_t anim2_data[2];
extern uint8_t scanner_busy;
extern uint16_t vram_queue[];
extern uint8_t script_buf[];
extern short cur_mission;
extern uint16_t panel_phase;
extern short msg_time;
extern char message_dirty;
extern char *message_last;
extern struct panel_slot panel_slots[];

void copy_rect_add(uint16_t *dst, const uint16_t *src, short x, short row, short w, short h, uint16_t add);
void init_screen(short big);
void SetScroll(short x, short y);
void ScrollToward(short x, short y, short smooth);
void ScrollUpdate(void);
void dma_sprite_list_at(uint16_t *queue);
void shift_queued_sprites(int16_t dx, int16_t dy);
void step_agent_sprites(int16_t frames);
void finish_agent_sprites(void);
void load_map_tiles(void);
void draw_map(void);
void scroll_map(int16_t dx, int16_t dy);
uint16_t cell_priority_at(short x, short y);
uint16_t plane_cell_at(short x, short y);
uint16_t plane_cells_at(short x, short y, int n);
void InitSceneryScripts(short map);
void AnimateBackdrop(void);
void anim1_step(uint16_t dt);
void anim2_step(uint16_t dt);
void AdvanceScenery(short dt);
void init_mission_panel(void);
uint16_t *put_cells_nx3(uint16_t *p, uint16_t tile, short cols);
void load_panel_tiles(uint16_t *tile);
void overlay_setup(uint16_t attr, uint8_t *tiles, uint16_t bytes);
void set_band_palettes(void);

#endif
