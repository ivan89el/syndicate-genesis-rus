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
#include <vector>

extern "C" void game_main(void);

uint8_t rom[0x200000];
int int_mask = 7;
void (*vint_handler)(void);
void (*hint_handler)(void);

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Gamepad *gamepad;
// The picture: 448 lines (twice the game's 224), as wide as the window's shape (or --size W H).
static std::vector<uint32_t> pixels;
static int out_w, out_h, fixed_w, fixed_h;
static uint64_t next_tick;
static uint32_t frame_count;
static bool headless;

// --plan FILE: lines "FRAME press|release BUTTON", "FRAME shot PATH", "FRAME ram PATH", "FRAME exit" (testing)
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
    if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000) return b; // L2 + face button: pad_actions
    if (btn(SDL_GAMEPAD_BUTTON_WEST)) b |= BTN_A;
    if (btn(SDL_GAMEPAD_BUTTON_SOUTH)) b |= BTN_B;
    if (btn(SDL_GAMEPAD_BUTTON_EAST)) b |= BTN_C;
    return b;
}

static unsigned key_actions() {
    const bool *k = SDL_GetKeyboardState(nullptr);
    unsigned a = 0;
    if (k[SDL_SCANCODE_Q]) a |= ACT_PANIC | ACT_QUIT;
    if (k[SDL_SCANCODE_E]) a |= ACT_SLEEP;
    if (k[SDL_SCANCODE_R]) a |= ACT_GUARD;
    if (k[SDL_SCANCODE_DELETE]) a |= ACT_DESTRUCT;
    if (k[SDL_SCANCODE_G]) a |= ACT_GROUP;
    if (k[SDL_SCANCODE_T]) a |= ACT_DROP;
    for (int n = 0; n < 4; n++)
        if (k[SDL_SCANCODE_1 + n]) a |= ACT_AGENT1 << n;
    return a;
}

