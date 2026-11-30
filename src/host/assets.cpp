// The ROM's data (everything but code) as files: extracted once from the dump the player gives,
// loaded into the ROM image at startup. One file per range, named ADDR_label.bin (ADDR_label.txt for text);
// the samples as WAV files for the host to play.
#include "assets.hpp"
#include "graphics.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <sstream>
#include <vector>

namespace assets {

namespace {

enum Kind {
    BIN,
    TEXT,    // ADDR_label.txt: a NUL ends each line, other unprintable bytes are written {NN}
    NAMES,   // pointers to the agent names: agent_names.txt, a name per line
    STRINGS, // pointers to [en, fr, de] strings: a "key: string" line in each text_LANG.txt
    TABLE,   // columns of a table file (weapons.txt, mods.txt): see table_files
};

struct Range {
    uint32_t start;
    const char *name; // nullptr: nothing the port needs from here to the next range (code)
    Kind kind = BIN;
};

// Data ranges in address order: the code part's data blocks and the asset area by the labels the code uses.
const Range ranges[] = {
    {0x00069c, "boot_data"},
    {0x0037ec, nullptr},
    {0x026630, nullptr}, // game_text: the strings of the NAMES and STRINGS tables
    {0x02a010, nullptr},
    {0x02abc4, "rom_data"},
    {0x02fcac, nullptr},
    {0x030708, "logo_data"},
    {0x030b14, nullptr},
    {0x030b32, "anims"},
    {0x0320ba, "anim_starts"},
    {0x152b12, "map_descs"},
    {0x1537d4, nullptr}, // packed briefings: briefings_*.txt
    {0x1596d8, nullptr}, // the intro movie: gfx/intro/*.png
    {0x1b8c68, "intro_cues"},
    {0x1c5700, "list_panel_gfx"},
    {0x1c5a1a, "portrait_panel_gfx"},
    {0x1c5d36, "roster_panel_gfx"},
    {0x1c6056, "mod_panel_gfx"},
    {0x1c6370, "info_panel_gfx"},
    {0x1c6ac6, "credits_text", TEXT},
    {0x1c6e86, "hud_msg_times", TABLE},
    {0x1c6eb0, "persuade_guard", TABLE},
    {0x1c6eb8, "persuade_enforcer", TABLE},
    {0x1c6ec0, "persuade_agent", TABLE},
    {0x1c6ec8, "demo_weapons", TABLE},
    {0x1c6ed0, "training_static_sets", TABLE},
    {0x1c6efc, "training_starts", TABLE},
    {0x1c6f1c, "training_agent_sets", TABLE},
    {0x1c6f40, "n_a_offset", TABLE},
    {0x1c6f48, "pass_chars", TEXT},
    {0x1c6f68, "pass_weapons", TABLE},
    {0x1c6f70, "cheat_weapons", TABLE},
    {0x1c6f78, "tile_blocks", TABLE},
    {0x1c6fa2, "stand_frames", TABLE},
    {0x1c6fcc, "walk_frames", TABLE},
    {0x1c6ff6, "aim_frames", TABLE},
    {0x1c7020, "data_1c7020"},
    {0x1c704a, "agent_stand_frames", TABLE},
    {0x1c7074, "agent_walk_frames", TABLE},
    {0x1c709e, "agent_aim_frames", TABLE},
    {0x1c70c8, "data_1c70c8"},
    {0x1c70f2, "item_alert", TABLE},
    {0x1c7107, "weapon_uses_ammo", TABLE},
    {0x1c711c, "data_1c711c"},
    {0x1c7132, "weapon_range", TABLE},
    {0x1c715c, "sight_range", TABLE},
    {0x1c7186, "item_flag", TABLE},
    {0x1c719b, "held_reaction", TABLE},
    {0x1c71b0, "ammo_cost", TABLE},
    {0x1c71da, "max_ammo", TABLE}, // pistol_ammo is max_ammo[2]
    {0x1c7204, "data_1c7204"},
    {0x1c7258, "item_weight", TABLE},
    {0x1c7282, "data_1c7282"},
    {0x1c7564, "terr_map", TABLE},
    {0x1c7884, "terr_pos", TABLE},
    {0x1c78d8, "syndicate_colors", TABLE},
    {0x1c78e2, "mod_research_init", TABLE},
    {0x1c7906, "weapon_research_init", TABLE},
    {0x1c792e, "weapon_avail_init", TABLE},
    {0x1c7942, "agent_names", NAMES},
    {0x1c7a56, nullptr}, // agent_names end marker 0xFFFF0000
    {0x1c7a5a, "research_rates", TABLE},
    {0x1c7a6c, "research_max_mult", TABLE},
    {0x1c7a70, "person_types", TABLE},
    {0x1c7aa0, "person_hp", TABLE},
    {0x1c7aa3, "person_drug", TABLE},
    {0x1c7aa8, "item_types", TABLE},
    {0x1c7ac2, "object_types", TABLE},
    {0x1c7b1a, "vehicle_types", TABLE},
    {0x1c7b2c, "route_ops"},
    {0x1c7b38, "route_args"},
    {0x1c7b44, "objective_kinds"},
    {0x1c7b50, "objective_pointers"},
    {0x1c7ba2, "mod_table", TABLE},
    {0x1c7c86, "weapon_table", TABLE},
    {0x1c7e2c, "country_names", STRINGS},
    {0x1c8084, "txt_cryo_stasis", STRINGS},
    {0x1c8090, "txt_take_weapon", STRINGS},
    {0x1c809c, "txt_destroy_car", STRINGS},
    {0x1c80a8, "txt_use_car", STRINGS},
    {0x1c80b4, "txt_evacuate", STRINGS},
    {0x1c80c0, "txt_persuade", STRINGS},
    {0x1c80cc, "txt_protect", STRINGS},
    {0x1c80d8, "txt_assassinate", STRINGS},
    {0x1c80e4, "txt_destroy_enforcers", STRINGS},
    {0x1c80f0, "txt_eliminate_agents", STRINGS},
    {0x1c80fc, "txt_take_object", STRINGS},
    {0x1c8108, "txt_eliminate_guards", STRINGS},
    {0x1c8114, "txt_eliminate_civilians", STRINGS},
    {0x1c8120, "txt_mission_complete", STRINGS},
    {0x1c812c, "txt_press_start", STRINGS},
    {0x1c8138, "txt_mission_failed", STRINGS},
    {0x1c8144, "txt_paused", STRINGS},
    {0x1c8150, "txt_mission_brief", STRINGS},
    {0x1c8168, "txt_research", STRINGS},
    {0x1c8174, "txt_mission_debriefing", STRINGS},
    {0x1c818c, "txt_enter_passcode", STRINGS},
    {0x1c8198, "txt_passcode", STRINGS},
    {0x1c81a4, "txt_invalid_passcode", STRINGS},
    {0x1c81bc, "txt_start_game", STRINGS},
    {0x1c81c8, "txt_training_mode", STRINGS},
    {0x1c81d4, "txt_one_player", STRINGS},
    {0x1c81e0, "txt_two_players", STRINGS},
    {0x1c8204, "txt_cancel", STRINGS},
    {0x1c8210, "txt_team", STRINGS},
    {0x1c821c, "txt_mods", STRINGS},
    {0x1c8228, "txt_equip", STRINGS},
    {0x1c8234, "txt_transfer", STRINGS},
    {0x1c8240, "txt_sell", STRINGS},
    {0x1c824c, "txt_purchase", STRINGS},
    {0x1c8258, "txt_select", STRINGS},
    {0x1c8264, "txt_deselect", STRINGS},
    {0x1c8270, "txt_replace", STRINGS},
    {0x1c82a0, "txt_delete", STRINGS},
    {0x1c82ac, "txt_map", STRINGS},
    {0x1c82c4, "txt_pop", STRINGS},
    {0x1c82d0, "txt_stat", STRINGS},
    {0x1c82dc, "txt_tax", STRINGS},
    {0x1c8300, "txt_very_happy", STRINGS},
    {0x1c830c, "txt_happy", STRINGS},
    {0x1c8318, "txt_content", STRINGS},
    {0x1c8324, "txt_unhappy", STRINGS},
    {0x1c8330, "txt_discontent", STRINGS},
    {0x1c833c, "txt_rebellious", STRINGS},
    {0x1c8348, "txt_empty", STRINGS},
    {0x1c8354, "txt_cost", STRINGS},
    {0x1c8360, "txt_ammo", STRINGS},
    {0x1c836c, "txt_range", STRINGS},
    {0x1c8378, "txt_shot", STRINGS},
    {0x1c8390, "txt_automatic", STRINGS},
    {0x1c839c, "txt_heavy", STRINGS},
    {0x1c83a8, "txt_assault", STRINGS},
    {0x1c83b4, "txt_miscellaneous", STRINGS},
    {0x1c83cc, "txt_funding", STRINGS},
    {0x1c83f0, "txt_funding_up", STRINGS},
    {0x1c83fc, "txt_funding_down", STRINGS},
    {0x1c8408, "txt_researching", STRINGS},
    {0x1c8438, "txt_mission_status", STRINGS},
    {0x1c8444, "txt_completed", STRINGS},
    {0x1c8450, "txt_abandoned", STRINGS},
    {0x1c845c, "txt_failed", STRINGS},
    {0x1c8468, "txt_agents_used", STRINGS},
    {0x1c8474, "txt_new_agents_gained", STRINGS},
    {0x1c84b0, "txt_enemy_agents_killed", STRINGS},
    {0x1c84c8, "txt_civilians_killed", STRINGS},
    {0x1c84d4, "txt_enforcers_killed", STRINGS},
    {0x1c84e0, "txt_guards_killed", STRINGS},
    {0x1c84ec, "txt_people_persuaded", STRINGS},
    {0x1c84f8, "txt_hit_accuracy", STRINGS},
    {0x1c8504, "txt_n_a", STRINGS},
    {0x1c8510, "txt_research_on", STRINGS},
    {0x1c851c, "txt_new_weaponry", STRINGS},
    {0x1c8528, "txt_to_research_dept", STRINGS},
    {0x1c8534, "txt_mission_statistics", STRINGS},
    {0x1c8540, "mod_descriptions", STRINGS},
    {0x1c8618, "mod_names", STRINGS},
    {0x1c86f0, "weapon_names", STRINGS},
    {0x1c87d4, nullptr}, // weapon_names[19]: NULL
    {0x1c87e0, "intro_caption_texts", STRINGS},
    {0x1c887c, "intro_captions", TABLE},
    {0x1c88d0, "txt_info_complete", STRINGS},
    {0x1c88dc, "txt_info_failed", STRINGS},
    {0x1c88e8, "txt_new_empire", STRINGS},
    {0x1c88f4, "hud_texts", STRINGS},
    {0x1c89e4, "training_texts", STRINGS},
    {0x1c8c00, "data_1c8c00"},
    {0x1e38ca, "demo_input"},
    {0x1e3b16, "music"},
    {0x1ef934, "sample_table"},
    {0x1ef9f4, nullptr}, // samples: sfx/*.wav
    {0x1fc4b0, nullptr},
};

std::string file_name(const Range &r) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%06x_%s.%s", r.start, r.name, r.kind == TEXT ? "txt" : "bin");
    return buf;
}

const char *const langs[] = {"en", "fr", "de"};
const char *const names_file = "agent_names.txt";
// The strings of the NAMES table and of the STRINGS tables (by language, in table order).
std::vector<std::string> names, strings[3];

std::string text_file(int lang) {
    return std::string("text_") + langs[lang] + ".txt";
}

// Key of entry k of STRINGS range i: the label, with [k] when the table has more than one entry.
std::string key(size_t i, uint32_t k) {
    if (ranges[i + 1].start - ranges[i].start == 12) return ranges[i].name;
    return std::string(ranges[i].name) + "[" + std::to_string(k) + "]";
}

bool read_lines(const std::string &path, std::vector<std::string> *lines) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    for (std::string line; std::getline(f, line);) lines->push_back(line);
    return true;
}

