#include "syn.h"

extern struct item *NthItem();
extern int AttachItem();
extern long CarriedWeight();
extern void RememberTargetReply();
extern int HasItemType();
extern int CountItems();
extern int TargetItemFlag();
extern int TargetRaisesAlert();
extern int HeldEmpty();
extern int DropHeldItem();
extern int DropAllItems();
extern int DestroyAllItems();
extern int PickWeapon();
extern int ChooseWeapon();
extern struct obj *StartEffect();
extern void CancelBurn();
extern void UpdateItems();
extern int IsRider();
extern void KillRiders();
extern int EjectRiders();
extern int VehicleHit();
extern int VehicleBurn();
extern void VehicleWreck();
extern void UpdateVehicles();
extern int HitSides();
extern int VehicleDamage();
extern void CentreInCell();
extern void UpdateStatics();

extern short anim_starts[];
extern unsigned char item_alert[];
extern unsigned int weapon_range[];
extern unsigned char item_flag[];
extern char held_reaction[];
extern short item_weight[];
extern long mission_score;
