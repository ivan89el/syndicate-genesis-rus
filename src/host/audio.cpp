// Sound: the music on an emulated YM2612 (ymfm) driven by the driver's music player 50 times a second, and
// the samples (WAV files, one at a time like the DAC stream) mixed into one SDL audio stream.
#include "audio.hpp"
#include "../port.h"
#include "../ymfm/ymfm_opn.h"
#include "assets.hpp"
#include "music.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace {

constexpr uint32_t chip_clock = 7670453; // NTSC 68000 clock

ymfm::ymfm_interface chip_intf;
ymfm::ym2612 chip(chip_intf);
uint32_t rate; // the chip's sample rate, clock / 144
uint32_t update_phase;
std::vector<uint8_t> list;

SDL_AudioStream *stream;
SDL_Mutex *mutex;
std::string data_dir;
std::vector<float> samples[12]; // stereo float at rate, loaded on first use
const std::vector<float> *sample;
size_t sample_pos;
std::vector<float> buf;

// The Z80 driver's list writer, on its buffer at Z80 0x1000 (each list is copied to the start). Register
// 0x28 (key on/off) goes to part I, 0xFF switches parts and the next byte is a register even when it is
// the end marker: then the writer runs on through what is left of a longer earlier list.
uint8_t z80_buf[0xF00];

void apply_list() {
    std::copy(list.begin(), list.end(), z80_buf);
    bool part2 = false;
    for (size_t i = 0; z80_buf[i];) {
        uint8_t reg = z80_buf[i++];
        if (reg == 0x28) {
            chip.write_address(reg);
            chip.write_data(z80_buf[i++]);
            continue;
        }
        if (reg == 0xFF) {
            part2 = !part2;
            reg = z80_buf[i++];
        }
        if (reg == 0xFE) {
            part2 = false;
            reg = 0;
        }
        if (part2) {
            chip.write_address_hi(reg);
            chip.write_data_hi(z80_buf[i++]);
        } else {
            chip.write_address(reg);
            chip.write_data(z80_buf[i++]);
        }
    }
}

void SDLCALL callback(void *, SDL_AudioStream *s, int additional, int) {
    int frames = additional / int(sizeof(float) * 2);
    if (frames <= 0) return;
    buf.resize(size_t(frames) * 2);
    SDL_LockMutex(mutex);
    for (int i = 0; i < frames; i++) {
        if ((update_phase += 50) >= rate) {
            update_phase -= rate;
            if (music::update(list)) apply_list();
        }
        ymfm::ym2612::output_data out;
        chip.generate(&out);
        buf[i * 2] = out.data[0] / 32768.0f;
        buf[i * 2 + 1] = out.data[1] / 32768.0f;
    }
    if (sample) {
        // The DAC takes one of the chip's six output slots: a full-scale sample is 1/6 of the mix.
        size_t n = std::min(buf.size(), sample->size() - sample_pos);
        for (size_t i = 0; i < n; i++) buf[i] += (*sample)[sample_pos + i] / 6;
        sample_pos += n;
        if (sample_pos >= sample->size()) sample = nullptr;
    }
    SDL_UnlockMutex(mutex);
    SDL_PutAudioStreamData(s, buf.data(), int(buf.size() * sizeof(float)));
}

} // namespace

void audio_init(const std::string &dir) {
    data_dir = dir;
    mutex = SDL_CreateMutex();
    chip.reset();
    rate = chip.sample_rate(chip_clock);
    SDL_AudioSpec spec{SDL_AUDIO_F32, 2, int(rate)};
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, callback, nullptr);
    if (!stream) {
        SDL_Log("audio: %s", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(stream);
    // The game ends with exit(): stop the callback before the chip and buffers go away.
    std::atexit([] { SDL_DestroyAudioStream(stream); });
}

extern "C" void host_music_start(uint32_t track) {
    if (!stream) return;
    SDL_LockMutex(mutex);
    music::start(track);
    SDL_UnlockMutex(mutex);
}

extern "C" void host_music_stop(void) {
    if (!stream) return;
    SDL_LockMutex(mutex);
    music::stop();
    SDL_UnlockMutex(mutex);
}

extern "C" void host_sample(int n) {
    if (!stream) return;
    std::vector<float> &pcm = samples[n];
    if (pcm.empty()) {
        std::string path = data_dir + assets::sample_file(n);
        SDL_AudioSpec spec, dst{SDL_AUDIO_F32, 2, int(rate)};
        Uint8 *wav = nullptr, *out = nullptr;
        Uint32 len = 0;
        int out_len = 0;
        if (SDL_LoadWAV(path.c_str(), &spec, &wav, &len) && SDL_ConvertAudioSamples(&spec, wav, int(len), &dst, &out, &out_len))
            pcm.assign((float *)out, (float *)out + out_len / sizeof(float));
        else
            SDL_Log("cannot load %s: %s", path.c_str(), SDL_GetError());
        SDL_free(wav);
        SDL_free(out);
        if (pcm.empty()) return;
    }
    SDL_LockMutex(mutex);
    sample = &pcm;
    sample_pos = 0;
    SDL_UnlockMutex(mutex);
}

extern "C" int host_sample_playing(void) {
    if (!stream) return 0;
    SDL_LockMutex(mutex);
    bool playing = sample != nullptr;
    SDL_UnlockMutex(mutex);
    return playing;
}