// Font slots drawn as other characters, and their UTF-8 in the text files. The original "'" (a stray glyph
// in one French string) gets a private-use character.
const struct {
    char c;
    const char *u;
} glyphs[] = {
    {'[', "Ä"}, {'\\', "Ö"}, {']', "Ü"}, {'/', "'"},       {'\'', ""}, {'^', "/"},
    {'_', "&"},      {'a', "←"},  {'b', "→"}, {'c', "↑"}, {'d', "↓"},
};

// Byte c is written as itself: printable, not '{' and not taken by the glyph map.
bool plain(uint8_t c) {
    if (c < 0x20 || c >= 0x7F || c == '{') return false;
    for (auto &g : glyphs)
        if (g.c == char(c) || (g.u[0] == char(c) && !g.u[1])) return false;
    return true;
}

std::string to_text(const uint8_t *p, size_t size) {
    std::string s;
    for (size_t i = 0; i < size; i++) {
        char buf[8];
        auto g = std::find_if(std::begin(glyphs), std::end(glyphs), [&](auto &g) { return g.c == char(p[i]); });
        if (p[i] == 0)
            s += '\n';
        else if (g != std::end(glyphs))
            s += g->u;
        else if (plain(p[i]))
            s += char(p[i]);
        else {
            std::snprintf(buf, sizeof buf, "{%02X}", p[i]);
            s += buf;
        }
    }
    return s;
}

