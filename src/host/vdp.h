/* Mega Drive VDP: ports, DMA and a scanline renderer. */
#ifndef VDP_H
#define VDP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern uint8_t vdp_vram[0x10000];
extern uint16_t vdp_cram[64];
extern uint16_t vdp_vsram[40];
extern uint8_t vdp_regs[24];

void vdp_reset(void);
void vdp_ctrl_w16(uint16_t v);
void vdp_ctrl_w32(uint32_t v);
void vdp_data_w16(uint16_t v);
void vdp_data_w32(uint32_t v);
uint16_t vdp_data_r16(void);
uint32_t vdp_data_r32(void);
uint16_t vdp_status(void);

/* Active display size from the mode registers. */
int vdp_width(void);
int vdp_height(void);
/* Render the frame into out (pitch pixels per row, XRGB8888); hint is called on every H interrupt line. */
void vdp_render(uint32_t *out, int pitch, void (*hint)(void));

/* 68000 bus read used by 68k -> VDP DMA (provided by the host). */
uint16_t bus_read16(uint32_t addr);

#ifdef __cplusplus
}
#endif

#endif
