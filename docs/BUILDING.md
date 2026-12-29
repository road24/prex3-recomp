# Building and running

How to build the port for each platform, run it, and control it. Building the rebuilt executable with the original
compilers is a separate procedure, described in [VERIFICATION.md](VERIFICATION.md).

Before the first build, supply `bin/PIU32.EXE` and run `tools/extract_waves.py` (the sound effects are compiled in). To run the
game, also supply the game data in `assets/PIU`. See [BRING-YOUR-OWN.md](BRING-YOUR-OWN.md).

All builds use the `Makefile` at the top of the repository and need `make` and Python 3. The build runs a Python script that turns
the sound effects in `assets/wave/` into C data. Each target builds into its own folder under `build/`.

| Command | Output | Platform |
| --- | --- | --- |
| `make` | `build/piu32.exe` | Windows, 32-bit (cross-compiled with MinGW) |
| `make linux` | `build/linux/piu32` | Linux, 32-bit |
| `make linux64` | `build/linux64/piu32` | Linux, 64-bit |
| `make switch` | `build/switch/piu32.nro` | Nintendo Switch homebrew |
| `make clean` | | removes all of `build/` (`make clean PLATFORM=linux`, `linux64` or `switch` removes only that platform's folder) |

## Requirements

The package names are those of Debian/Ubuntu. Every platform needs `make` and `python3`.

### Windows (cross-compiled from Linux)

- `gcc-mingw-w64-i686` (`i686-w64-mingw32-gcc`).
- `curl`, `sha256sum` and `tar`: the first `make` runs `tools/fetch_sdl2.sh`, which downloads SDL2 2.32.10's MinGW package into `third_party/` and checks its SHA-256.
- To run it on Linux: `wine`.

### Linux 64-bit

```sh
sudo apt install build-essential pkg-config libsdl2-dev libgl-dev libglu1-mesa-dev
```

### Linux 32-bit

```sh
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install build-essential gcc-multilib pkg-config libsdl2-dev:i386 libgl-dev:i386 libglu1-mesa-dev:i386
```

### Nintendo Switch

- [devkitPro](https://devkitpro.org/wiki/Getting_Started) with devkitA64 and libnx, installed in `/opt/devkitpro` (or set `DEVKITPRO`).
- The portlibs:

  ```sh
  sudo dkp-pacman -S switch-sdl2 switch-mesa
  ```

## Running

### Desktop

The game reads its data from the executable's folder: put (or link) `AUDIO`, `BGA`, `STEP`, `TITLE` and `Stage.cfg` from `assets/PIU/` next to `piu32`/`piu32.exe`, or point `PIU_DATA` at a folder that has them.

```sh
make linux64
mkdir -p build/linux64/run && cd build/linux64/run
for f in ../../../assets/PIU/*; do ln -sfn "$f" .; done
cp ../piu32 . && ./piu32
```

On Windows, copy `build/piu32.exe` into a folder that holds the five data items and start it from there.

Under Wine, `tools/run_wine.sh [seconds]` runs `build/piu32.exe` with the data linked from `assets/PIU/`.

Files the game writes:

| File | Where |
| --- | --- |
| `eeprom.bin` (settings, bookkeeping, high scores) | `~/.prex3/` on Linux, `%APPDATA%\prex3\` on Windows (`PIU_SAVE` moves it) |
| screenshots (F9), test results, calibration | the data folder (`PIU_DEV` moves them) |

### Nintendo Switch

1. Copy `AUDIO`, `BGA`, `STEP`, `TITLE` and `Stage.cfg` to `sdmc:/switch/prex3/` on the SD card (or upload them with an FTP server such as ftpd).
2. Copy `build/switch/piu32.nro` to the same folder, or send it from hbmenu's netloader (press Y in hbmenu):

   ```sh
   /opt/devkitpro/tools/bin/nxlink -a <switch-ip> -p prex3/piu32.nro build/switch/piu32.nro
   ```

   The `-p` path is relative to `sdmc:/switch/`.
3. Start it from hbmenu. `eeprom.bin` is written to the same folder.

The picture is shown at 4:3 with black bars at the sides.

## Controls

### Keyboard (desktop)

| | Player 1 | Player 2 |
| --- | --- | --- |
| Up-left | Q | Home / numpad 7 |
| Up-right | E | Page Up / numpad 9 |
| Center | S | numpad 5 |
| Down-left | Z | End / numpad 1 |
| Down-right | C | Page Down / numpad 3 |

F1 = TEST (setup menu), F2 = SERVICE (adds a credit), F3 or Esc = CLEAR, F5 / F6 = coin for player 1 / 2, F9 = screenshot.

### Nintendo Switch

One controller per player. Buttons are named by their label on the Switch.

| | Menus | During a song |
| --- | --- | --- |
| Up-left | L | L, D-pad up |
| Up-right | R | R, X |
| Center | Y, D-pad right | Y, D-pad right |
| Down-left | ZL | ZL, D-pad left, D-pad down |
| Down-right | ZR | ZR, A, B |

Minus = TEST (setup menu), Plus = SERVICE (adds a credit).

## Drawing on current hardware

The port is built with `PIU_MODERN_GL`, which holds the fixes that current graphics drivers need. The byte-for-byte
build never includes them. `make MODERN_GL=0` builds the port without them.

| # | Fix | Without it |
| --- | --- | --- |
| 1 | Textures that ask for `GL_CLAMP` use `GL_CLAMP_TO_EDGE` | A dark line where two pictures meet, clearest in fullscreen (the middle of the start screen) |

## Options

Developer options are read from the environment (desktop) or from a `.env` file in the `/dev` folder (the data folder on desktop, `sdmc:/switch/prex3/` on the Switch), one `NAME=value` per line.

| Option | Effect |
| --- | --- |
| `PIU_WINDOW_MODE=0/1/2` | fullscreen at 640x480 / a 640x480 window / borderless over the whole desktop |
| `PIU_LOG=<file>` | write the game's log (for example `PIU_LOG=/dev/piu.log`) |
| `PIU_AUDIO_OFFSET_MS=<ms>` | shift the music clock (each platform has a calibrated default) |
| `PIU_CALIBRATE=1` | measure the audio offset by playing; see `src/game/debug_hooks.cpp` |
| `PIU_SCRIPT=<file>` | run a scenario script (`tests/*.piu`) |
| `PIU_LOCKCHIP=prex3/none` | the lock chip. Unset: fits the unencrypted (null-packed) data. `prex3`: emulated chip, for the original encrypted data. `none`: no chip, the game stops with "Lock Error!!!" |

`src/game/debug_hooks.cpp` and `src/game/autotest.c` describe the rest.

## Tests

`tests/*.piu` are scenario scripts for the automation driver (`src/game/autotest.c`): they press pads and buttons through the emulated I/O board and check the game's state. A platform counts as validated when it passes them all; [STATUS.md](STATUS.md) says which ones have. [TEST-HARNESS.md](TEST-HARNESS.md) lists the scripts.

| Command | Runs the suite |
| --- | --- |
| `make test` | Windows build under Wine (`tools/run_test.sh`) |
| `make test-linux` / `make test-linux64` | Linux builds (`tools/run_test_native.sh`) |
| `make test-switch` | Switch build in the Ryujinx emulator, headless (`tools/run_test_switch.sh`; the Ryubing snap `ryubing-emulator`, or set `RYUJINX`) |

One script: `tools/run_test_native.sh tests/boot_to_start.piu` (likewise `run_test.sh`, `run_test_switch.sh`). Results and screenshots go to `build/run/` (Wine), `build/linux/run/` (Linux) or `build/switch/emu/sdcard/switch/prex3/` (Switch).

## Repository layout

| Path | Content |
| --- | --- |
| `src/game/` | The game, one file per subsystem. The `#ifdef PIU_ORIGINAL` bodies are the ones compiled for the byte comparison; the other branch is the port |
| `src/platform/` | The SDL2 platform layer and a virtual file system; the game code does not include `windows.h` |
| `src/generated/` | `piu32.h` (types and globals, maintained by hand) and the tables extracted from the original |
| `third_party/` | zlib 1.1.4 and libpng 1.2.5 (the versions the original linked), and dr_libs |
| `tools/match/` | Compiles with the original compiler and compares function by function |
| `tools/link/` | Links with the original linker and compares the whole file (on the tag `v1.0-exact`) |
| `tools/hooks/` | Runs the original `PIU32.EXE` on a PC with no arcade hardware |
| `tests/` | Scenario scripts |
