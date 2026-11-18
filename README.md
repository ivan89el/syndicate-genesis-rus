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

## Layout

- `decompiled/*.c`, `*.h`: C modules, one per original object file, with per-module headers (`syn.h` shared).
- `decompiled/*.s`: hand-written asm modules (boot, system, graphics, sound driver, ...) and data tables.
- `decompiled/libc/`: the developers' variants of Sierra C library modules; the rest is built from the
  toolchain's `LIB/SRC`.
- `decompiled/hw.inc`, `ram.inc`, `assets.inc`: hardware, RAM and asset-area addresses.
- `decompiled/syndicate.ld`: link order.