// The briefings: 3 ROM pointers (one per language) to packed blocks, unpacked a table of 50 offsets to each
// mission's title and description strings, the strings in mission order after it.
const uint32_t brief_texts = 0x1537D4;
const int n_missions = 50;
std::string briefs[3];

std::string brief_file(int lang) {
    return std::string("briefings_") + langs[lang] + ".txt";
}

// LZSS as the game's unpack: 4 KB window from 0xFEE, flag bit set = literal, clear = 12-bit position +
// 4-bit length - 3.
std::vector<uint8_t> unpack(const uint8_t *src, size_t len) {
    std::vector<uint8_t> out;
    uint8_t win[0x1000] = {};
    const uint8_t *end = src + len;
    unsigned r = 0xFEE, flags = 0;
    for (;;) {
        flags >>= 1;
        if (!(flags & 0x100)) {
            if (src >= end) return out;
            flags = 0xFF00 | *src++;
        }
        if (flags & 1) {
            if (src >= end) return out;
            out.push_back(win[r] = *src++);
            r = (r + 1) & 0xFFF;
        } else {
            if (end - src < 2) return out;
            unsigned pos = (src[1] << 4 & 0xF00) | src[0], n = (src[1] & 0xF) + 3;
            src += 2;
            for (; n; n--) {
                out.push_back(win[r] = win[pos]);
                pos = (pos + 1) & 0xFFF;
                r = (r + 1) & 0xFFF;
            }
        }
    }
}

// The game bytes of text s; false at a character the fonts have no glyph for.
bool from_text(const std::string &s, std::string *d) {
    d->clear();
    for (size_t i = 0; i < s.size(); i++) {
        auto g = std::find_if(std::begin(glyphs), std::end(glyphs),
                              [&](auto &g) { return !s.compare(i, std::strlen(g.u), g.u); });
        if (s[i] == '\n')
            *d += '\0';
        else if (s[i] == '{') {
            *d += char(std::stoi(s.substr(i + 1, 2), nullptr, 16));
            i += 3;
        } else if (g != std::end(glyphs)) {
            *d += g->c;
            i += std::strlen(g->u) - 1;
        } else if (plain(uint8_t(s[i])))
            *d += s[i];
        else
            return false;
    }
    return true;
}

