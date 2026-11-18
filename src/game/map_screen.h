#include "syn.h"

extern short MapScreen(void);
extern short RefreshMapIcons(void);
extern short PrintTerritoryInfo(unsigned char pterr);
extern short UpdateMapIcons(unsigned char pterr, unsigned char ptick);
extern unsigned char MissionAvailable(unsigned char pterr);
extern short PrintTerritoryTax(unsigned char pterr);
extern void AdjustTerritoryTax(char delta, unsigned char pterr);
extern void Stub02052E(void);

extern unsigned short terr_pos[][2];
extern unsigned char syndicate_colors[];
extern char *country_names[][3];
extern char *txt_map[];
extern char *txt_pop[];
extern char *txt_stat[];
extern char *txt_tax[];
extern char *txt_very_happy[];
extern char *txt_happy[];
extern char *txt_content[];
extern char *txt_unhappy[];
extern char *txt_discontent[];
extern char *txt_rebellious[];
extern unsigned char player_colour;
extern unsigned char terr_colors[];
extern unsigned char terr_taken[];
extern unsigned char ram_A99C;
extern unsigned short map_sel;
extern struct territory territories[];
