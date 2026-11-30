#include "syn.h"
#include "mission_load.h"
#include "effects_input.h"
#include "intro.h"
#include "attract.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "movie.h"
#include "screens.h"
#include "sound.h"
#include "system.h"

short Intro(void)
{
    uint16_t wait;
    short status;
    unsigned short base;
    char new_caption, new_palette;
    struct palette_cue *next_cue;
    struct caption *next_cap;
    char *text;
    short t;

    wait = refresh_hz / 10 - 1;
    ScreenIntro();
    MovieInit();
    next_cue = intro_cues;
    next_cap = intro_captions;
    base = 0;
    MovieOpen(0x1596d8);
    MovieShow();
    RefreshVdp();
    IntroPalette(next_cue->palette);
    FadeIn();
    PlayMusic(0);
    a_latch = abort_flag = 0x7f;
    frame_ticks = 0;
    do {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        status = MovieStep();
        if (status < 0)
            break;
        if (next_cue->frame && (int32_t)base + movie_frame >= next_cue->frame) {
            new_palette = 1;
            IntroPalette(next_cue->palette);
            next_cue++;
        }
        if (next_cap->frame && (int32_t)base + movie_frame >= next_cap->frame) {
            new_caption = 1;
            text = (char *)host_text(next_cap->text + language * 4);
            OverlayClear();
            ClearPlaneBuf(0);
            PrintAt(0x28, 0x9d, 0x20, text);
            OverlayMap();
            next_cap++;
        }
        MovieShow();
        while (wait > *(unsigned short *)&vbl_count)
            host_frame();
        WaitVBlank();
        RefreshVdp();
        if (new_palette) {
            new_palette = 0;
            UploadPalette();
        }
        if (new_caption) {
            new_caption = 0;
            OverlayUpload();
            UploadPlane(0);
        }
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
    } while (abort_flag != 0xff && a_latch >= 0);
    if (status < 0) {
        t = ((char *)&cur_screen)[0] + ((char *)&cur_screen)[1];
        for (wait = 0; wait < 64; wait++)
            palette[wait] = -1;
        WaitVBlankAll();
        UploadPalette();
    }
    StopMusic();
    if (status < 0)
        FadeOut();
    return status >= 0 ? 1 : 0;
}
