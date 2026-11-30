#include "syn.h"

extern void DrawSprites(void);
extern void PlayGame(char loaded);
extern void EventStub();
extern void MissionFailedB(void);
extern void MissionFailed(void);
extern short MissionComplete(void);
extern short CheckObjectives(void);

extern struct obj ram_7000;
extern struct goal objectives[];
extern int32_t mission_over;
extern int32_t ram_A9E0;
extern short ram_A9F8;
extern struct obj *agents_end;
extern int32_t ram_AA04;
extern char game_flags;
extern char music_on;
extern short end_timer;
