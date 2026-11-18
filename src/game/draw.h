/* Object drawing, sound requests and util.s helpers (draw.c); the sound driver entry points. */
#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

/* item_sprite_kind (006584) indexed by item type (entry 0 is not part of the table). */
extern const uint8_t item_sprite_kind[57];

void DrawObjects(void);
void DrawTargetMarkers(void);

void ClearSoundRequests(void);
void PlayQueuedSound(void);
void queue_sound_prio(short n);
void QueueSound(void *obj, short n);
void PlaySample(short n);
void PlayMusic(short n);
void StopMusic(void);
void ResumeSound(void);
void PauseSound(void);

int32_t Square(short n);
uint16_t isqrt(int32_t n);
short Sqrt(int32_t n);
void MemClear(void *p, int32_t n);
char *MemCopy(void *src, void *dst, int32_t n);
short Angle(short dx, short dy);
uint16_t unpack_tiles_at(uint32_t src, uint16_t tile);
uint16_t unpack_tiles(uint32_t src);
uint16_t unpack_tiles_map(uint32_t tiles, uint32_t map, uint16_t *dst, uint16_t *cells);
uint16_t unpack_tiles_map_rel(uint32_t src, uint16_t *dst, uint16_t *cells);
void add_to_cells(uint16_t *dst, const uint16_t *src, uint16_t add);

/* Sound driver (snd_driver.c). */
void snd_music_start(uint32_t track);
void snd_music_stop(void);
void snd_stream_stop(void);
void snd_sample_play(uint32_t table, short n, short flags);

#endif