static unsigned pad_actions() {
    if (!gamepad) return 0;
    auto btn = [](SDL_GamepadButton x) { return SDL_GetGamepadButton(gamepad, x); };
    bool l1 = btn(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), r1 = btn(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    bool l2 = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
    bool r2 = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
    if (l1 && l2 && r1 && r2) return ACT_DESTRUCT;
    if (!l2) {
        unsigned a = 0;
        if (btn(SDL_GAMEPAD_BUTTON_NORTH)) a |= ACT_GROUP | ACT_QUIT;
        if (l1 && !r2) a |= ACT_PREV;
        if (r1 && !r2) a |= ACT_NEXT;
        return a;
    }
    unsigned a = 0;
    if (btn(SDL_GAMEPAD_BUTTON_SOUTH)) a |= ACT_PANIC;
    if (btn(SDL_GAMEPAD_BUTTON_EAST)) a |= ACT_SLEEP;
    if (btn(SDL_GAMEPAD_BUTTON_WEST)) a |= ACT_GUARD;
    if (btn(SDL_GAMEPAD_BUTTON_NORTH)) a |= ACT_DROP;
    return a;
}

static unsigned held_buttons, held_actions;

extern "C" unsigned host_buttons(int pad) { return pad == 0 ? held_buttons : 0; }

extern "C" unsigned host_actions(void) { return held_actions; }

// Saved games: save/slotN.sav next to the executable.
static std::string slot_path(int n) { return std::string(SDL_GetBasePath()) + "save/slot" + std::to_string(n + 1) + ".sav"; }

extern "C" void host_map_gaps(int map, void (*put)(int col, int row, uint16_t cell0, uint16_t cell1)) {
    char name[32];
    std::snprintf(name, sizeof name, "patches/map_%02d.txt", map);
    std::ifstream f(std::string(SDL_GetBasePath()) + name);
    std::string line;
    while (std::getline(f, line)) {
        int col, row;
        unsigned a, b;
        if (line[0] != '#' && std::sscanf(line.c_str(), "%d %d %x %x", &col, &row, &a, &b) == 4) put(col, row, uint16_t(a), uint16_t(b));
    }
}

extern "C" int host_load_slot(int n, void *buf, unsigned size) {
    std::ifstream f(slot_path(n), std::ios::binary);
    return f.read(static_cast<char *>(buf), size) && f.peek() == EOF;
}

extern "C" int host_save_slot(int n, const void *buf, unsigned size) {
    SDL_CreateDirectory((std::string(SDL_GetBasePath()) + "save").c_str());
    std::ofstream f(slot_path(n), std::ios::binary);
    return f.write(static_cast<const char *>(buf), size) ? 1 : 0;
}

// The picture size for a window of w x h pixels (or the fixed one).
static void set_output(int w, int h) {
    int ow = fixed_w ? fixed_w : std::max(320, int(448.0 * w / std::max(h, 1) + 0.5)), oh = fixed_w ? fixed_h : 448;
    if (ow == out_w && oh == out_h) return;
    out_w = ow;
    out_h = oh;
    pixels.assign(size_t(out_w * out_h), 0);
    gfx_output(out_w, out_h);
    if (!renderer) return;
    if (texture) SDL_DestroyTexture(texture);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, out_w, out_h);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    SDL_SetRenderLogicalPresentation(renderer, out_w, out_h, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

static void save_png(const std::string &path) {
    SDL_Surface *s = SDL_CreateSurfaceFrom(out_w, out_h, SDL_PIXELFORMAT_XRGB8888, pixels.data(), out_w * 4);
    if (s) {
        SDL_SavePNG(s, path.c_str());
        SDL_DestroySurface(s);
    }
}

static void hint() {
    if (int_mask < 4 && hint_handler) hint_handler();
}

extern "C" void host_frame(void) {
    if (!headless) {
        int w, h;
        SDL_GetWindowSizeInPixels(window, &w, &h);
        set_output(w, h);
    }
    gfx_render(pixels.data(), out_w, hint);

    auto range = plan.equal_range(frame_count);
    for (auto it = range.first; it != range.second; ++it) {
        const PlanStep &s = it->second;
        static const std::map<std::string, unsigned> names = {
            {"up", BTN_UP}, {"down", BTN_DOWN}, {"left", BTN_LEFT}, {"right", BTN_RIGHT},
            {"a", BTN_A},   {"b", BTN_B},       {"c", BTN_C},       {"start", BTN_START}};
        if (s.cmd == "press" && names.count(s.arg)) plan_held |= names.at(s.arg);
        else if (s.cmd == "release" && names.count(s.arg)) plan_held &= ~names.at(s.arg);
        else if (s.cmd == "shot") save_png(s.arg);
        else if (s.cmd == "ram") {
            std::ofstream o(s.arg, std::ios::binary);
            o.write(reinterpret_cast<const char *>(ram), 0x10000);
        }
        else if (s.cmd == "exit") std::exit(0);
    }
    frame_count++;

    if (!headless) {
        SDL_Event e;
        bool paused;
        do {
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
            // Pause while the window does not have input focus.
            paused = !(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS);
            if (paused) SDL_WaitEventTimeout(nullptr, 100);
        } while (paused);
        SDL_UpdateTexture(texture, nullptr, pixels.data(), out_w * 4);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        next_tick += 1000000000ull / 60;
        uint64_t now = SDL_GetTicksNS();
        if (next_tick > now) SDL_DelayPrecise(next_tick - now);
        else if (now - next_tick > 100000000ull) next_tick = now;
        held_buttons = key_buttons() | pad_buttons();
        held_actions = key_actions() | pad_actions();
    } else
        held_buttons = 0;
    held_buttons |= plan_held;

    if (int_mask < 6 && vint_handler) {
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
        else if (a == "--size" && i + 2 < argc) {
            fixed_w = std::max(320, std::atoi(argv[++i]));
            fixed_h = std::max(224, std::atoi(argv[++i]));
        }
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
            std::fprintf(stderr, "usage: %s [--rom DUMP] [--scale N] [--size W H] [--headless] [--plan FILE]\n", argv[0]);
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
    }
    if (headless && !fixed_w) {
        fixed_w = 796;
        fixed_h = 448;
    }
    set_output(320 * scale, 224 * scale);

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
    next_tick = SDL_GetTicksNS();
    game_main();
    return 0;
}
