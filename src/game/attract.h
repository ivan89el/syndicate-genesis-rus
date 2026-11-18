#include "syn.h"

extern short InfoScreen(unsigned short kind);
extern unsigned char AttractStart(void);
extern short Attract(char live);
extern short PlayDemoInput(void);
extern short TrainingScreen(void);
extern short RandomizeTraining(void);
extern short StrategyScreens(void);

#define credits_text ((char *)rom + 0x1c6ac6)
extern unsigned char demo_weapons[];
extern char training_static_sets[][11];
extern struct xy8 training_starts[];
extern char training_agent_sets[][9];
extern char *txt_info_complete[3];
extern char *txt_info_failed[3];
extern char *txt_new_empire[3];
#define demo_input (rom + 0x1e38ca)
extern short cur_mission;
extern unsigned short demo_pos;
extern unsigned char is_pal;
extern short vbl_count;
extern unsigned char ntsc_cycle;
extern unsigned char pad_new;
extern short pad2_dir;
extern int32_t pad2_start;
extern unsigned char frame_ticks;
extern short frame_time;
extern unsigned char game_frame;
extern short frame_wait;
extern unsigned char prev_screen;
extern short scroll_busy;
extern short scenery_id;
