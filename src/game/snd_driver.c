/* The sound driver's entry points (snd_driver.s): the host runs the music player on its emulated YM2612
   and plays the samples extracted from the dump. */
#include "sys.h"
#include "draw.h"

static int8_t stream_prio;

/* The host runs the frame update at 50 Hz of generated sound. */
void snd_update(void)
{
}

void snd_music_start(uint32_t track)
{
    host_music_start(track);
}

void snd_music_stop(void)
{
    host_music_stop();
}

/* The driver entry returns at once. */
void snd_stream_stop(void)
{
}

/* Play sample n of the 16-byte entry table unless one with a higher priority (+0xC) is playing. */
void snd_sample_play(uint32_t table, short n, short flags)
{
    int8_t prio = (int8_t)ROM8(table + n * 16 + 0xC);
    (void)flags;
    if (!host_sample_playing())
        stream_prio = 0;
    if (prio < stream_prio)
        return;
    stream_prio = prio;
    host_sample(n);
}
