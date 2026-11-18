#ifndef SYN_H
#define SYN_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../port.h"

/* The game's structures keep the 68000 layout (2-byte alignment): they live at fixed RAM addresses and
   objects are found by byte offsets. */
#pragma pack(push, 2)

/* Byte at an offset from an address held in an integer (CanPersuade). */
#define UB(p, o) (*(unsigned char *)((char *)(p) + (o)))

/* The decomp's dead stores that steered Sierra's register choice to match the ROM: nothing in the port. */
#define DTOGGLE(a, b) ((void)0)
#define DATOGGLE(a, b) ((void)0)
#define ATOGGLE(a, b) ((void)0)
#define LTOGGLE(id) ((void)0)

/* Drug level (obj.ipa, EaseStat): a nonzero dose sets level = dose + 0x80 and base = dose, otherwise
   level, lag and base ease towards each other; the stat modifier is level - base. The panel bar draws lag, level and base. */
struct drug { unsigned char lag, base, level, dose; };

/* World object (agents 0xFFFF5394 stride 0x58, vehicles, items, effects share the first 0x1C bytes).
   Objects are referred to by id = byte offset from `objects` (0xFFFF5392). Unknown fields are named by offset. */
struct obj {
    unsigned short next;    /* 0x00 next object in the map cell list */
    unsigned short prev;    /* 0x02 */
    short x;                /* 0x04 */
    short y;                /* 0x06 */
    short flags;            /* 0x08 */
    short events;           /* 0x0A */
    short frame_base;       /* 0x0C sprite frame base */
    short anim;             /* 0x0E */
    short shown_frame;      /* 0x10 last frame shown */
    short hp;               /* 0x12 */
    unsigned short attacker; /* 0x14 who did the last damage */
    char kind;              /* 0x16 */
    unsigned char type;     /* 0x17 */
    unsigned char dir;      /* 0x18 */
    char faction;           /* 0x19 8 = player */
    unsigned short role;    /* 0x1A persons: 1 civilian, 2 agent, 4 enforcer, 8 guard, 0x10 unused class,
                               0x400 player squad, 0x1000 enemy agent; vehicles: first rider; effects: owner */
    union {
        uint32_t avoid_dist; /* persons: squared distance to the target when avoiding started */
        struct { short prev; unsigned short owner; } item; /* items: previous carried item, carrier; trains: owner = next car */
    } u;                    /* 0x1C */
    unsigned short leader;  /* 0x20 */
    unsigned short rider;   /* 0x22 next rider in the vehicle chain */
    unsigned short vehicle; /* 0x24 */
    short route;            /* 0x26 current route node */
    short route_start;      /* 0x28 first route node */
    unsigned short target;  /* 0x2A */
    unsigned short timer;   /* 0x2C */
    short target_x;         /* 0x2E */
    short target_y;         /* 0x30 */
    short avoid_x;          /* 0x32 target saved while avoiding */
    short avoid_y;          /* 0x34 */
    unsigned short items;   /* 0x36 first carried item */
    short stats;            /* 0x38 */
    short w3A;
    short tick_phase;       /* 0x3C alternate-frame update phase */
    short count;            /* 0x3E behaviour counter (avoid steps, shots, corpse lifetime) */
    unsigned short held;    /* 0x40 held item id */
    char reaction;          /* 0x42 */
    struct drug ipa[3];     /* 0x43 adrenaline (speed), intelligence, perception */
    unsigned char stat_tick; /* 0x4F stat easing counter */
    unsigned char speed;    /* 0x50 */
    unsigned char top_speed; /* 0x51 */
    char base_speed;        /* 0x52 */
    char b53;
    char resume_type;       /* 0x54 behaviour to resume */
    char avoid_tries;       /* 0x55 */
    char avoid_dir;         /* 0x56 heading round the obstacle */
    char hit_dir;           /* 0x57 */
};

