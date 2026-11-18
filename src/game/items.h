#include "syn.h"

extern struct item *NthItem(struct obj *p, unsigned short n);
extern short AttachItem(struct item *it, struct obj *holder);
extern int32_t CarriedWeight(struct obj *p);
extern void RememberTargetReply(struct obj *p);
extern short HasItemType(struct obj *p, short type);
extern short CountItems(struct obj *p);
extern short TargetItemFlag(struct obj *p);
extern short TargetRaisesAlert(struct obj *p);
extern short HeldEmpty(struct obj *a);
extern short DropHeldItem(struct obj *p);
extern short DropAllItems(struct obj *p);
extern short DestroyAllItems(struct obj *p);
extern short PickWeapon(struct obj *p, unsigned short dist);
extern short ChooseWeapon(struct obj *p, unsigned short dist, unsigned char want);
extern struct obj *StartEffect(short x, short y, char dir, unsigned char range, short owner, char type);
extern void CancelBurn(struct obj *p);
extern void UpdateItems(void);
extern short IsRider(struct obj *p, struct obj *v);
extern void KillRiders(struct obj *v);
extern short EjectRiders(struct obj *p);
extern short VehicleHit(struct obj *p);
extern short VehicleBurn(struct obj *p, char wreck_type);
extern void VehicleWreck(struct obj *v, int32_t score);
extern void UpdateVehicles(void);
extern short HitSides(struct obj *p, short a, short b, short c, short d);
extern short VehicleDamage(struct obj *p);
extern void CentreInCell(struct obj *p);
extern void UpdateStatics(void);

extern short anim_starts[];
extern unsigned char item_alert[];
extern uint16_t weapon_range[];
extern unsigned char item_flag[];
extern char held_reaction[];
extern short item_weight[];
extern int32_t mission_score;
