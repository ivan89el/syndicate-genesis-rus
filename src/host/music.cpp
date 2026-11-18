// The sound driver's music player (snd_driver.s), run by the audio host once per 50 Hz update. Each update
// builds the YM2612 register list the 68000 hands to the Z80: register, value pairs; 0xFF switches to the
// other register part, 0 ends the list.
#include "music.hpp"
#include "../port.h"

namespace music {

namespace {

const uint8_t key_codes[6] = {0x0, 0x1, 0x2, 0x4, 0x5, 0x6};
const uint16_t fnum_table[12] = {0x269, 0x28d, 0x2b4, 0x2dd, 0x309, 0x337, 0x368, 0x39c, 0x3d3, 0x40d, 0x44b, 0x48c};

struct Chan {
    uint8_t voice, vol;
};

bool fm_on, music_on, fade, track_req, row_read;
int fade_count, track_delay, speed, tick, rows_left, order_pos, effect;
uint32_t track, order, patterns, voices, row;
Chan chans[6];
std::vector<uint8_t> *list;

void put(int reg, int val) {
    list->push_back(uint8_t(reg));
    list->push_back(uint8_t(val));
}

// fm_key_off / fm_key_on
void key_off(int c) { put(0x28, key_codes[c]); }
void key_on(int c) { put(0x28, key_codes[c] | 0xF0); }

// Total level 0x7F on every operator (key off too for music_load), part I channels first.
void silence(bool keys) {
    int reg = 0x40;
    for (int d0 = 5; d0 >= 0; d0--) {
        if (d0 == 2) {
            list->push_back(0xFF);
            reg = 0x40;
        }
        for (int op = 0; op < 4; op++) put(reg + op * 4, 0x7F);
        if (keys) key_off(d0);
        reg++;
    }
}

// music_load
void load() {
    if (track_delay) {
        track_delay--;
        return;
    }
    speed = 7;
    tick = 0;
    silence(true);
    for (Chan &c : chans) c = {};
    order = track + ROM32(track + 8);
    patterns = track + ROM32(track + 0xC);
    voices = track + ROM32(track + 0x10);
    if (!fm_on) { // the Z80 driver is loaded with these
        put(0x22, 0);
        put(0x27, 0);
        put(0x2B, 0);
    }
    fm_on = true;
    rows_left = 0;
    order_pos = 0;
    row_read = false;
    music_on = true;
    track_req = false;
}

// music_fade_tick
void fade_tick() {
    if (!--fade_count) {
        fade = false;
        silence(false);
        for (int c = 5; c >= 0; c--) key_off(c);
    }
    music_on = false;
}

// fm_set_voice: voice v (1-based) into channel r of its part; keep: the channel's volume, else effect c's.
void set_voice(int r, Chan &ch, int v, bool keep, int param) {
    uint32_t a = voices + int16_t(v - 1) * 26;
    int reg = 0x30 + r, groups = 5, vol = -1;
    for (int op = 0; op < 4; op++, reg += 4) put(reg, ROM8(a++));
    if (keep) {
        if (ch.vol) vol = ch.vol;
    } else if (effect == 0xC)
        vol = ch.vol = uint8_t(0x7F - param);
    if (vol >= 0) {
        for (int op = 0; op < 4; op++, reg += 4) {
            int8_t tl = int8_t(ROM8(a++) + vol);
            put(reg, tl < 0 ? 0x7F : tl);
        }
        groups = 4;
    }
    for (int g = 0; g < groups; g++)
        for (int op = 0; op < 4; op++, reg += 4) put(reg, ROM8(a++));
    for (int op = 0; op < 4; op++, reg += 4) put(reg, 0);
    put(0xB0 + r, ROM8(a));
    put(0xB4 + r, ROM8(a + 1));
}

// fm_note_cell: cell = voice, note, effect, parameter on channel c. The tracks only use effects c (volume,
// with a voice), d (pattern break) and f (speed); the slides, vibrato and volume slide are left out.
void note_cell(int c, uint32_t cell) {
    int r = c >= 3 ? c - 3 : c, voice = cell >> 24, note = cell >> 16 & 0xFF, param = cell & 0xFF;
    Chan &ch = chans[c];
    effect = cell >> 8 & 0xFF;
    if (voice || note) {
        bool keep = !voice;
        if (keep) voice = ch.voice;
        ch.voice = uint8_t(voice);
        key_off(c);
        set_voice(r, ch, voice, keep, param);
    }
    if (note) { // fm_set_note
        uint16_t f = uint16_t((note - 1) / 12 << 11 | fnum_table[(note - 1) % 12]);
        put(0xA4 + r, f >> 8);
        put(0xA0 + r, f & 0xFF);
    }
    if (effect == 0xD) rows_left = 0;
    else if (effect == 0xF) {
        speed = param;
        tick = param - 1;
    } else if (effect == 0xE)
        key_off(r); // sic: the part's channel number
    if (note) key_on(c);
}

// fm_next_row: fetch the next row and key off the channels that get a note.
void next_row() {
    tick = speed;
    if (--rows_left < 0) {
        int16_t pat = int16_t(ROM16(order + order_pos));
        if (pat < 0) {
            order_pos = 0;
            pat = int16_t(ROM16(order));
        }
        order_pos += 2;
        row = patterns + uint32_t(pat) * 0x600;
        rows_left = 0x3F;
    }
    for (int c = 0; c < 6; c++)
        if (ROM8(row + c * 4 + 1) && ROM8(row + c * 4 + 2) != 3) key_off(c);
    row_read = true;
}

// fm_play_row
void play_row() {
    row_read = false;
    for (int c = 0; c < 6; c++, row += 4) {
        if (c == 3) list->push_back(0xFF);
        note_cell(c, ROM32(row));
    }
}

} // namespace

void start(uint32_t s) {
    track_delay = 5;
    track_req = true;
    track = s;
}

void stop() {
    if (fade) return;
    fade = true;
    fade_count = 5;
}

// snd_update's music part.
bool update(std::vector<uint8_t> &out) {
    list = &out;
    out.clear();
    if (track_req && !fade) load();
    else if (fade) fade_tick();
    else if (fm_on && music_on) {
        if (!tick || !--tick) next_row();
        else if (row_read) play_row();
        else
            list->push_back(0xFF); // the slide loop's part switch; no track slides, so it writes nothing else
    } else
        return false;
    out.push_back(0);
    return true;
}

} // namespace music
