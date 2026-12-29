# Test harness

The game is tested by scenario scripts that press pads and buttons and check the game's state. This page lists the
scripts and describes the two harnesses that run them: one for the original, one for the port.

| # | Harness | What it runs | Where it runs | How to start it |
| --- | --- | --- | --- | --- |
| 1 | Hook harness (`tools/hooks`) | The original, or a rebuilt executable linked from this source | Windows (started from WSL2) | `tools/hooks/run_hooked.sh`, `tools/hooks/run_all.sh` |
| 2 | Port driver (`src/game/autotest.c`) | The port | Wine, native Linux, the Switch emulator, or the Windows host from WSL2 | `make test`, `make test-linux`, `make test-linux64`, `make test-switch`; `tools/run_test_windows.sh SCRIPT` (no Wine) |

Both need the game data in `assets/PIU` ([BRING-YOUR-OWN.md](BRING-YOUR-OWN.md)).

## Quick start

To test the port, run the whole suite, or build it and run a single script:

```sh
make test-linux64                                      # Linux, 64-bit: build, then every script
make linux64 && tools/run_test_native.sh tests/boot_to_start.piu   # one script
make && tools/run_test_windows.sh tests/boot_to_start.piu   # Windows, from WSL2
```

With the original encrypted data, put `PIU_LOCKCHIP=prex3` in front of the command on Linux.

## Scenario scripts

The 17 scripts in `tests/*.piu` act through the I/O board and check the game's state at each step. The format is
documented at the top of `src/game/autotest.c`. Its commands are:

| # | Group | Commands |
| --- | --- | --- |
| 1 | Input | `press`, `hold`, `release`, `key`, `sensors`, `coin` |
| 2 | Waiting | `wait`, `wait_scene`, `wait_scene_not`, `wait_until` |
| 3 | Checking and recording | `expect VAR OP VALUE`, `capture`, `dump`, `log` |
| 4 | Control | `console`, `timeout`, `quit` |

| # | Script | What it follows |
| --- | --- | --- |
| 1 | `boot_to_start` | boot: warning screen, then the attract loop reaches the start screen |
| 2 | `select_to_play` | song select: two center steps pick the song and the stage starts |
| 3 | `start_to_select` | factory defaults (5 coins per credit): insert a credit on the start screen and move to song select |
| 4 | `coins` | coins with the factory defaults (5 coins per credit): credit count after each coin |
| 5 | `keyboard` | keyboard play: key messages reach the I/O board and press the mapped pads |
| 6 | `two_player` | two players: P1 joins on the start screen, P2 joins on song select |
| 7 | `full_game_levels` | a full single-player game over four levels and four songs |
| 8 | `full_game_doubles` | doubles: Half-double (channel 3) and Double (channel 4) on different songs |
| 9 | `stage_fail` | failing a song: no steps, the miss combo passes 50 and the stage ends |
| 10 | `song_select_timeout` | song select countdown: no input, the timer runs out |
| 11 | `attract_loop` | attract loop with no coins: warning, BGA 81, start screen, demo play |
| 12 | `earthworm` | the Earthworm step code on song select |
| 13 | `step_codes` | the step-code sequences on song select |
| 14 | `setup_menu` | setup menu from the start screen: TEST enters it and moves the cursor |
| 15 | `setup_pages` | every setup submenu: enter it, let it draw, leave it |
| 16 | `sound_test` | setup, SOUND TEST: SERVICE on the AUDIO row plays the next song |
| 17 | `vsl_stages` | stages whose background is a 3D scene in `main.vsl` |

`tests/freeplay/` holds 8 variants for builds that are free play, where credits read 99 and there is no attract loop:
`coins`, `keyboard`, `start_to_select`, `step_codes`, `two_player`, `attract_loop`, `full_game_doubles` and
`stage_fail`.

## Hook harness

`tools/hooks` builds a proxy `dsound.dll`. The original imports `DSOUND` by ordinal, so Windows loads the proxy from
the executable's folder before `WinMain` runs. The proxy traps the privileged `in` and `out` instructions and emulates
the MK5 I/O board (pads, coins, lamps, the 93C86 EEPROM). It answers the lock chip with all ones and hooks
`\\.\giveio`, so the original runs on a normal PC with no driver. It uses no address inside the executable, which is
why it runs the original and a rebuilt executable alike.

```sh
make -C tools/hooks                                 # build/hooks/dsound.dll
tools/hooks/run_hooked.sh tests/boot_to_start.piu   # one scenario on bin/PIU32.EXE, exit 0 on PASS
tools/hooks/run_all.sh                              # all scenarios on bin/PIU32.EXE
# the two --rebuilt commands link the game first: run them on the tag v1.0-exact
tools/hooks/run_all.sh --rebuilt                    # link first, skip the lock check, run all 17
PIU_NULLPACK=1 tools/hooks/run_all.sh --rebuilt     # the free-play build (see PATCHES.md)
```

With `PIU_NULLPACK=1` set, `run_all.sh` takes a script from `tests/freeplay/` wherever a variant exists.

The settings, the log format and the differences from the port's driver are in `tools/hooks/README.md`.

## Reading a result

1. A scenario exits with 0 on `PASS`, 1 on `FAIL <line>: <reason>`, and 2 if it did not finish in time.
2. The original, `bin/PIU32.EXE`, is patched for free play ([PATCHES.md](PATCHES.md)), so some scripts fail on it: the
   ones that count credits, and three that wait for attract scenes that only appear when there are no credits. These
   failures are expected, not defects. `tests/freeplay/` holds versions of the scripts for free play.
3. The same scripts pass on a rebuilt executable of the arcade build (with the lock check skipped) and, with the
   free-play variants, on a `PIU_NULLPACK` build.
4. The scripts check game state and take screenshots. They are not a full playthrough of every song.

`make test` without a platform runs the Windows build under Wine (`tools/run_test.sh`). The results recorded for this
release did not use Wine; they are in section 6 of [VERIFICATION.md](VERIFICATION.md).

## Other tests

1. `tools/test_lockchip.sh` checks the port's software lock chip (`src/game/lockchip_emu.c`) against the 100
   self-test vectors that `PIU32.EXE` carries (`src/generated/lockchip_vectors.c`).
2. `tools/hooks/scenarios/` has two scenarios written for the hook harness: `boot_poll` and `keyboard_play`.