// The TABLE ranges: a text file per kind of entry, a row per entry and a column per table or table field.
struct Column {
    const char *name;
    uint32_t addr;
    int size, stride, first; // first: the row of the table's entry 0 ("-" in the rows before it)
    char format = 'u';       // u unsigned, d signed, x hex
    int count = 0;           // entries, 0 = to the last row ("-" in the rows after them)
    uint32_t base = 0;       // the ROM holds base + value * scale (a pointer into a table)
    int scale = 1;
};

// Weapon types 0-20. The shop table (weapon_table) starts at type 1 and ends with name 0xFF after type 20.
const uint32_t weapon_table = 0x1C7C86;
const Column weapon_columns[] = {
    {"name", weapon_table, 1, 20, 1},          {"cost", weapon_table + 2, 4, 20, 1},
    {"ammo", weapon_table + 6, 2, 20, 1},      {"shot", weapon_table + 8, 4, 20, 1},
    {"shop_range", weapon_table + 12, 2, 20, 1}, {"research", weapon_table + 14, 4, 20, 1},
    {"unlocks", weapon_table + 18, 1, 20, 1},  {"alert", 0x1C70F2, 1, 1, 0},
    {"uses_ammo", 0x1C7107, 1, 1, 0},          {"range", 0x1C7132, 2, 2, 0},
    {"sight", 0x1C715C, 2, 2, 0},              {"flag", 0x1C7186, 1, 1, 0},
    {"reaction", 0x1C719B, 1, 1, 0},           {"ammo_cost", 0x1C71B0, 2, 2, 0},
    {"max_ammo", 0x1C71DA, 2, 2, 0},           {"weight", 0x1C7258, 2, 2, 0},
    {"research_init", 0x1C7906, 2, 2, 1, 'd'}, {"avail", 0x1C792E, 1, 1, 1},
};

// Mods 0-17. mod_table ends with name 0xFF after mod 17.
const uint32_t mod_table = 0x1C7BA2;
const Column mod_columns[] = {
    {"name", mod_table, 1, 12, 0},          {"cost", mod_table + 2, 4, 12, 0},
    {"desc", mod_table + 6, 1, 12, 0},      {"research", mod_table + 8, 2, 12, 0},
    {"unlocks", mod_table + 10, 1, 12, 0},  {"research_init", 0x1C78E2, 2, 2, 0, 'd'},
};

// Research by funding level 0-8.
const Column research_columns[] = {
    {"rate", 0x1C7A5A, 2, 2, 0},
    {"max_mult", 0x1C7A6C, 2, 2, 0, 'u', 1},
};

// The mission files' person, item, object and vehicle types (row = type - 1).
const Column people_columns[] = {
    {"frame_base", 0x1C7A70, 2, 6, 0}, {"role", 0x1C7A72, 2, 6, 0, 'x'}, {"stats", 0x1C7A74, 2, 6, 0, 'x'},
    {"hp", 0x1C7AA0, 1, 1, 0, 'u', 3}, {"drug", 0x1C7AA3, 1, 1, 0, 'u', 5},
};
const Column item_columns[] = {
    {"weapon", 0x1C7AA8, 2, 2, 0},
};
const Column object_columns[] = {
    {"hp", 0x1C7AC2, 2, 8, 0},   {"frame_base", 0x1C7AC4, 2, 8, 0},
    {"type", 0x1C7AC6, 2, 8, 0}, {"flags", 0x1C7AC8, 2, 8, 0, 'x'},
};
const Column vehicle_columns[] = {
    {"hp", 0x1C7B1A, 1, 3, 0}, {"type", 0x1C7B1B, 1, 3, 0}, {"top_speed", 0x1C7B1C, 1, 3, 0},
};

// Territories 0-49 (terr_map) and the map label positions (terr_pos).
const uint32_t terr_map = 0x1C7564;
const Column territory_columns[] = {
    {"x", terr_map, 2, 16, 0},           {"y", terr_map + 2, 2, 16, 0},       {"label", terr_map + 4, 1, 16, 0},
    {"next1", terr_map + 5, 1, 16, 0},   {"next2", terr_map + 6, 1, 16, 0},   {"next3", terr_map + 7, 1, 16, 0},
    {"next4", terr_map + 8, 1, 16, 0},   {"next5", terr_map + 9, 1, 16, 0},   {"next6", terr_map + 10, 1, 16, 0},
    {"next7", terr_map + 11, 1, 16, 0},  {"next8", terr_map + 12, 1, 16, 0},  {"mission", terr_map + 13, 1, 16, 0},
    {"country", terr_map + 14, 1, 16, 0},
};
const Column label_columns[] = {
    {"x", 0x1C7884, 2, 4, 0},
    {"y", 0x1C7886, 2, 4, 0},
};

// Animation frame offsets by held weapon type (anim_starts index = frame_base + offset + direction).
// Only the first 21 entries of the aim tables are used; the rest stays in data_1c7020 / data_1c70c8.
const Column frame_columns[] = {
    {"stand", 0x1C6FA2, 2, 2, 0},       {"walk", 0x1C6FCC, 2, 2, 0},       {"aim", 0x1C6FF6, 2, 2, 0},
    {"agent_stand", 0x1C704A, 2, 2, 0}, {"agent_walk", 0x1C7074, 2, 2, 0}, {"agent_aim", 0x1C709E, 2, 2, 0},
};

