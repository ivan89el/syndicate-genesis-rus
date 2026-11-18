// Host: SDL window, input, frame pacing, the ROM dump prompt and the asset files beside the exe.
#include "../port.h"
#include "assets.hpp"
#include "audio.hpp"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

extern "C" void game_main(void);

uint8_t rom[0x200000];
int int_mask = 7;
void (*vint_handler)(void);
void (*hint_handler)(void);

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Gamepad *gamepad;
static uint32_t pixels[320 * 240];
static uint64_t next_tick;
static uint32_t frame_count;
static bool headless;

// --plan FILE: lines "FRAME press|release BUTTON", "FRAME shot PATH", "FRAME vram|ram PATH", "FRAME exit" (testing)
struct PlanStep {
    std::string cmd, arg;
};
static std::multimap<uint32_t, PlanStep> plan;
static unsigned plan_held;

extern "C" uint32_t A68(const void *p) {
    auto *b = static_cast<const uint8_t *>(p);
    if (b >= ram && b < ram + sizeof ram) return 0xFF0000u + uint32_t(b - ram);
    if (b >= rom && b < rom + sizeof rom) return uint32_t(b - rom);
    std::fprintf(stderr, "A68: pointer %p is outside RAM and ROM\n", p);
    std::abort();
}

struct Region {
    uint32_t start, end;
};
static Region be_regions[16];
static int n_be_regions;

extern "C" void ram_be_region(uint32_t start, uint32_t end) {
    start &= 0xFFFF;
    end = ((end - 1) & 0xFFFF) + 1;
    for (int i = 0; i < n_be_regions; i++)
        if (be_regions[i].start == start) {
            be_regions[i].end = end;
            return;
        }
    if (n_be_regions == int(std::size(be_regions))) {
        std::fprintf(stderr, "ram_be_region: too many regions\n");
        std::abort();
    }
    be_regions[n_be_regions++] = {start, end};
}

extern "C" uint16_t bus_read16(uint32_t a) {
    a &= 0xFFFFFE;
    if (a >= 0xFF0000) {
        uint32_t o = a & 0xFFFF;
        for (int i = 0; i < n_be_regions; i++)
            if (o >= be_regions[i].start && o < be_regions[i].end) return be16(ram + o);
        uint16_t v;
        std::memcpy(&v, ram + o, 2);
        return v;
    }
    if (a < sizeof rom) return be16(rom + a);
    return 0;
}

extern "C" void untranslated(const char *what) {
    std::fprintf(stderr, "untranslated: %s\n", what);
    std::exit(2);
}

static unsigned key_buttons() {
    const bool *k = SDL_GetKeyboardState(nullptr);
    unsigned b = 0;
    if (k[SDL_SCANCODE_W]) b |= BTN_UP;
    if (k[SDL_SCANCODE_S]) b |= BTN_DOWN;
    if (k[SDL_SCANCODE_A]) b |= BTN_LEFT;
    if (k[SDL_SCANCODE_D]) b |= BTN_RIGHT;
    if (k[SDL_SCANCODE_SPACE]) b |= BTN_START;
    if (k[SDL_SCANCODE_KP_1]) b |= BTN_A;
    if (k[SDL_SCANCODE_KP_2]) b |= BTN_B;
    if (k[SDL_SCANCODE_KP_3]) b |= BTN_C;
    return b;
}

