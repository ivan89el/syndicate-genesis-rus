#include "syn.h"

extern int SpawnEffects();
extern void UpdateEffects();
extern void RunTriggers();
extern int PrintMapTitle();
extern int MoveMapCursor();
extern int SelectAgentInput();
extern int SelectListInput();
extern int ButtonChoice();
extern int SelectSlotInput();
extern int CountSlots();
extern void RemoveSlot();
extern void AddSlot();
extern int PrintPromptLow();

extern char tile_blocks[];
extern short list_sel;
extern int weapon_icon_shown;
extern struct effect effect_pool[];
extern struct trigger triggers[];
extern char choice_held;
extern short pad_dir;
extern unsigned char btn_a;
extern unsigned char btn_b;
extern unsigned char btn_c;
extern char b_latch;
extern unsigned short vbl_last;
extern short free_effects;
extern unsigned char pad_lock;
extern short cursor_y;
