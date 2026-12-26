# Syndicate (Mega Drive) decompilation

A matching decompilation of the code part of Syndicate (USA, Europe) (En,Fr,De) for the Mega Drive / Genesis.
`decompiled/` rebuilds ROM 0x000000-0x030B13 (everything below the game assets) byte-identical to the original,
with the compiler the game was built with (Sierra C 3.1).

## Legal

Syndicate is still licensed, so this repo contains no game assets. The assets (graphics, maps, music, samples,
briefings: 0x030B14 onwards) are not built; `decompiled/assets.inc` only gives their addresses. The ROM dump
is not needed to build.

Reference dump: `Syndicate (USA, Europe) (En,Fr,De).gen`, 2 MiB, md5 `f8dbf7f08131243c18ed3626b10d2d55`.

## Build

```sh
make toolchain   # downloads the Sierra C 3.1 DOS toolchain into tools/match/toolchain (curl, unzip, dosbox)
make             # builds build/syndicate.gen and checks it
```

`make` (`make rom`) produces `build/syndicate.gen`, 199,444 bytes, and checks its md5 against the first 0x30B14
bytes of the original dump. The Sierra tools run under `tools/match/emu.py` (Python + unicorn, in `.venv`).

## Native port

`src/` is a native PC port built from the decompilation: SDL3 with a C++ host (`src/host/`: window, input, the
renderer, asset extraction) and the game in C (`src/game/`: the decompiled C modules plus the asm modules
ported to C), with the music played by the sound driver's music player on an emulated YM2612
([ymfm](https://github.com/aaronsgiles/ymfm), BSD-3-Clause, in `src/ymfm/`). Needs SDL3.

```sh
cmake -S . -B build/port -G Ninja
cmake --build build/port         # writes ./syndicate
./syndicate                      # [--rom DUMP] [--scale N] [--size W H]
```

The picture is 448 lines high (twice the console's 224) and as wide as the screen's or window's shape
(`--size W H` fixes it; `--size 320 224` gives the original layout). The menus and other screens are drawn at
the largest whole scale that fits, centred. In missions the map is drawn at its own pixel size around the
original view, so more of the city is visible (at 16:9 about 2.5 times as wide and high as on the console);
the HUD keeps its size at the bottom centre. What counts as "on screen" for targeting, sounds and two-player
movement grows with the view. Alt+Enter toggles fullscreen.

On first run it asks for the ROM dump, checks it, and extracts the game data to `data/` next to the executable
(the samples as WAV files in `data/sfx/`). Text is plain text, other control bytes written `{NN}`:
`data/text_en/fr/de.txt` hold the game's strings as `key: string` lines (key = the table label, `[n]` for
multi-entry tables; keys and line order must stay), `data/briefings_en/fr/de.txt` the mission briefings (a
title line and a description line per mission, 50 missions), `data/agent_names.txt` the 69 agent names and
`data/1c6ac6_credits_text.txt` the credits (English only, a line per string). Tables are text too, a row
per entry and a column per ROM table (`#` starts a comment, notes at the top of each):
`data/weapons.txt` (weapon types 0-20), `mods.txt` (mods 0-17), `research.txt` (funding levels),
`people.txt`, `items.txt`, `objects.txt`, `vehicles.txt` (the mission files' types), `territories.txt`,
`map_labels.txt` and `syndicates.txt` (the world map), `weapon_frames.txt`, `persuade.txt`, `loadouts.txt`,
`training.txt`, `hud_messages.txt`, `tiles.txt`, `languages.txt` and `intro_captions.txt`;
`data/1c6f48_pass_chars.txt` holds the 32 passcode characters (no newline).
Text is UTF-8: `Ä Ö Ü ' / & ← → ↑ ↓` load as the font slots `[ \ ] / ^ _ a b c d` that draw them; other characters
without a glyph are rejected.
The graphics are indexed PNGs in `data/gfx/`: colour indices 0-15 of 8x8 tiles, 16 tiles a row (scenery
animations a frame a row, weapon pictures and the intro frames in `data/gfx/intro/` down columns as the game
lays them out; people, vehicles and statics as whole sprites, from the pieces the game draws them with);
index 255 marks the cells that are not tiles. The colours stored in the files are only for
viewing: the game applies its own palettes. Packed graphics are stored unpacked.
The game's palettes are swatches in `data/gfx/palettes/`: a row of 16 squares (16x16 pixels) a palette line, read
from the squares' centres to the nearest Mega Drive colour level.
Controls: WASD = d-pad, Space = Start, numpad 1/2/3 = A/B/C; game controllers work through SDL
(X/A/B = A/B/C). In a mission (keyboard / controller): Q / L2+A panic, E / L2+B sleep, R / L2+X guard,
Delete / L1+L2+R1+R2 self destruct, G / Y group mode, T / L2+Y drop weapon, 1-4 select agent,
L1/R1 previous/next agent, Q / Y while paused quit the mission.
Saved games: on the strategy screens the menu button at the left of the title bar (above the icons; up from
the map icon or down from the mission start) opens a menu to save to or load from 4 slots, or quit; the main
menu's Load Game loads. A saved game is the game's whole work RAM, in `save/slot1-4.sav` next to the executable.

## Layout

- `decompiled/*.c`, `*.h`: C modules, one per original object file, with per-module headers (`syn.h` shared).
- `decompiled/*.s`: hand-written asm modules (boot, system, graphics, sound driver, ...) and data tables.
- `decompiled/libc/`: the developers' variants of Sierra C library modules; the rest is built from the
  toolchain's `LIB/SRC`.
- `decompiled/hw.inc`, `ram.inc`, `assets.inc`: hardware, RAM and asset-area addresses.
- `decompiled/syndicate.ld`: link order.

## License

The project has parts with different owners:

- **Port code:** the files in `src/` outside `src/game/` and `src/ymfm/`, `patches/` and the build files are
  under the [MIT License](https://opensource.org/license/mit).
- **Game code:** `decompiled/` and `src/game/` are decompiled and translated from the original Syndicate and
  stay © its original owners (Bullfrog Productions, Electronic Arts).
- **Game data:** not included; it is extracted from your own ROM and stays © its original owners.
- **Libraries:** `src/ymfm/` is [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles (BSD-3-Clause).
  The Windows release includes SDL3 (zlib license). 
