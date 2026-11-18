/* RAM variables that hold pointers (4 bytes on the 68000): host pointers here, outside ram[]. */
#include "syn.h"

struct item *agent_items[19][8];  /* 0xFFFFAA08 */
struct obj *agents_end;           /* 0xFFFFAA00 */
struct static_obj *statics_end;   /* 0xFFFFAEBC */
struct static_rec *static_recs;   /* 0xFFFFB0CE */
struct vehicle *vehicles_end;     /* 0xFFFFB3AE */
char *message_last;               /* 0xFFFFB3B8 */
struct route_key *mission_ptr;    /* 0xFFFFB5E2 */
struct obj *focus_obj;            /* 0xFFFFF6AC */
struct obj *focus_obj2;           /* 0xFFFFF6B0 */
