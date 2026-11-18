/* Generated: native copies of the ROM tables the game code uses (assets.inc addresses). */
#include <string.h>
#include "../port.h"
#include "syn.h"

struct anim anims[689];
short anim_starts[1986];
struct mapdesc map_descs[136];
struct palette_cue intro_cues[32];
short hud_msg_times[64];
unsigned short persuade_guard[64];
unsigned short persuade_enforcer[64];
unsigned short persuade_agent[64];
unsigned char demo_weapons[128];
char training_static_sets[11][11];
struct xy8 training_starts[64];
char training_agent_sets[14][9];
unsigned short n_a_offset[64];
unsigned char pass_chars[128];
unsigned char pass_weapons[128];
unsigned char cheat_weapons[128];
char tile_blocks[128];
short stand_frames[64];
short walk_frames[64];
short aim_frames[64];
short agent_stand_frames[64];
short agent_walk_frames[64];
short agent_aim_frames[64];
unsigned char item_alert[128];
unsigned char weapon_uses_ammo[128];
uint16_t weapon_range[64];
unsigned short sight_range[64];
unsigned char item_flag[128];
char held_reaction[128];
unsigned short ammo_cost[64];
unsigned short max_ammo[64];
short pistol_ammo;
short item_weight[390];
struct terr_info terr_map[50];
unsigned short terr_pos[32][2];
unsigned char syndicate_colors[128];
short mod_research_init[64];
short weapon_research_init[64];
unsigned char weapon_avail_init[128];
char *agent_names[70];
unsigned short research_rates[64];
unsigned short research_max_mult[64];
struct person_type person_types[21];
unsigned char person_hp[128];
unsigned char person_drug[128];
short item_types[64];
struct object_type object_types[16];
struct vehicle_type vehicle_types[42];
char route_ops[128];
short route_args[64];
unsigned char objective_kinds[128];
short objective_pointers[64];
struct mod_item mod_table[19];
struct weapon_item weapon_table[21];
char *country_names[50][3];
char *txt_cryo_stasis[32];
char *txt_take_weapon[32];
char *txt_destroy_car[32];
char *txt_use_car[32];
char *txt_evacuate[32];
char *txt_persuade[32];
char *txt_protect[32];
char *txt_assassinate[32];
char *txt_destroy_enforcers[32];
char *txt_eliminate_agents[32];
char *txt_take_object[32];
char *txt_eliminate_guards[32];
char *txt_eliminate_civilians[32];
char *txt_mission_complete[32];
char *txt_press_start[32];
char *txt_mission_failed[32];
char *txt_paused[32];
char *txt_mission_brief[32];
char *txt_research[32];
char *txt_mission_debriefing[32];
char *txt_enter_passcode[32];
char *txt_passcode[32];
char *txt_invalid_passcode[32];
char *txt_start_game[32];
char *txt_training_mode[32];
char *txt_one_player[32];
char *txt_two_players[32];
char *txt_cancel[32];
char *txt_team[32];
char *txt_mods[32];
char *txt_equip[32];
char *txt_transfer[32];
char *txt_sell[32];
char *txt_purchase[32];
char *txt_select[32];
char *txt_deselect[32];
char *txt_replace[32];
char *txt_delete[32];
char *txt_map[32];
char *txt_pop[32];
char *txt_stat[32];
char *txt_tax[32];
char *txt_very_happy[32];
char *txt_happy[32];
char *txt_content[32];
char *txt_unhappy[32];
char *txt_discontent[32];
char *txt_rebellious[32];
char *txt_empty[32];
char *txt_cost[3];
char *txt_ammo[3];
char *txt_range[3];
char *txt_shot[3];
char *txt_automatic[32];
char *txt_heavy[32];
char *txt_assault[32];
char *txt_miscellaneous[32];
char *txt_funding[32];
char *txt_funding_up[32];
char *txt_funding_down[32];
char *txt_researching[32];
char *txt_mission_status[32];
char *txt_completed[32];
char *txt_abandoned[32];
char *txt_failed[32];
char *txt_agents_used[32];
char *txt_new_agents_gained[32];
char *txt_enemy_agents_killed[32];
char *txt_civilians_killed[32];
char *txt_enforcers_killed[32];
char *txt_guards_killed[32];
char *txt_people_persuaded[32];
char *txt_hit_accuracy[32];
char *txt_n_a[32];
char *txt_research_on[32];
char *txt_new_weaponry[32];
char *txt_to_research_dept[32];
char *txt_mission_statistics[32];
char *mod_descriptions[18][3];
char *mod_names[18][3];
char *weapon_names[33][3];
struct caption intro_captions[21];
char *txt_info_complete[3];
char *txt_info_failed[3];
char *txt_new_empire[3];
char *hud_texts[20][3];
char *training_texts[45][3];

