#include "syn.h"

extern short TeamScreen(void);
extern short TeamBackdrop(void);

#define portrait_panel_gfx 0x1c5a1au /* ROM address of the packed layout */
#define roster_panel_gfx 0x1c5d36u /* ROM address of the packed layout */
#define info_panel_gfx 0x1c6370u /* ROM address of the packed layout */
extern char *txt_cryo_stasis[];
extern char *txt_team[];
extern char *txt_transfer[];
extern char *txt_deselect[];
extern char *txt_replace[];
extern short portrait_shown;
