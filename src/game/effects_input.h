#include "syn.h"

extern short SpawnEffects(short x, short y, short owner);
extern void UpdateEffects(void);
extern void RunTriggers(void);
extern short PrintMapTitle(char *title);
extern short MoveMapCursor(unsigned char pmax);
extern short SelectAgentInput(void);
extern short SelectListInput(void);
extern short ButtonChoice(short none, short on_a, short on_b, short on_c);
extern short SelectSlotInput(struct slot *slots);
extern short CountSlots(struct slot *slots);
extern void RemoveSlot(struct slot *slots, uint16_t i);
extern void AddSlot(struct slot *slots, short wtype, short ammo);
extern short PrintPromptLow(char *a_txt, char *c_txt, short plain);

extern char tile_blocks[];
extern short list_sel;
extern short weapon_icon_shown;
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
