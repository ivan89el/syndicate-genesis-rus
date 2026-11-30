#include "syn.h"
#include "mission_load.h"
#include "main.h"
#include "mission.h"
#include "game.h"
#include "effects_input.h"
#include "title.h"
#include "intro.h"
#include "attract.h"
#include "equip.h"
#include "research.h"
#include "save.h"

struct s6 {
    int32_t v;
    char b4;
    char b5;
};

int32_t ParseHex(unsigned char *s)
{
    short len, i, shift;
    int32_t val;
    len = strlen(s);
    if (!len)
        return 0;
    i = --len;
    shift = val = 0;
    while (i >= 0) {
        switch (s[i] - 0x30L) {
        case 0:
            val |= 0 << shift;
            break;
        case 1:
            val |= 1 << shift;
            break;
        case 2:
            val |= 2 << shift;
            break;
        case 3:
            val |= 3 << shift;
            break;
        case 4:
            val |= 4 << shift;
            break;
        case 5:
            val |= 5 << shift;
            break;
        case 6:
            val |= 6 << shift;
            break;
        case 7:
            val |= 7 << shift;
            break;
        case 8:
            val |= 8 << shift;
            break;
        case 9:
            val |= 9 << shift;
            break;
        case 17:
            val |= 10 << shift;
            break;
        case 18:
            val |= 11 << shift;
            break;
        case 19:
            val |= 12 << shift;
            break;
        case 20:
            val |= 13 << shift;
            break;
        case 21:
            val |= 14 << shift;
            break;
        case 22:
            val |= 15 << shift;
            break;
        }
        shift += 4;
        i--;
    }
    return val;
}

void GameFlow(void)
{
    char buf[108];
    unsigned short choice;
    char loaded = 0;

    InitGameVars();
    ram_A86A = cur_mission = 1;
    ram_A9D0 = ram_B342 = 0;
    ram_B5E0 = 1;
    ram_AC48 = 0;
    ram_B3B6 = 1;
    cheat_funds = 0;
    ram_AD5C = ram_AEA0 = 1;
    cheat_all_missions = 0;
    ram_A9E0 = 0;
    debug_own_all = 0;
    language = 0;
    ram_AEB4 = 0;
    cheat_clock = 0;
    debug_capture = 0;
    two_players = 0;
    ram_B2F2 = ram_B5CC + 6;
    if (btn_a && !btn_b && !btn_c)
        language = 1;
    if (!btn_a && !btn_b && btn_c)
        language = 2;
    frame_wait = is_pal ? 3 : 4;
    keep_screen = passcode_valid = 0;
    TitleScreen();
    keep_screen = 1;
    LanguageSelect();
    Intro();
    keep_screen = 0;
    for (;;) {
        choice = (unsigned char)MainMenu();
        if (choice) {
            if (choice == 1) {
                passcode_valid = 0;
                break;
            } else if (choice == 2) {
                if ((loaded = SaveLoadScreen(0)) != 0)
                    break;
                continue;
            } else if (choice == 3) {
                if ((unsigned char)PasscodeScreen(keep_screen = 1))
                    break;
                keep_screen = 1;
                continue;
            } else if (choice == 4) {
                if ((unsigned char)TrainingScreen())
                    continue;
            }
        }
        if ((unsigned char)Intro())
            continue;
        if (AttractStart())
            continue;
        keep_screen = 0;
        if ((unsigned char)TitleScreen())
            continue;
        keep_screen = 1;
    }
    if (!loaded)
        rng_seed = 0;
    PlayGame(loaded);
    game_exit();
}

void OffsetRecords(struct s6 *p, struct s6 *end, int32_t delta)
{
    for (; p < end; p++)
        p->v += delta;
}

void OffsetRecordsMark(struct s6 *p, struct s6 *end, int32_t delta)
{
    for (; p < end; p++) {
        p->b5 = 0x20;
        p->v += delta + 20;
    }
}
