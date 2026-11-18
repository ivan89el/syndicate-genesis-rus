/* What the game code sees of the machine: RAM and ROM images, 68000 addresses, the VDP and the host. */
#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include "host/vdp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Work RAM 0xFF0000-0xFFFFFF in native byte order (globals are fixed offsets into it, see ram.S),
   and the ROM image 0x000000-0x1FFFFF as in the cartridge (big-endian), assets loaded from files. */
extern uint8_t ram[0x10000];
extern uint8_t rom[0x200000];

/* 68000 address <-> host pointer, for values the game keeps as addresses (DMA sources, data pointers). */
static inline void *P68(uint32_t a)
{
    a &= 0xFFFFFF;
    return a >= 0xFF0000 ? (void *)(ram + (a & 0xFFFF)) : (void *)(rom + a);
}
uint32_t A68(const void *p);

/* Big-endian reads of ROM data. */
static inline uint16_t be16(const void *p)
{
    const uint8_t *b = (const uint8_t *)p;
    return (uint16_t)(b[0] << 8 | b[1]);
}
static inline uint32_t be32(const void *p)
{
    const uint8_t *b = (const uint8_t *)p;
    return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
}
static inline void wbe16(void *p, uint16_t v)
{
    uint8_t *b = (uint8_t *)p;
    b[0] = (uint8_t)(v >> 8);
    b[1] = (uint8_t)v;
}
static inline void wbe32(void *p, uint32_t v)
{
    wbe16(p, (uint16_t)(v >> 16));
    wbe16((uint8_t *)p + 2, (uint16_t)v);
}
#define ROM8(a) (rom[(a)])
#define ROM16(a) be16(rom + (a))
#define ROM32(a) be32(rom + (a))

/* RAM ranges that hold big-endian byte data (tile graphics built byte by byte); DMA from them reads
   bytes in memory order, every other RAM word is native. */
void ram_be_region(uint32_t start, uint32_t end);

/* Interrupts: the level the status register masks (VBlank is level 6, HBlank level 4) and the handlers
   the VBlank / HBlank vectors jump through. */
extern int int_mask;
extern void (*vint_handler)(void);
extern void (*hint_handler)(void);

/* One video frame: render the VDP picture (HBlank interrupts on their lines), present it, read the
   input, pace to the refresh rate, then the VBlank interrupt. Every wait for something an interrupt
   changes runs through this. */
void host_frame(void);

/* Pad buttons held (bit set = pressed). */
enum {
    BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8,
    BTN_B = 0x10, BTN_C = 0x20, BTN_A = 0x40, BTN_START = 0x80
};
unsigned host_buttons(int pad);

/* Sound: play the track at ROM address track; stop the music; play sample n, replacing the one playing;
   is one playing. */
void host_music_start(uint32_t track);
void host_music_stop(void);
void host_sample(int n);
int host_sample_playing(void);

/* The string a ROM text table's pointer at slot (68k address) points to; NULL for a null pointer. */
const char *host_text(uint32_t slot);

/* Briefing of mission in language: the title string, the description string right after it. */
const char *host_brief(int language, int mission);

/* Untranslated code reached: report and stop. */
void untranslated(const char *what);

#ifdef __cplusplus
}
#endif

#endif