/* Item (0xFFFF87D4 stride 0x22, 128 of them). */
struct item {
    unsigned short next;
    unsigned short prev;
    short x;
    short y;
    short flags;
    short events;
    short frame_base;       /* 0x0C sprite frame base */
    short anim;
    short shown_frame;      /* 0x10 last frame shown */
    short ammo;             /* 0x12 */
    short link;             /* 0x14 statics: id of the paired static object */
    char kind;              /* 0x16 */
    unsigned char type;     /* 0x17 */
    char dir;
    char sprite;            /* 0x19 weapon icon * 4; statics: draw routine * 4 */
    unsigned short next_item; /* 0x1A */
    unsigned short prev_item; /* 0x1C */
    unsigned short owner;   /* 0x1E */
    unsigned char recharge; /* 0x20 ammo recharge tick */
    char flip;              /* 0x21 random sprite flip: bit 0 vertical, bit 7 horizontal */
};

/* Animation frames in ROM (anims, 8 bytes each). */
struct anim {
    char pad[5];
    char flags;             /* 0x05 bit 0 */
    short next;             /* 0x06 */
};

/* Weapon slot (agent_rec.weapons; CountSlots finds the first slot with type == 0). */
struct slot {
    short ammo;
    short type;
};

/* Territory (50 at 0xFFFFB0D4). */
struct territory {
    short unrest;           /* 0x00 0 very happy .. 0xFF rebellious */
    unsigned char owner;    /* 0x02 team, 0 = player */
    char tax;               /* 0x03 */
    char new_tax;           /* 0x04 */
    char p5;
    uint32_t population; /* 0x06 */
};

extern struct territory territories[];

/* Territory map entry (terr_map in ROM, 16 bytes each). */
struct terr_info {
    unsigned short x, y;    /* 0x00 map point the label line ends at */
    unsigned char pos;      /* 0x04 index into terr_pos (label) */
    unsigned char next[8];  /* 0x05 neighbouring territories + 1, 0 = none */
    unsigned char mission;  /* 0x0D */
    unsigned char country;  /* 0x0E index into country_names and terr_colors */
    char p15;
};

extern struct terr_info terr_map[];

extern char objects[];
extern struct obj agents[];  /* 128 */
extern struct item items[];  /* 128 */
extern struct anim anims[];

/* text: ROM address of the caption's 3 language pointers. */
struct caption { unsigned short frame; uint32_t text; };

struct cdbits { uint32_t lo:6, b6:1, b7:1, b8:1, hi:23; };

/* Research in progress (research 0xFFFFB3BC; state as AdvanceResearch returns: 0 running, 1 done, 2 idle, 3 no cash; kind 1 mod, 2 weapon). */
struct research_state { unsigned char state, kind, id, pad; int32_t funding; unsigned short cost; short graph[10][24]; };

struct palette_cue { unsigned short frame; int32_t palette; };

/* Effect (effect_pool 0xFFFF98D4, 64 of them). */
struct effect {
    unsigned short next, prev;
    short x, y, flags, events, frame_base, anim, shown_frame, hp, w14;
    char kind;
    unsigned char type;
    unsigned char dir;
    char sound;             /* 0x19 sound to play when on screen, -1 = none */
    unsigned short owner;
};

struct static_obj { char pad[0x16]; char kind; char pad2[3]; };

/* Vehicle (vehicles 0xFFFF7F94, 32 of 0x28 bytes; the first 0x1C bytes as struct obj). */
struct vehicle {
    unsigned short next, prev;
    short x, y;
    short flags, events, frame_base, anim, shown_frame;
    short hp;
    unsigned short attacker;
    char kind;
    unsigned char type;
    unsigned char dir;
    char b19;
    unsigned short first_rider; /* 0x1A */
    short w1C;
    unsigned short next_car; /* 0x1E trains */
    short w20, w22;
    unsigned char top_speed; /* 0x24 */
    char road_dir;          /* 0x25 direction set by the last road tile */
    char pad[2];
};

struct goal { int32_t done; unsigned short kind, id, x, y; };

/* Route node (route_nodes 0xFFFF9FD4, 8 bytes each). */
struct route_node { unsigned short next, arg; unsigned char x, y, op, b7; };

/* Mission map (map_descs, 24 bytes): ROM addresses of the map's tiles, packed ground map, building rows,
   tile shapes and packed mission data; palette, scenery set. */
