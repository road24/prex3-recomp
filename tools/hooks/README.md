# tools/hooks: run PIU32.EXE without the arcade hardware

A hook DLL that lets `PIU32.EXE` (the original, or an EXE relinked from the matching modules) run on a current Windows PC with no MK5 I/O board, no `GIVEIO.SYS` driver and no lock chip.

It is built as a proxy **`dsound.dll`**. The EXE imports `DSOUND.dll` by ordinal 1 (`DirectSoundCreate`), so Windows loads a `dsound.dll` placed next to the EXE before `WinMain` runs. The proxy installs the hooks and passes every DirectSound export on to the system's `dsound.dll`.

The hook uses **no address of the EXE**. Port I/O is trapped at the instruction, and Windows functions are hooked by name in the EXE's import table. A relinked EXE with a different layout needs no change in the DLL.

## Build

```sh
make -C tools/hooks        # build/hooks/dsound.dll (i686-w64-mingw32-gcc, as the main Makefile)
```

The output goes to `build/hooks/`, which git ignores.

## Use

1. Put `dsound.dll` next to `PIU32.EXE`, with the game data (`AUDIO`, `BGA`, `STEP`, `TITLE`, `Stage.cfg`).
2. Start `PIU32.EXE` from its own folder.

From WSL, `run_hooked.sh` does this on the Windows host and stops the game afterwards:

```sh
tools/hooks/run_hooked.sh                                 # run 30 s in a window, show the log
tools/hooks/run_hooked.sh tests/boot_to_start.piu         # run a scenario, exit 0 on PASS
PIU_FOCUS=1 tools/hooks/run_hooked.sh "" 600              # 10 minutes with the keyboard, to play
PIU_EXE=path/to/relinked.exe PIU_SYMBOLS=none tools/hooks/run_hooked.sh tools/hooks/scenarios/boot_poll.piu
```

It copies the EXE, the DLL and `assets/PIU` into `build/run/hooks` (`PIU_RUN_DIR`), writes `piuhook.cfg` there and starts the game with PowerShell. The header of the script lists its variables.

## What the hook does

| Area | Behavior |
| --- | --- |
| Port I/O | A vectored exception handler catches `EXCEPTION_PRIV_INSTRUCTION` on `in`/`out`, emulates the instruction and resumes after it. All forms are decoded: `in`/`out` with `AL`, `AX` or `EAX`, port in `DX` or as an 8-bit immediate. The original EXE has three such instructions (`out dx,al`, `in ax,dx`, `out dx,ax`). |
| Pads, buttons, coins | `0x2a4`/`0x2a6` return active-low bits. The pad sensor that is read depends on the scan phase, which is the low 2 bits last written to `0x2a0`/`0x2a2`. Lamps and coin counters are latched. |
| EEPROM | 93C86 emulated at the pin level on `0x2ae` (out) and `0x2ac` (in), stored in `eeprom.bin` (2048 16-bit words, the layout the port and mk5-loader use). A missing file is a blank part: the game then writes its factory defaults (free play). |
| Lock chip | **Not emulated.** `0x2aa` reads all ones (`0xffff`). Writes to `0x2ae` with a non-zero high byte are lock chip writes and are ignored. The game data must be unencrypted, and the EXE must not depend on the lock answers (the original here has its lock checks patched; a relinked EXE needs the same three patches as a build flavor). |
| `\\.\giveio` | `CreateFileA` returns a dummy handle (to `NUL`). The driver install path (`OpenSCManagerA`, `CreateServiceA`, `OpenServiceA`, `StartServiceA`, `CopyFileA` of `GIVEIO.SYS`) is hooked to fail without touching the system; it is not reached anyway. |
| `.AUD` read hang | `FILE_FLAG_OVERLAPPED` is removed from every `CreateFileA` call. The game's reader opens packs and `.AUD` files with flags `0x40000001` and hangs on current Windows. mk5-loader fixed this by zeroing the byte at `0x0041D6E7`; this is the same fix without an address. |
| Taskbar | `FindWindowA("Shell_TrayWnd")` returns NULL, so the game cannot hide the taskbar. It only shows it again on a clean exit. `PIU_HIDE_TASKBAR=1` restores the original behavior. |
| Message boxes | Logged. Not shown while a script runs or with `PIU_HOOK_NO_MSGBOX=1`. |
| Frames | `SwapBuffers` is hooked to count frames, step the scenario script and take screenshots. |

## Keyboard

