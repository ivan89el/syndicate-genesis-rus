#include "syn.h"
#include "main.h"
#include "effects_input.h"
#include "title.h"
#include "attract.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "screens.h"
#include "sound.h"
#include "system.h"
#include "save.h"

short TitleScreen(void)
{
    {
        unsigned char keep;

        keep = keep_screen;
        ScreenTitle();
        RefreshVdp();
        UploadPlane(0);
        UploadPlane(1);
        if (!keep)
            FadeIn();
    }
    {
        short timeout;

        a_latch = abort_flag = 0x7f;
        frame_ticks = 0;
        timeout = 3000;
        do {
            NopSaveRestore();
            frame_ticks -= (frame_time = frame_ticks);
            vbl_count = 0;
            BeginSprites();
            ResetDmaQueue();
            TitleSprites();
            LinkSprites();
            WaitVBlank();
            RefreshVdp();
            EndSprites();
            FlushDma();
            UploadPlane(0);
            UploadPlane(1);
            FrameEnd();
            LatchPadState();
            if (pad_dir == -1)
                pad_lock = 0;
        } while (abort_flag != 0xff && a_latch >= 0 && (timeout -= frame_time) > 0);
        BeginSprites();
        LinkSprites();
        EndSprites();
        if (timeout > 0)
            return 1;
        return 0;
    }
}

short LanguageSelect(void)
{
    short timeout;
    unsigned char sel;
    short i, x;
    char *z;
    char buf[8];

    ScreenTitle2();
    RefreshVdp();
    ShadowOn();
    FadeIn();
    a_latch = abort_flag = 0x7f;
    pad_lock = 0xff;
    frame_ticks = 0;
    z = 0;
    sel = language;
    timeout = 6000;
    do {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        BeginSprites();
        ResetDmaQueue();
        if (pad_new) {
            timeout = 6000;
            if (!pad_lock) {
                if (pad_new & 8) {
                    sel++;
                    if (sel >= 3)
                        sel = 0;
                }
                if (pad_new & 4) {
                    if (sel <= 0)
                        sel = 3;
                    sel--;
                }
            }
            pad_lock = 0xff;
        }
        for (i = 0; i < 3; i++) {
            if (i != sel) {
                short y;

                switch (i) {
                case 0:
                    x = 0x22;
                    break;
                case 1:
                    x = 0x7b;
                    break;
                case 2:
                    x = 0xd4;
                    break;
                }
                y = 0x5a;
                FlagSprites(x, y);
            }
        }
        LinkSprites();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        FlushDma();
        UploadPlane(0);
        UploadPlane(1);
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
    } while ((short)z || (abort_flag != 0xff && a_latch >= 0 && (timeout -= frame_time) > 0));
    FadeOut();
    if (timeout <= 0)
        return 0;
    language = sel;
    return 1;
}

char MainMenu(void)
{
    char *start_txt, *load_txt, *pass_txt, *train_txt;
    char *players_txt;
    char unused[4];
    short vz_;
    short timeout;
    unsigned short sel;
    unsigned short start_len, load_len, pass_len;
    short color;
    unsigned short train_len;

    ScreenMenu();
    MenuBox(10, 8, 0x14, 10);
    start_txt = txt_start_game[language];
    load_txt = txt_load_game[language];
    pass_txt = txt_enter_passcode[language];
    train_txt = txt_training_mode[language];
    start_len = strlen(start_txt);
    load_len = strlen(load_txt);
    pass_len = strlen(pass_txt);
    train_len = strlen(train_txt);
    RefreshVdp();
    UploadPlane(0);
    UploadPlane(1);
    FadeIn();
    StopMusic();
    a_latch = abort_flag = 0x7f;
    pad_lock = 0xff;
    two_players = frame_ticks = 0;
    sel = 1;
    timeout = 3000;
    do {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        BeginSprites();
        ResetDmaQueue();
        FillRect(10, 8, 0x14, 10, 0x8000);
        if (!pad_lock && !PAD4 && pad_dir >= 0) {
            timeout = 3000;
            switch (pad_dir) {
            case 0:
                if (sel == 1)
                    sel = 4;
                else
                    sel--;
                break;
            case 4:
                if (sel == 4)
                    sel = 1;
                else
                    sel++;
                break;
            case 2:
                two_players = 1;
                break;
            case 6:
                two_players = 0;
                break;
            default:
                goto draw;
            }
            pad_lock = 0xff;
        }
    draw:
        TextColor(8, 2);
        TextFlags(8, 0x70);
        PrintAt((40 - (int32_t)start_len) / 2, 8, 8, start_txt);
        PrintAt((40 - (int32_t)load_len) / 2, 0xa, 8, load_txt);
        PrintAt((40 - (int32_t)pass_len) / 2, 0xc, 8, pass_txt);
        PrintAt((40 - (int32_t)train_len) / 2, 0xe, 8, train_txt);
        color = 0x38;
        TextColor(8, color == 0x38 ? 1 : 2);
        TextFlags(8, 0x70);
        switch (sel) {
        case 1:
            PrintAt((40 - (int32_t)start_len) / 2, 8, 8, start_txt);
            break;
        case 2:
            PrintAt((40 - (int32_t)load_len) / 2, 0xa, 8, load_txt);
            break;
        case 3:
            PrintAt((40 - (int32_t)pass_len) / 2, 0xc, 8, pass_txt);
            break;
        case 4:
            PrintAt((40 - (int32_t)train_len) / 2, 0xe, 8, train_txt);
            break;
        }
        ATOGGLE(((char *)&two_players)[0], ((char *)&two_players)[1]);
        players_txt = !two_players ? txt_one_player[language] : txt_two_players[language];
        TextColor(8, 1);
        TextFlags(8, 0x70);
        PrintAt((40 - strlen(players_txt)) / 2, 0x11, 8, players_txt);
        LinkSprites();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        FlushDma();
        UploadPlane(0);
        UploadPlane(1);
        FrameEnd();
        LatchPadState();
        if (pad_dir == -1)
            pad_lock = 0;
    } while (PAD4 != 0xFF000000 && a_latch >= 0 && (timeout -= frame_time) > 0);
    if (sel != 3 || timeout <= 0)
        FadeOut();
    if (timeout <= 0)
        return 0;
    return sel;
}