// Persuasion by the persuader's level (stats bits 9-10).
const Column persuade_columns[] = {
    {"guard", 0x1C6EB0, 2, 2, 0},
    {"enforcer", 0x1C6EB8, 2, 2, 0},
    {"agent", 0x1C6EC0, 2, 2, 0},
};

// Weapon lists, 8 entries each.
const Column loadout_columns[] = {
    {"demo", 0x1C6EC8, 1, 1, 0},
    {"cheat", 0x1C6F70, 1, 1, 0},
    {"passcode", 0x1C6F68, 1, 1, 0},
};

// Training mode sets 0-3: agents and static objects to keep (lists ending in -1), the squad's starts.
const Column training_columns[] = {
    {"agent1", 0x1C6F1C, 1, 9, 0, 'd'},   {"agent2", 0x1C6F1D, 1, 9, 0, 'd'},  {"agent3", 0x1C6F1E, 1, 9, 0, 'd'},
    {"agent4", 0x1C6F1F, 1, 9, 0, 'd'},   {"agent5", 0x1C6F20, 1, 9, 0, 'd'},  {"agent6", 0x1C6F21, 1, 9, 0, 'd'},
    {"agent7", 0x1C6F22, 1, 9, 0, 'd'},   {"agent8", 0x1C6F23, 1, 9, 0, 'd'},  {"agent9", 0x1C6F24, 1, 9, 0, 'd'},
    {"static1", 0x1C6ED0, 1, 11, 0, 'd'}, {"static2", 0x1C6ED1, 1, 11, 0, 'd'}, {"static3", 0x1C6ED2, 1, 11, 0, 'd'},
    {"static4", 0x1C6ED3, 1, 11, 0, 'd'}, {"static5", 0x1C6ED4, 1, 11, 0, 'd'}, {"static6", 0x1C6ED5, 1, 11, 0, 'd'},
    {"static7", 0x1C6ED6, 1, 11, 0, 'd'}, {"static8", 0x1C6ED7, 1, 11, 0, 'd'}, {"static9", 0x1C6ED8, 1, 11, 0, 'd'},
    {"static10", 0x1C6ED9, 1, 11, 0, 'd'}, {"static11", 0x1C6EDA, 1, 11, 0, 'd'},
    {"x1", 0x1C6EFC, 1, 8, 0},            {"y1", 0x1C6EFD, 1, 8, 0},           {"x2", 0x1C6EFE, 1, 8, 0},
    {"y2", 0x1C6EFF, 1, 8, 0},            {"x3", 0x1C6F00, 1, 8, 0},           {"y3", 0x1C6F01, 1, 8, 0},
    {"x4", 0x1C6F02, 1, 8, 0},            {"y4", 0x1C6F03, 1, 8, 0},
};

const Column hud_columns[] = {
    {"time", 0x1C6E86, 2, 2, 0},
};
const Column tile_columns[] = {
    {"blocks", 0x1C6F78, 1, 1, 0, 'd'},
};
const Column syndicate_columns[] = {
    {"colour", 0x1C78D8, 1, 1, 0},
};
const Column language_columns[] = {
    {"n_a_x", 0x1C6F40, 2, 2, 0, 'u', 3},
};
// Intro captions: from movie frame, show intro_caption_texts entry text.
const Column caption_columns[] = {
    {"frame", 0x1C887C, 2, 6, 0},
    {"text", 0x1C887E, 4, 6, 0, 'u', 0, 0x1C87E0, 12},
};

