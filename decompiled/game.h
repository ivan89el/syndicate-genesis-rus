#include "syn.h"

extern void DrawSprites();
extern void PlayGame();
extern void EventStub();
extern void MissionFailedB();
extern void MissionFailed();
extern int MissionComplete();
extern int CheckObjectives();

extern struct obj ram_7000;
extern struct goal objectives[];
extern long mission_over;
extern long ram_A9E0;
extern short ram_A9F8;
extern struct obj *agents_end;
extern long ram_AA04;
extern char game_flags;
extern char music_on;
extern short end_timer;