struct mapdesc {
    uint32_t a, b, c, d, e;
    short f, g;
};

/* Agent record (40 bytes): 19 per team in team_record.roster. */
struct agent_rec {
    unsigned char name;     /* 0x00 index into agent_names, 0xFF = free */
    unsigned char squad;    /* 0x01 squad slot + 1, 0 = not in the squad */
    short status;           /* 0x02 0x10 = active, -1 = empty */
    unsigned short mods;    /* 0x04 mod bits, as obj.stats */
    short w6;
    struct slot weapons[8]; /* 0x08 */
};

/* Team (syndicate) record, 860 bytes: team_rec[0] at 0xFFFF052A is the player's. */
struct team_record {
    unsigned char first_agent; /* 0x00 first index in agents[] */
    unsigned char sel_agent; /* 0x01 selected agent, relative to first_agent */
    uint32_t cash;     /* 0x02 = funds for team 0 */
    int32_t day_ticks;         /* 0x06 */
    short day;              /* 0x0A */
    short year;             /* 0x0C */
    short wE;
    char control;           /* 0x10 1 player, 2 computer */
    unsigned char colour;   /* 0x11 index into syndicate_colors */
    char b12, b13;
    char pad[0x11];
    char name[0x13];        /* 0x25 */
    short mission;          /* 0x38 */
    struct agent_rec roster[19]; /* 0x3A */
    char pad3[0x2A];
};

extern struct team_record team_rec[];

struct pt { short x, y; };

struct static_rec { char pad[3]; unsigned char item; };

/* What each squad panel last drew (panel_slots 0xFFFFF65E; RefreshAgentPanel redraws a part when it differs, -1 forces it). */
struct panel_slot { short portrait; short hp; short weapon; short ammo; };

struct vehicle_type { unsigned char hp; unsigned char type; unsigned char top_speed; };

struct person_type { short frame_base, role, stats; };

struct route_key { char pad[5]; char person; char seq; char c; };

struct object_type { short hp, frame_base, type, flags; };

struct syndicate { unsigned short arg0, arg1; short arg2, a6, a8, aA; unsigned char team, op; };

/* Squad agent draw state (agent_draw 0xFFFFCDD6, one per agent; draw_buf_ofs selects the buffer). */
struct draw_slot { unsigned short dir; int32_t pos; char pad[22]; };

struct sel {
    short id;
    short flags;
};

/* Mod shop entry (mod_table, 0xFF-terminated). */
struct mod_item {
    unsigned char name;     /* 0x00 index into mod_names */
    int32_t cost;              /* 0x02 */
    unsigned char desc;     /* 0x06 index into mod_descriptions */
    char p7;
    unsigned short research; /* 0x08 research time */
    unsigned char unlocks;  /* 0x0A mod made researchable when this one is done */
    char p11;
};

extern struct mod_item mod_table[];

/* Weapon shop entry (weapon_table, entry i = weapon type i + 1; 0xFE = not for sale, 0xFF ends). */
struct weapon_item {
    unsigned char name;     /* 0x00 index into weapon_names */
    int32_t cost;              /* 0x02 */
    short ammo;             /* 0x06 */
    int32_t shot;              /* 0x08 */
    short range;            /* 0x0C */
    int32_t research;          /* 0x0E research time */
    unsigned char unlocks;  /* 0x12 weapon made researchable when this one is done */
    char p19;
};

extern struct weapon_item weapon_table[];

struct trigger { unsigned char x, y, kind, n; };

struct xy8 { unsigned char x, y; };

#pragma pack(pop)

/* The byte at a word's address on the 68000 (its high byte). */
#define HIBYTE(w) (*((char *)&(w) + 1))

/* Start, A, B, C of pad 1 as the long the original read at abort_flag (Start in the high byte). */
#define PAD4 ((int32_t)((uint32_t)*(uint8_t *)&abort_flag << 24 | (uint32_t)(&*(uint8_t *)&abort_flag)[1] << 16 | \
                        (uint32_t)(&*(uint8_t *)&abort_flag)[2] << 8 | (&*(uint8_t *)&abort_flag)[3]))

#endif
