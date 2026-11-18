#include "syn.h"
#include "mission_load.h"
#include "mission.h"
#include "game.h"
#include "squad_ui.h"
#include "mission_result.h"
#include "map_screen.h"
#include "equip.h"

void Stub01F47C(void)
{
}

short ApplyMissionResult(void)
{
    unsigned char i, freed, alive;
    char unused[8];

    alive = 0;
    ram_B5D8 = ram_B5E6 = 1;
    if (game_flags & 8) {
        strategy_sel = alive;
        return;
    }
    if (game_flags & 2) {
        if (territories[mission_territory].unrest == 0xff && !territories[mission_territory].owner)
            territories[mission_territory].unrest = 0xaa;
        else {
            territories[mission_territory].unrest = 0;
            territories[mission_territory].owner = 0;
        }
        territories[mission_territory].tax = 0x1e;
        territories[mission_territory].new_tax = 0x1e;
        freed = 0;
        for (i = 0; i < 50; i++)
            if (!territories[i].owner && territories[i].unrest < 0xff)
                freed++;
        if (freed == 50)
            game_flags |= 0x30;
    }
    if (game_flags & 4) {
        for (i = 0; i < 18; i++)
            if (team_rec[0].roster[i].status > 0)
                alive = 1;
        if (!alive) {
            game_flags |= 0x50;
            GameSetup();
        }
    }
    strategy_sel = 0;
}