const struct TableFile {
    const char *file;
    const char *notes;
    std::span<const Column> columns;
    int rows;
    uint32_t end;   // the 0xFF that ends the list, 0 = none
    int name = -1;  // column with the index into names (254 = none), for the comment after each row
    uint32_t names; // [en, fr, de] string pointers
} table_files[] = {
    {"weapons.txt",
     "# name: index into weapon_names, 254 = not in the shop. ammo (also what a bought weapon\n"
     "# comes with), shot (price per shot) and shop_range: what the shop shows. research_init: 2400 =\n"
     "# researched, 0 = can be researched, -1 = not yet. avail: what research shows for the weapon,\n"
     "# 0 = its name, 1-4 = AUTOMATIC, HEAVY, ASSAULT, MISCELLANEOUS.\n",
     weapon_columns, 21, weapon_table + 20 * 20, 0, 0x1C86F0},
    {"mods.txt",
     "# name: index into mod_names, desc: into mod_descriptions. research_init: 2400 = researched,\n"
     "# 0 = can be researched, -1 = not yet.\n",
     mod_columns, 18, mod_table + 18 * 12, 0, 0x1C8618},
    {"research.txt",
     "# id: funding level. rate: what a research step costs, times its cost. max_mult: the MAX the\n"
     "# research screen shows is research * max_mult * 24.\n",
     research_columns, 9, 0},
    {"people.txt",
     "# id: the mission file's person type - 1. hp: by its hp level - 1, drug: by its drug level - 1.\n",
     people_columns, 8, 0},
    {"items.txt", "# id: the mission file's item type - 1. weapon: the weapon type (weapons.txt).\n", item_columns,
     13, 0},
    {"objects.txt", "# id: the mission file's object type - 1.\n", object_columns, 11, 0},
    {"vehicles.txt", "# id: the mission file's vehicle type - 1.\n", vehicle_columns, 6, 0},
    {"territories.txt",
     "# x, y: the map point the label line ends at. label: row of map_labels.txt. next1-8: neighbouring\n"
     "# territories + 1, 0 = none. country: index into country_names.\n",
     territory_columns, 50, 0, 12, 0x1C7E2C},
    {"map_labels.txt", "# The territory label positions on the map.\n", label_columns, 21, 0},
    {"weapon_frames.txt",
     "# id: the held weapon type. The animation frame offsets of people (stand, walk, aim) and of\n"
     "# the player's agents (agent_*) holding it.\n",
     frame_columns, 21, 0},
    {"persuade.txt",
     "# id: the persuader's level (stats bits 9-10). The persuasion it needs to win over a guard,\n"
     "# an enforcer or an agent.\n",
     persuade_columns, 4, 0},
    {"loadouts.txt",
     "# Weapon types: demo = the attract demo's agents, cheat = the cheat passcodes' agents,\n"
     "# passcode = the weapons whose research a passcode records.\n",
     loadout_columns, 8, 0},
    {"training.txt",
     "# id: training set. agent1-9, static1-11: the agents and static objects it keeps (lists end at\n"
     "# -1). x1-y4: the squad's start tiles.\n",
     training_columns, 4, 0},
    {"hud_messages.txt", "# id: index into hud_texts. time: how long the message stays (frame time), 0 = it\n"
     "# only shows while no timed message is up.\n",
     hud_columns, 21, 0},
    {"tiles.txt", "# id: map tile type. blocks: whether the tile blocks movement (> 0).\n", tile_columns, 42, 0},
    {"syndicates.txt", "# id: syndicate (territory owner). colour: its colour on the world map.\n", syndicate_columns,
     10, 0},
    {"languages.txt", "# id: language (en, fr, de). n_a_x: the N/A label's x in pixels.\n", language_columns, 3, 0},
    {"intro_captions.txt",
     "# From movie frame, the intro shows caption text (intro_caption_texts entry; 0 is empty and\n"
     "# clears the caption).\n",
     caption_columns, 14, 0, 1, 0x1C87E0},
};

uint32_t column_addr(const Column &c, int row) {
    return c.addr + (row - c.first) * c.stride;
}

// Whether column c has an entry in row.
bool in_column(const Column &c, int row) {
    return row >= c.first && (!c.count || row < c.first + c.count);
}

const uint32_t sample_table = 0x1EF934;
const int n_samples = 12;
// The Z80 driver plays samples at the YM2612 timer A rate: 53267 Hz / (1024 - 0x3F6).
const uint32_t sample_rate = 5327;

// Sample n: 8-bit unsigned PCM as the driver streams it to the DAC.
std::vector<uint8_t> sample_wav(const std::vector<uint8_t> &d, int n) {
    const uint8_t *e = d.data() + sample_table + n * 16;
    uint32_t start = sample_table + (e[0] << 24 | e[1] << 16 | e[2] << 8 | e[3]), len = e[4] << 8 | e[5];
    std::vector<uint8_t> w;
    auto put = [&](uint32_t v, int bytes) {
        for (int i = 0; i < bytes; i++) w.push_back(uint8_t(v >> (8 * i)));
    };
    w.insert(w.end(), {'R', 'I', 'F', 'F'});
    put(36 + len, 4);
    w.insert(w.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
    put(16, 4);
    put(1, 2); // PCM
    put(1, 2); // mono
    put(sample_rate, 4);
    put(sample_rate, 4);
    put(1, 2);
    put(8, 2);
    w.insert(w.end(), {'d', 'a', 't', 'a'});
    put(len, 4);
    w.insert(w.end(), d.begin() + start, d.begin() + start + len);
    return w;
}

// The game's own check (rom_checksum): the longs below 0x1FC4B0, skipping the header checksum at 0x18C.
bool valid_dump(const std::vector<uint8_t> &d) {
    if (d.size() < 0x200000) return false;
    uint32_t sum = 0;
    for (uint32_t a = 0; a < 0x1FC4B0; a += 4) {
        if (a == 0x18C) continue;
        sum += uint32_t(d[a]) << 24 | d[a + 1] << 16 | d[a + 2] << 8 | d[a + 3];
    }
    return sum == 0x634B85AE;
}

} // namespace

std::string sample_file(int n) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "sfx/sample%02d.wav", n);
    return buf;
}