static unsigned pad_buttons() {
    if (!gamepad) return 0;
    auto btn = [](SDL_GamepadButton x) { return SDL_GetGamepadButton(gamepad, x); };
    int lx = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    int ly = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    unsigned b = 0;
    if (btn(SDL_GAMEPAD_BUTTON_DPAD_UP) || ly < -16000) b |= BTN_UP;
    if (btn(SDL_GAMEPAD_BUTTON_DPAD_DOWN) || ly > 16000) b |= BTN_DOWN;
    if (btn(SDL_GAMEPAD_BUTTON_DPAD_LEFT) || lx < -16000) b |= BTN_LEFT;
    if (btn(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || lx > 16000) b |= BTN_RIGHT;
    if (btn(SDL_GAMEPAD_BUTTON_START)) b |= BTN_START;
    if (btn(SDL_GAMEPAD_BUTTON_WEST)) b |= BTN_A;
    if (btn(SDL_GAMEPAD_BUTTON_SOUTH)) b |= BTN_B;
    if (btn(SDL_GAMEPAD_BUTTON_EAST)) b |= BTN_C;
    return b;
}

static unsigned held_buttons;

extern "C" unsigned host_buttons(int pad) { return pad == 0 ? held_buttons : 0; }

static void save_png(const std::string &path) {
    SDL_Surface *s = SDL_CreateSurfaceFrom(vdp_width(), vdp_height(), SDL_PIXELFORMAT_XRGB8888, pixels, 320 * 4);
    if (s) {
        SDL_SavePNG(s, path.c_str());
        SDL_DestroySurface(s);
    }
}

static void hint() {
    if (int_mask < 4 && hint_handler) hint_handler();
}

extern "C" void host_frame(void) {
    vdp_render(pixels, 320, hint);
    int w = vdp_width(), h = vdp_height();

    auto range = plan.equal_range(frame_count);
    for (auto it = range.first; it != range.second; ++it) {
        const PlanStep &s = it->second;
        static const std::map<std::string, unsigned> names = {
            {"up", BTN_UP}, {"down", BTN_DOWN}, {"left", BTN_LEFT}, {"right", BTN_RIGHT},
            {"a", BTN_A},   {"b", BTN_B},       {"c", BTN_C},       {"start", BTN_START}};
        if (s.cmd == "press" && names.count(s.arg)) plan_held |= names.at(s.arg);
        else if (s.cmd == "release" && names.count(s.arg)) plan_held &= ~names.at(s.arg);
        else if (s.cmd == "shot") save_png(s.arg);
        else if (s.cmd == "vram" || s.cmd == "ram") {
            std::ofstream o(s.arg, std::ios::binary);
            o.write(reinterpret_cast<const char *>(s.cmd == "vram" ? vdp_vram : ram), 0x10000);
        }
        else if (s.cmd == "exit") std::exit(0);
    }
    frame_count++;

    if (!headless) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) std::exit(0);
            if (e.type == SDL_EVENT_GAMEPAD_ADDED && !gamepad) gamepad = SDL_OpenGamepad(e.gdevice.which);
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED && gamepad && SDL_GetGamepadID(gamepad) == e.gdevice.which) {
                SDL_CloseGamepad(gamepad);
                gamepad = nullptr;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT) && !e.key.repeat)
                SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
        }
        SDL_UpdateTexture(texture, nullptr, pixels, 320 * 4);
        SDL_FRect src{0, 0, float(w), float(h)};
        SDL_SetRenderLogicalPresentation(renderer, w, h, SDL_LOGICAL_PRESENTATION_LETTERBOX);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, &src, nullptr);
        SDL_RenderPresent(renderer);
        next_tick += 1000000000ull / 60;
        uint64_t now = SDL_GetTicksNS();
        if (next_tick > now) SDL_DelayPrecise(next_tick - now);
        else if (now - next_tick > 100000000ull) next_tick = now;
        held_buttons = key_buttons() | pad_buttons();
    } else
        held_buttons = 0;
    held_buttons |= plan_held;

    if ((vdp_regs[1] & 0x20) && int_mask < 6 && vint_handler) {
        int saved = int_mask;
        int_mask = 7;
        vint_handler();
        int_mask = saved;
    }
}

// Ask for the ROM dump with the file dialog (blocks until it is answered).
static std::string ask_rom_path() {
    struct State {
        bool done = false;
        std::string path;
    } st;
    static const SDL_DialogFileFilter filters[] = {{"Mega Drive ROM", "gen;md;bin;smd"}, {"All files", "*"}};
    SDL_ShowOpenFileDialog(
        [](void *ud, const char *const *files, int) {
            auto *s = static_cast<State *>(ud);
            if (files && files[0]) s->path = files[0];
            s->done = true;
        },
        &st, window, filters, 2, nullptr, false);
    while (!st.done) {
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 50) && e.type == SDL_EVENT_QUIT) std::exit(0);
    }
    return st.path;
}

int main(int argc, char **argv) {
    std::string rom_path;
    int scale = 3;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--rom" && i + 1 < argc) rom_path = argv[++i];
        else if (a == "--headless") headless = true;
        else if (a == "--scale" && i + 1 < argc) scale = std::atoi(argv[++i]);
        else if (a == "--plan" && i + 1 < argc) {
            std::ifstream pf(argv[++i]);
            std::string line;
            while (std::getline(pf, line)) {
                std::istringstream ss(line);
                uint32_t fr;
                PlanStep s;
                if (!(ss >> fr >> s.cmd)) continue;
                std::getline(ss >> std::ws, s.arg);
                plan.emplace(fr, s);
            }
        } else {
            std::fprintf(stderr, "usage: %s [--rom DUMP] [--scale N] [--headless] [--plan FILE]\n", argv[0]);
            return 1;
        }
    }

    if (!SDL_Init(headless ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (!headless) {
        if (!SDL_CreateWindowAndRenderer("Syndicate", 320 * scale, 224 * scale, SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN, &window,
                                         &renderer)) {
            std::fprintf(stderr, "window: %s\n", SDL_GetError());
            return 1;
        }
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, 320, 240);
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }

    std::string dir = std::string(SDL_GetBasePath()) + "data/";
    std::string err;
    if (!assets::load(dir, rom, &err)) {
        if (rom_path.empty() && !headless) rom_path = ask_rom_path();
        if (rom_path.empty()) {
            std::fprintf(stderr, "%s\nNo ROM dump given (--rom).\n", err.c_str());
            return 1;
        }
        if (!assets::extract(rom_path, dir, &err) || !assets::load(dir, rom, &err)) {
            std::fprintf(stderr, "%s\n", err.c_str());
            if (!headless)
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Syndicate", err.c_str(), window);
            return 1;
        }
    }

    if (!headless) audio_init(dir);
    vdp_reset();
    next_tick = SDL_GetTicksNS();
    game_main();
    return 0;
}