/* dev_map_magic (0x1FC4B0) is code in the ROM: never "MAPDATA". */
char dev_map_magic[1];

static void copy_bytes(void *dst, uint32_t a, size_t n)
{
    memcpy(dst, rom + a, n);
}

static void copy_words(void *dst, uint32_t a, size_t n)
{
    uint16_t *d = dst;
    size_t i;
    for (i = 0; i < n; i++)
        d[i] = ROM16(a + i * 2);
}

/* ROM string pointers -> the host's strings (the text files; NULL stays NULL). */
static void ptr_table(void **dst, uint32_t a, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
        dst[i] = (void *)host_text(a + i * 4);
}

/* Big-endian fields of copied structs to native order. */
static void swap_fields(void *tab, size_t n, size_t size, size_t off, char kind)
{
    uint8_t *p = tab;
    size_t i;
    for (i = 0; i < n; i++, p += size) {
        if (kind == 'w') {
            uint16_t v = be16(p + off);
            memcpy(p + off, &v, 2);
        } else {
            uint32_t v = be32(p + off);
            memcpy(p + off, &v, 4);
        }
    }
}

void load_rom_tables(void)
{
    copy_bytes(anims, 0x030b32, sizeof anims);
    swap_fields(anims, 689, 8, 6, 'w');
    copy_words(anim_starts, 0x0320ba, 1986);
    copy_bytes(map_descs, 0x152b12, sizeof map_descs);
    swap_fields(map_descs, 136, 24, 0, 'l');
    swap_fields(map_descs, 136, 24, 4, 'l');
    swap_fields(map_descs, 136, 24, 8, 'l');
    swap_fields(map_descs, 136, 24, 12, 'l');
    swap_fields(map_descs, 136, 24, 16, 'l');
    swap_fields(map_descs, 136, 24, 20, 'w');
    swap_fields(map_descs, 136, 24, 22, 'w');
    copy_bytes(intro_cues, 0x1b8c68, sizeof intro_cues);
    swap_fields(intro_cues, 32, 6, 0, 'w');
    swap_fields(intro_cues, 32, 6, 2, 'l');
    copy_words(hud_msg_times, 0x1c6e86, 64);
    copy_words(persuade_guard, 0x1c6eb0, 64);
    copy_words(persuade_enforcer, 0x1c6eb8, 64);
    copy_words(persuade_agent, 0x1c6ec0, 64);
    copy_bytes(demo_weapons, 0x1c6ec8, sizeof demo_weapons);
    copy_bytes(training_static_sets, 0x1c6ed0, sizeof training_static_sets);
    copy_bytes(training_starts, 0x1c6efc, sizeof training_starts);
    copy_bytes(training_agent_sets, 0x1c6f1c, sizeof training_agent_sets);
    copy_words(n_a_offset, 0x1c6f40, 64);
    copy_bytes(pass_chars, 0x1c6f48, sizeof pass_chars);
    copy_bytes(pass_weapons, 0x1c6f68, sizeof pass_weapons);
    copy_bytes(cheat_weapons, 0x1c6f70, sizeof cheat_weapons);
    copy_bytes(tile_blocks, 0x1c6f78, sizeof tile_blocks);
    copy_words(stand_frames, 0x1c6fa2, 64);
    copy_words(walk_frames, 0x1c6fcc, 64);
    copy_words(aim_frames, 0x1c6ff6, 64);
    copy_words(agent_stand_frames, 0x1c704a, 64);
    copy_words(agent_walk_frames, 0x1c7074, 64);
    copy_words(agent_aim_frames, 0x1c709e, 64);
    copy_bytes(item_alert, 0x1c70f2, sizeof item_alert);
    copy_bytes(weapon_uses_ammo, 0x1c7107, sizeof weapon_uses_ammo);
    copy_words(weapon_range, 0x1c7132, 64);
    copy_words(sight_range, 0x1c715c, 64);
    copy_bytes(item_flag, 0x1c7186, sizeof item_flag);
    copy_bytes(held_reaction, 0x1c719b, sizeof held_reaction);
    copy_words(ammo_cost, 0x1c71b0, 64);
    copy_words(max_ammo, 0x1c71da, 64);
    pistol_ammo = (short)ROM16(0x1c71de);
    copy_words(item_weight, 0x1c7258, 390);
    copy_bytes(terr_map, 0x1c7564, sizeof terr_map);
    swap_fields(terr_map, 50, 16, 0, 'w');
    swap_fields(terr_map, 50, 16, 2, 'w');
    copy_words(terr_pos, 0x1c7884, 64);
    copy_bytes(syndicate_colors, 0x1c78d8, sizeof syndicate_colors);
    copy_words(mod_research_init, 0x1c78e2, 64);
    copy_words(weapon_research_init, 0x1c7906, 64);
    copy_bytes(weapon_avail_init, 0x1c792e, sizeof weapon_avail_init);
    ptr_table((void **)agent_names, 0x1c7942, 70);
    copy_words(research_rates, 0x1c7a5a, 64);
    copy_words(research_max_mult, 0x1c7a6c, 64);
    copy_bytes(person_types, 0x1c7a70, sizeof person_types);
    swap_fields(person_types, 21, 6, 0, 'w');
    swap_fields(person_types, 21, 6, 2, 'w');
    swap_fields(person_types, 21, 6, 4, 'w');
    copy_bytes(person_hp, 0x1c7aa0, sizeof person_hp);
    copy_bytes(person_drug, 0x1c7aa3, sizeof person_drug);
    copy_words(item_types, 0x1c7aa8, 64);
    copy_bytes(object_types, 0x1c7ac2, sizeof object_types);
    swap_fields(object_types, 16, 8, 0, 'w');
    swap_fields(object_types, 16, 8, 2, 'w');
    swap_fields(object_types, 16, 8, 4, 'w');
    swap_fields(object_types, 16, 8, 6, 'w');
    copy_bytes(vehicle_types, 0x1c7b1a, sizeof vehicle_types);
    copy_bytes(route_ops, 0x1c7b2c, sizeof route_ops);
    copy_words(route_args, 0x1c7b38, 64);
    copy_bytes(objective_kinds, 0x1c7b44, sizeof objective_kinds);
    copy_words(objective_pointers, 0x1c7b50, 64);
    copy_bytes(mod_table, 0x1c7ba2, sizeof mod_table);
    swap_fields(mod_table, 19, 12, 2, 'l');
    swap_fields(mod_table, 19, 12, 8, 'w');
    copy_bytes(weapon_table, 0x1c7c86, sizeof weapon_table);
    swap_fields(weapon_table, 21, 20, 2, 'l');
    swap_fields(weapon_table, 21, 20, 6, 'w');
    swap_fields(weapon_table, 21, 20, 8, 'l');
    swap_fields(weapon_table, 21, 20, 12, 'w');
    swap_fields(weapon_table, 21, 20, 14, 'l');
    ptr_table((void **)country_names, 0x1c7e2c, 150);
    ptr_table((void **)txt_cryo_stasis, 0x1c8084, 32);
    ptr_table((void **)txt_take_weapon, 0x1c8090, 32);
    ptr_table((void **)txt_destroy_car, 0x1c809c, 32);
    ptr_table((void **)txt_use_car, 0x1c80a8, 32);
    ptr_table((void **)txt_evacuate, 0x1c80b4, 32);
    ptr_table((void **)txt_persuade, 0x1c80c0, 32);
    ptr_table((void **)txt_protect, 0x1c80cc, 32);
    ptr_table((void **)txt_assassinate, 0x1c80d8, 32);
    ptr_table((void **)txt_destroy_enforcers, 0x1c80e4, 32);
    ptr_table((void **)txt_eliminate_agents, 0x1c80f0, 32);
    ptr_table((void **)txt_take_object, 0x1c80fc, 32);
    ptr_table((void **)txt_eliminate_guards, 0x1c8108, 32);
    ptr_table((void **)txt_eliminate_civilians, 0x1c8114, 32);
    ptr_table((void **)txt_mission_complete, 0x1c8120, 32);
    ptr_table((void **)txt_press_start, 0x1c812c, 32);
    ptr_table((void **)txt_mission_failed, 0x1c8138, 32);
    ptr_table((void **)txt_paused, 0x1c8144, 32);
    ptr_table((void **)txt_mission_brief, 0x1c8150, 32);
    ptr_table((void **)txt_research, 0x1c8168, 32);
    ptr_table((void **)txt_mission_debriefing, 0x1c8174, 32);
    ptr_table((void **)txt_enter_passcode, 0x1c818c, 32);
    ptr_table((void **)txt_passcode, 0x1c8198, 32);
    ptr_table((void **)txt_invalid_passcode, 0x1c81a4, 32);
    ptr_table((void **)txt_start_game, 0x1c81bc, 32);
    ptr_table((void **)txt_training_mode, 0x1c81c8, 32);
    ptr_table((void **)txt_one_player, 0x1c81d4, 32);
    ptr_table((void **)txt_two_players, 0x1c81e0, 32);
    ptr_table((void **)txt_cancel, 0x1c8204, 32);
    ptr_table((void **)txt_team, 0x1c8210, 32);
    ptr_table((void **)txt_mods, 0x1c821c, 32);
    ptr_table((void **)txt_equip, 0x1c8228, 32);
    ptr_table((void **)txt_transfer, 0x1c8234, 32);
    ptr_table((void **)txt_sell, 0x1c8240, 32);
    ptr_table((void **)txt_purchase, 0x1c824c, 32);
    ptr_table((void **)txt_select, 0x1c8258, 32);
    ptr_table((void **)txt_deselect, 0x1c8264, 32);
    ptr_table((void **)txt_replace, 0x1c8270, 32);
    ptr_table((void **)txt_delete, 0x1c82a0, 32);
    ptr_table((void **)txt_map, 0x1c82ac, 32);
    ptr_table((void **)txt_pop, 0x1c82c4, 32);
    ptr_table((void **)txt_stat, 0x1c82d0, 32);
    ptr_table((void **)txt_tax, 0x1c82dc, 32);
    ptr_table((void **)txt_very_happy, 0x1c8300, 32);
    ptr_table((void **)txt_happy, 0x1c830c, 32);
    ptr_table((void **)txt_content, 0x1c8318, 32);
    ptr_table((void **)txt_unhappy, 0x1c8324, 32);
    ptr_table((void **)txt_discontent, 0x1c8330, 32);
    ptr_table((void **)txt_rebellious, 0x1c833c, 32);
    ptr_table((void **)txt_empty, 0x1c8348, 32);
    ptr_table((void **)txt_cost, 0x1c8354, 3);
    ptr_table((void **)txt_ammo, 0x1c8360, 3);
    ptr_table((void **)txt_range, 0x1c836c, 3);
    ptr_table((void **)txt_shot, 0x1c8378, 3);
    ptr_table((void **)txt_automatic, 0x1c8390, 32);
    ptr_table((void **)txt_heavy, 0x1c839c, 32);
    ptr_table((void **)txt_assault, 0x1c83a8, 32);
    ptr_table((void **)txt_miscellaneous, 0x1c83b4, 32);
    ptr_table((void **)txt_funding, 0x1c83cc, 32);
    ptr_table((void **)txt_funding_up, 0x1c83f0, 32);
    ptr_table((void **)txt_funding_down, 0x1c83fc, 32);
    ptr_table((void **)txt_researching, 0x1c8408, 32);
    ptr_table((void **)txt_mission_status, 0x1c8438, 32);
    ptr_table((void **)txt_completed, 0x1c8444, 32);
    ptr_table((void **)txt_abandoned, 0x1c8450, 32);
    ptr_table((void **)txt_failed, 0x1c845c, 32);
    ptr_table((void **)txt_agents_used, 0x1c8468, 32);
    ptr_table((void **)txt_new_agents_gained, 0x1c8474, 32);
    ptr_table((void **)txt_enemy_agents_killed, 0x1c84b0, 32);
    ptr_table((void **)txt_civilians_killed, 0x1c84c8, 32);
    ptr_table((void **)txt_enforcers_killed, 0x1c84d4, 32);
    ptr_table((void **)txt_guards_killed, 0x1c84e0, 32);
    ptr_table((void **)txt_people_persuaded, 0x1c84ec, 32);
    ptr_table((void **)txt_hit_accuracy, 0x1c84f8, 32);
    ptr_table((void **)txt_n_a, 0x1c8504, 32);
    ptr_table((void **)txt_research_on, 0x1c8510, 32);
    ptr_table((void **)txt_new_weaponry, 0x1c851c, 32);
    ptr_table((void **)txt_to_research_dept, 0x1c8528, 32);
    ptr_table((void **)txt_mission_statistics, 0x1c8534, 32);
    ptr_table((void **)mod_descriptions, 0x1c8540, 54);
    ptr_table((void **)mod_names, 0x1c8618, 54);
    ptr_table((void **)weapon_names, 0x1c86f0, 99);
    copy_bytes(intro_captions, 0x1c887c, sizeof intro_captions);
    swap_fields(intro_captions, 21, 6, 0, 'w');
    swap_fields(intro_captions, 21, 6, 2, 'l');
    ptr_table((void **)txt_info_complete, 0x1c88d0, 3);
    ptr_table((void **)txt_info_failed, 0x1c88dc, 3);
    ptr_table((void **)txt_new_empire, 0x1c88e8, 3);
    ptr_table((void **)hud_texts, 0x1c88f4, 60);
    ptr_table((void **)training_texts, 0x1c89e4, 135);
}