| Keys | Input |
| --- | --- |
| `Q` `E` `S` `Z` `C` | P1 up-left, up-right, center, down-left, down-right |
| numpad `7` `9` `5` `1` `3` (or Home, PgUp, Clear, End, PgDn without NumLock) | P2, same order |
| `F5`, `F6` | coin 1, coin 2 |
| `F1`, `F2`, `F3` | TEST, SERVICE, CLEAR (not in the port's keyboard map; added here) |

The pad and coin keys are the port's (`src/game/io_emu.c`, `io_emu_key`). Keys are read with `GetAsyncKeyState` when the game reads the pad ports, at most once per millisecond, and only while a window of the game has the focus.

## Settings

Each setting is an environment variable. A file `piuhook.cfg` next to the EXE, with `NAME=value` lines, gives the same settings when a variable is not set (useful from WSL, where the Windows process does not inherit the shell's variables).

| Name | Meaning |
| --- | --- |
| `PIU_HOOK_LOG` | log file (default `piuhook.log` next to the EXE; `0` for none) |
| `PIU_HOOK_STATS_MS` | period of the port statistics line in the log (default 2000; 0 for none) |
| `PIU_HOOK_TRACE` | 1: also log every file open, every lamp/coin-counter change and every EEPROM word written |
| `PIU_EEPROM` | EEPROM file (default `eeprom.bin` next to the EXE). `EEPROM_PATH`, andamiro_mk5's name, also works |
| `PIU_HOOK_KEYS` | 0: no keyboard input |
| `PIU_WINDOWED` | 1: a 640x480 window with a title bar instead of the game's borderless full-screen window. `WxH` for another client size |
| `PIU_NO_FOCUS` | 1: the window does not take the focus or stay on top (for unattended runs) |
| `PIU_HIDE_TASKBAR` | 1: let the game hide the taskbar, as the original does |
| `PIU_HOOK_NO_MSGBOX` | 1: message boxes are logged and answered OK |
| `PIU_SCRIPT` | scenario script to run |
| `PIU_SYMBOLS` | symbol file for the script variables |
| `PIU_AUTOCAPTURE` | N: screenshot `cap\auto_NNNNNN.TGA` every N frames |
| `PIU_HOOK_DISABLE` | 1: install nothing; the DLL is then only the DirectSound proxy |

## Log

The log shows that the game boots and polls its I/O. It has one line for the first access to each distinct port, and a statistics line every 2 s (the game is usually killed, so the counts are not kept for the end):

```text
[      0] giveio: CreateFileA("\\.\giveio") -> dummy handle 000001d0 (no driver needed)
[     78] trap: first in/out trapped at 0041cbea (thread 21376): the port trap works
[    594] port: first IN16 0x2aa value ffff  [lock chip in (all ones)] (frame 0)
[   2610] frame: first SwapBuffers (the game is drawing)
[   6016] stats (periodic) t=6016 ms frames=120: out[080]=20(last 0012) out[2a0]=484(last 0001) ... in[2a4]=97330(last ffff) ... | eeprom words read=1024 written=1024 saves=2 | lock chip writes=31442
```

It also lists every file the game could not open, which shows missing data. `piukey.cfg` is always listed: the game looks for it and runs without it.

## Scenarios

`PIU_SCRIPT=<file>` runs a script, one step per frame. The format is the port's (`src/game/autotest.c`, `tests/*.piu`): `wait`, `press`, `hold`, `release`, `sensors`, `coin`, `key`, `wait_scene`, `wait_scene_not`, `wait_until`, `expect`, `capture`, `dump`, `log`, `timeout`, `quit`. The comment at the top of `script.c` describes each command. The result goes to the log and to `autotest.result` next to the EXE (`PASS` or `FAIL line N: reason`), and the process exits with code 0 or 1.

Differences from the port's driver:

- **Variables.** The hook knows no address, so only `frame`, `ms`, `p1_lamps`, `p2_lamps` and `post` are built in. Game variables come from a symbol file (`PIU_SYMBOLS`) with lines `name = 0xADDRESS [u8|u16|u32|i8|i16|i32]`. `symbols/original.sym` has 39 variables of the original EXE (`scene`, `coins`, `stage`, `channel`, `game_flags`, ...) and 5 helper symbols whose names start with `_`. A relinked EXE needs its own file, from its map. `wait_scene` needs `scene`. A command that uses an unknown variable fails.
- **Partly available:** `console` accepts only `/autoplay`, because the hook does not call functions of the game. `credits`, `credit_count`, `song_cursor` and `song_number` are computed in `script.c` from helper symbols in the symbol file.
- **Not available:** the other variables that the port computes with game functions or structures (`scene_timer`, `p1_gauge`, ...). They can be added to a symbol file when they are plain globals.
- **Added:** `wait_ms N`.
- `key` posts `WM_KEYDOWN`/`WM_KEYUP` to the game window and also presses the pad or switch the key is mapped to.
- `capture NAME` writes `cap\NAME.TGA` next to the EXE, read from the back buffer just before the swap.

`scenarios/boot_poll.piu` needs no symbol file. `scenarios/keyboard_play.piu` goes from boot to a stage with keys only. The port's `tests/boot_to_start.piu` and `tests/select_to_play.piu` run unchanged with `symbols/original.sym`.

## Files

| File | Content |
| --- | --- |
| `hook_main.c` | `DllMain`, settings, log, the port trap, the import hooks |
| `io_board.c` | I/O board model: pads, buttons, lamps latch, EEPROM, port statistics |
| `keys.c` | keyboard map |
| `script.c` | scenario scripts, symbol file, screenshots |
| `dsound_proxy.c`, `dsound.def` | the 12 exports of `dsound.dll`, passed on to the system DLL |
| `symbols/original.sym` | variable addresses of the original EXE |
| `scenarios/*.piu` | scenarios written for the hook |
| `run_hooked.sh` | run on the Windows host from WSL |

## Sources and licenses

- **[pumpitupdev/andamiro_mk5](https://github.com/pumpitupdev/andamiro_mk5)** (commit `7b79541`, 2021-07-29, by BatteryShark): the design this DLL is adapted from. It traps the privileged `in`/`out` instructions in an exception handler and answers them from a model of the MK5 board (`ioport_windows.c`, `am030614.c`, `at93c86.c`, `keyboardio.c`, `mk5.c`). The port map, the lock/EEPROM split on port `0x2ae` by the high byte, the `EEPROM_PATH` variable and the exported `andamiro_mk5` symbol come from it. Its `cat702.c` lock chip model and `CAT702_KEY` are left out on purpose. **The repository has no license file**, so its terms are not stated. The `LICENSE` of this repository does not cover the parts derived from it.
- **[road24/mk5-loader](https://github.com/road24/mk5-loader)** (MIT, (c) 2019 ROAD24): the 93C86 state machine (through `src/game/io_emu.c`, which follows its `iohook`), the `dsound.dll` loading idea, the `\\.\giveio` bypass and the `.AUD` overlapped-read fix, redone here without addresses.
- **`src/game/io_emu.c`, `src/game/autotest.c`** (this repository): the board semantics and the script format.

## Running the relinked EXE (tools/link)

The link step works only on the source tagged `v1.0-exact`, so check that tag out before using `--rebuilt`.

`tools/hooks/run_all.sh --rebuilt` does three things:

1. Links the EXE (`tools/link/build.sh`).
2. Skips the lock self-test (`tools/link/patch_nolock.py`): `lockchip_self_test` becomes `mov eax,1; ret`. The function is
   found through the map, and the effect equals the PC-hack's three call-site patches.
3. Runs every `tests/*.piu` with a symbol file generated from the map (`mksym.py`), because initialised variables are not
   at their original addresses in the relinked EXE.

Result on the 17 scenarios: all PASS.

The original (PC-hack, free play) EXE fails some of them, and agrees on the rest:

1. The scenarios that expect credits (`credit_count` is 99).
2. `attract_loop`, `full_game_doubles` and `stage_fail` (scene wait timing).

Script variables that are not plain memory are handled this way:

1. `credits`, `credit_count`, `song_cursor` and `song_number` are computed in `script.c` from the helper symbols `_coin1`,
   `_event`, `_coin_units`, `_cursors` and `_list`.
2. `console /autoplay` toggles the `autoplay` symbol. Other `console` commands are not available.

### Free play (PIU_NULLPACK)

`LINK_WORK=<dir> PIU_NULLPACK=1 tools/hooks/run_all.sh --rebuilt [RUN_DIR]` runs an EXE linked with `LINK_DEFS=/DPIU_NULLPACK`
(`LINK_WORK=<dir> LINK_DEFS=/DPIU_NULLPACK tools/link/build.sh`; `run_all.sh` only links when the EXE is missing, and without
`LINK_DEFS`, so link it first). That EXE is free play, as the patched `bin/PIU32.EXE`. Eight scenarios count credits or wait
for the no-credit attract scenes; for them `run_all.sh` takes `tests/freeplay/<name>.piu` instead of `tests/<name>.piu`
(`coins`, `keyboard`, `start_to_select`, `step_codes`, `two_player`, `attract_loop`, `full_game_doubles`, `stage_fail`). The
other nine run unchanged. What free play does, and the variants check:

- `credit_count` is 99 (`get_credit_count`), `coins` (`g_coin_units`) stays 0, and a player joins with no coin.
- Coins are not counted: `timer_tick_240hz` does not call `insert_coin` when the coin 1 setting is 0, so the bookkeeping
  counts (`bk_coin1`, `bk_coin2`, `bk_service`) stay 0. The switches are still polled, and the coin counter outputs still
  pulse (`p2_lamps` bit `0x1000` for coin 1, `0x800` for coin 2).
- There is no attract loop: BGA 81 (scene `0x05`), the demo play and the high scores are skipped, and the start screen
  (`0x0b`) stays. A game ends on the start screen.