bool extract(const std::string &rom_path, const std::string &dir, std::string *err) {
    std::ifstream f(rom_path, std::ios::binary);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (!valid_dump(d)) {
        *err = "Not a Syndicate (USA, Europe) dump: " + rom_path;
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(dir + "sfx", ec);
    if (!graphics::extract(d, dir, err)) return false;
    auto write = [&](const std::string &name, const uint8_t *p, size_t size) {
        std::ofstream o(dir + name, std::ios::binary);
        o.write(reinterpret_cast<const char *>(p), size);
        if (!o) *err = "Cannot write " + dir + name;
        return bool(o);
    };
    std::string name_lines, text_lines[3];
    auto str = [&](uint32_t slot) {
        const uint8_t *s = d.data() + (d[slot] << 24 | d[slot + 1] << 16 | d[slot + 2] << 8 | d[slot + 3]);
        return to_text(s, std::strlen(reinterpret_cast<const char *>(s)));
    };
    for (size_t i = 0; i + 1 < std::size(ranges); i++) {
        if (!ranges[i].name) continue;
        const uint8_t *p = d.data() + ranges[i].start;
        size_t size = ranges[i + 1].start - ranges[i].start;
        if (ranges[i].kind == NAMES) {
            for (uint32_t k = 0; k < size / 4; k++) name_lines += str(ranges[i].start + k * 4) + "\n";
        } else if (ranges[i].kind == STRINGS) {
            for (uint32_t k = 0; k < size / 12; k++)
                for (int lang = 0; lang < 3; lang++)
                    text_lines[lang] += key(i, k) + ": " + str(ranges[i].start + k * 12 + lang * 4) + "\n";
        } else if (ranges[i].kind == TEXT) {
            std::string s = to_text(p, size);
            if (!write(file_name(ranges[i]), reinterpret_cast<const uint8_t *>(s.data()), s.size())) return false;
        } else if (ranges[i].kind == BIN && !write(file_name(ranges[i]), p, size))
            return false;
    }
    for (auto &tf : table_files) {
        std::string w = tf.notes;
        char buf[32], hex[16];
        auto width = [](const Column &c) { return std::max<int>(6, std::strlen(c.name)); };
        auto value = [&](const Column &c, int t) {
            uint32_t v = 0;
            for (int k = 0; k < c.size; k++) v = v << 8 | d[column_addr(c, t) + k];
            return (v - c.base) / c.scale;
        };
        w += "#   id";
        for (auto &c : tf.columns) {
            std::snprintf(buf, sizeof buf, " %*s", width(c), c.name);
            w += buf;
        }
        w += "\n";
        for (int t = 0; t < tf.rows; t++) {
            std::snprintf(buf, sizeof buf, "%6d", t);
            w += buf;
            for (auto &c : tf.columns) {
                uint32_t v = in_column(c, t) ? value(c, t) : 0;
                std::snprintf(hex, sizeof hex, "0x%04X", unsigned(v));
                if (!in_column(c, t))
                    std::snprintf(buf, sizeof buf, " %*s", width(c), "-");
                else if (c.format == 'd')
                    std::snprintf(buf, sizeof buf, " %*d", width(c), int32_t(v << (32 - 8 * c.size)) >> (32 - 8 * c.size));
                else if (c.format == 'x')
                    std::snprintf(buf, sizeof buf, " %*s", width(c), hex);
                else
                    std::snprintf(buf, sizeof buf, " %*u", width(c), unsigned(v));
                w += buf;
            }
            if (tf.name >= 0 && in_column(tf.columns[tf.name], t) && value(tf.columns[tf.name], t) != 0xFE)
                w += "  # " + str(tf.names + value(tf.columns[tf.name], t) * 12);
            w += "\n";
        }
        if (!write(tf.file, reinterpret_cast<const uint8_t *>(w.data()), w.size())) return false;
    }
    if (!write(names_file, reinterpret_cast<const uint8_t *>(name_lines.data()), name_lines.size())) return false;
    for (int lang = 0; lang < 3; lang++)
        if (!write(text_file(lang), reinterpret_cast<const uint8_t *>(text_lines[lang].data()), text_lines[lang].size()))
            return false;
    for (int lang = 0; lang < 3; lang++) {
        const uint8_t *e = d.data() + brief_texts + lang * 4;
        uint32_t packed = e[0] << 24 | e[1] << 16 | e[2] << 8 | e[3];
        std::vector<uint8_t> u = unpack(d.data() + packed + 2, d[packed] << 8 | d[packed + 1]);
        std::string s = to_text(u.data() + (u[0] << 8 | u[1]), u.size() - (u[0] << 8 | u[1]));
        if (!write(brief_file(lang), reinterpret_cast<const uint8_t *>(s.data()), s.size())) return false;
    }
    for (int n = 0; n < n_samples; n++) {
        std::vector<uint8_t> w = sample_wav(d, n);
        if (!write(sample_file(n), w.data(), w.size())) return false;
    }
    return true;
}

bool load(const std::string &dir, uint8_t *rom, std::string *err) {
    std::vector<std::string> name_lines, text_lines[3];
    if (!read_lines(dir + names_file, &name_lines)) {
        *err = "Missing asset " + dir + names_file;
        return false;
    }
    for (int lang = 0; lang < 3; lang++)
        if (!read_lines(dir + text_file(lang), &text_lines[lang])) {
            *err = "Missing asset " + dir + text_file(lang);
            return false;
        }
    auto no_glyph = [&](const std::string &file, size_t line) {
        *err = dir + file + " line " + std::to_string(line) + ": a character the fonts have no glyph for";
        return false;
    };
    names.clear();
    for (auto &s : strings) s.clear();
    for (size_t i = 0; i + 1 < std::size(ranges); i++) {
        if (!ranges[i].name) continue;
        uint32_t size = ranges[i + 1].start - ranges[i].start;
        if (ranges[i].kind == NAMES) {
            for (uint32_t k = 0; k < size / 4; k++) {
                names.emplace_back();
                if (k < name_lines.size() && !from_text(name_lines[k], &names.back())) return no_glyph(names_file, k + 1);
            }
            continue;
        }
        if (ranges[i].kind == STRINGS) {
            for (uint32_t k = 0; k < size / 12; k++)
                for (int lang = 0; lang < 3; lang++) {
                    size_t n = strings[lang].size();
                    std::string want = key(i, k) + ":";
                    if (n >= text_lines[lang].size() || text_lines[lang][n].compare(0, want.size(), want)) {
                        *err = dir + text_file(lang) + " line " + std::to_string(n + 1) + ": expected " + want;
                        return false;
                    }
                    std::string s = text_lines[lang][n].substr(want.size());
                    strings[lang].emplace_back();
                    if (!from_text(s.substr(s.compare(0, 1, " ") ? 0 : 1), &strings[lang].back()))
                        return no_glyph(text_file(lang), n + 1);
                }
            continue;
        }
        if (ranges[i].kind == TABLE) continue;
        std::ifstream f(dir + file_name(ranges[i]), std::ios::binary);
        if (ranges[i].kind == TEXT) {
            std::string s;
            if (!from_text(std::string(std::istreambuf_iterator<char>(f), {}), &s))
                return no_glyph(file_name(ranges[i]), std::count(s.begin(), s.end(), '\0') + 1);
            if (!f || s.size() != size) {
                *err = "Missing or wrong-sized asset " + dir + file_name(ranges[i]);
                return false;
            }
            std::copy(s.begin(), s.end(), rom + ranges[i].start);
        } else if (!f.read(reinterpret_cast<char *>(rom + ranges[i].start), size)) {
            *err = "Missing asset " + dir + file_name(ranges[i]);
            return false;
        }
    }
    if (name_lines.size() != names.size()) {
        *err = dir + names_file + ": expected " + std::to_string(names.size()) + " lines";
        return false;
    }
    for (int lang = 0; lang < 3; lang++)
        if (text_lines[lang].size() != strings[lang].size()) {
            *err = dir + text_file(lang) + ": expected " + std::to_string(strings[lang].size()) + " lines";
            return false;
        }
    for (auto &tf : table_files) {
        std::vector<std::string> lines;
        if (!read_lines(dir + tf.file, &lines)) {
            *err = "Missing asset " + dir + tf.file;
            return false;
        }
        int t = 0;
        for (size_t n = 0; n < lines.size(); n++) {
            std::istringstream row(lines[n].substr(0, lines[n].find('#')));
            std::string s;
            if (!(row >> s)) continue;
            bool ok = t < tf.rows && s == std::to_string(t);
            for (auto &c : tf.columns) {
                char *end = nullptr;
                ok = ok && row >> s;
                if (!ok || !in_column(c, t)) {
                    ok = ok && s == "-";
                    continue;
                }
                unsigned long v = std::strtoul(s.c_str(), &end, s.rfind("0x", 0) ? 10 : 16);
                ok = !*end;
                v = c.base + v * c.scale;
                for (int k = c.size - 1; k >= 0; k--, v >>= 8) rom[column_addr(c, t) + k] = uint8_t(v);
            }
            if (!ok || row >> s) {
                *err = dir + tf.file + " line " + std::to_string(n + 1) + ": expected id " + std::to_string(t) +
                       " and a number (or - where the column has no entry) per column";
                return false;
            }
            t++;
        }
        if (t != tf.rows) {
            *err = dir + tf.file + ": expected " + std::to_string(tf.rows) + " rows";
            return false;
        }
        if (tf.end) rom[tf.end] = 0xFF;
    }
    for (int lang = 0; lang < 3; lang++) {
        std::ifstream f(dir + brief_file(lang), std::ios::binary);
        if (!from_text(std::string(std::istreambuf_iterator<char>(f), {}), &briefs[lang]))
            return no_glyph(brief_file(lang), std::count(briefs[lang].begin(), briefs[lang].end(), '\0') + 1);
        if (!f || std::count(briefs[lang].begin(), briefs[lang].end(), '\0') != 2 * n_missions) {
            *err = "Missing asset or not " + std::to_string(2 * n_missions) + " lines in " + dir + brief_file(lang);
            return false;
        }
    }
    for (int n = 0; n < n_samples; n++)
        if (!std::filesystem::exists(dir + sample_file(n))) {
            *err = "Missing asset " + dir + sample_file(n);
            return false;
        }
    return graphics::load(dir, rom, err);
}

} // namespace assets

extern "C" const char *host_text(uint32_t slot) {
    using namespace assets;
    size_t entry = 0;
    for (size_t i = 0; i + 1 < std::size(ranges); i++) {
        const Range &r = ranges[i];
        uint32_t end = ranges[i + 1].start;
        bool in = slot >= r.start && slot < end;
        if (r.kind == NAMES && in) return names[(slot - r.start) / 4].c_str();
        if (r.kind != STRINGS) continue;
        if (in) return strings[(slot - r.start) / 4 % 3][entry + (slot - r.start) / 12].c_str();
        entry += (end - r.start) / 12;
    }
    return nullptr;
}

extern "C" const char *host_brief(int language, int mission) {
    const char *p = assets::briefs[language].c_str();
    for (int i = 0; i < 2 * mission; i++) p += std::strlen(p) + 1;
    return p;
}
