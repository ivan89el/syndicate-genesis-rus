/* Port addition: saved games. A saved game is the whole work RAM, in 4 slots. The strategy screens' button
   between the agent panels opens the menu (save, load, quit); the main menu loads. */
#include "syn.h"
#include "main.h"
#include "effects_input.h"
#include "title.h"
#include "attract.h"
#include "squad_ui.h"
#include "equip.h"
#include "research.h"
#include "gfx.h"
#include "screens.h"
#include "system.h"
#include "save.h"

/* A RAM variable's value in a saved RAM image. */
#define SAVED(img, v) (*(__typeof__(v) *)((img) + ((uint8_t *)&(v) - ram)))

static char *txt_save_game[3] = {"SAVE GAME", "SAUVER PARTIE", "SPIEL SPEICHERN"};
char *txt_load_game[3] = {"LOAD GAME", "CHARGER PARTIE", "SPIEL LADEN"};
static char *txt_quit_game[3] = {"QUIT GAME", "QUITTER LE JEU", "SPIEL BEENDEN"};

static uint8_t slots[4][sizeof ram];
static char used[4];

static void slot_text(char *buf, short n)
{
    uint8_t *img = slots[n];
    uint16_t hour;

    if (!used[n]) {
        sprintf(buf, "%d  %s", n + 1, txt_empty[language]);
        return;
    }
    hour = SAVED(img, day_ticks) / 3000;
    if (hour >= 24)
        hour = 23;
    sprintf(buf, "%d  %02d:%02d:%dNC  %lu", n + 1, hour, SAVED(img, day), SAVED(img, year),
            (unsigned long)SAVED(img, funds));
}

/* The menu screen: from the strategy screens (strategy set) save, load or quit, then a slot; from the main
   menu a slot to load. Returns 1 when a game was loaded. */
char SaveLoadScreen(char strategy)
{
    char buf[48];
    char *s;
    short mode, sel, n, i;
    unsigned char lock, lang, two;

    for (i = 0; i < 4; i++)
        used[i] = (char)host_load_slot(i, slots[i], sizeof ram);
    keep_screen = 0; /* after a mission its byte holds map grid data */
    ScreenMenu2();
    MenuBox(1, 8, 0x26, 0xe);
    RefreshVdp();
    UploadPlane(0);
    UploadPlane(1);
    FadeIn();
    mode = strategy ? 0 : 2; /* 0: save / load / quit, 1: slot to save, 2: slot to load */
    sel = 0;
    lock = 0xff;
    frame_ticks = 0;
    for (;;) {
        NopSaveRestore();
        frame_ticks -= (frame_time = frame_ticks);
        vbl_count = 0;
        BeginSprites();
        ResetDmaQueue();
        FillRect(1, 8, 0x26, 0xe, 0x8000);
        n = mode ? 4 : 3;
        if (pad_dir == -1 && !btn_a && !btn_c && !abort_flag)
            lock = 0;
        else if (!lock) {
            lock = 0xff;
            if (pad_dir == 0)
                sel = (sel + n - 1) % n;
            else if (pad_dir == 4)
                sel = (sel + 1) % n;
            else if (btn_c) {
                if (mode == 0 || !strategy)
                    break;
                sel = mode - 1;
                mode = 0;
            } else if (btn_a || *(char *)&abort_flag < 0) {
                if (mode == 0) {
                    if (sel == 2)
                        exit(0);
                    mode = sel + 1;
                    sel = 0;
                } else if (mode == 1) {
                    host_save_slot(sel, ram, sizeof ram);
                    break;
                } else if (used[sel]) {
                    lang = language;
                    two = two_players;
                    memcpy(ram, slots[sel], sizeof ram);
                    language = lang;
                    two_players = two;
                    FadeOut();
                    return 1;
                }
            }
        }
        TextFlags(0x18, 0x70);
        if (mode) {
            s = mode == 1 ? txt_save_game[language] : txt_load_game[language];
            PrintAt((20 - strlen(s)) * 2 / 2, 8, 0x18, s);
        }
        for (i = 0; i < n; i++) {
            if (mode)
                slot_text(buf, i);
            else
                strcpy(buf, (i == 0 ? txt_save_game : i == 1 ? txt_load_game : txt_quit_game)[language]);
            TextColor(8, i == sel ? 1 : 2);
            TextFlags(8, 0x70);
            PrintAt(mode ? 8 : (40 - strlen(buf)) / 2, 0xb + i * 2, 8, buf);
        }
        TextColor(8, 2);
        TextFlags(8, 0x70);
        sprintf(buf, "A:%s    C:%s", txt_select[language], txt_cancel[language]);
        PrintAt((40 - strlen(buf)) / 2, 0x15, 8, buf);
        LinkSprites();
        WaitVBlank();
        RefreshVdp();
        EndSprites();
        FlushDma();
        UploadPlane(0);
        UploadPlane(1);
        FrameEnd();
    }
    BeginSprites();
    LinkSprites();
    EndSprites();
    FadeOut();
    return 0;
}
