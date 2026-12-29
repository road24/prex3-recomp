# The PC-hack patch and `PIU_NULLPACK`

The original, `bin/PIU32.EXE`, is not the arcade build as Andamiro shipped it. It is a patched copy, known as a
PC-hack, that lets the game run on a PC with unencrypted data: the lock chip self-test is skipped and the coin
settings default to free play. The source in `src/game/` is the arcade build. This page lists every place where the
two differ and says how each is handled.

The builds described here use the link step, which works on the source tagged `v1.0-exact`. Check that tag out before
running them ([VERIFICATION.md](VERIFICATION.md)).

## The 8 patch sites (20 bytes)

All eight are in `.text`. `tools/link/apply_pchack.py` writes them into the rebuilt executable. It checks each site
first and stops if a site does not hold the arcade build's bytes. `tools/match/modmatch.py` knows the same sites
(`PATCHED_SITES`).

| # | Address | Function | Arcade build | PC-hack | Effect of the patch |
| --- | --- | --- | --- | --- | --- |
| 1 | `0x00404543` | `lockchip_startup_check` | `call lockchip_self_test` | `mov eax,1` | Startup never reports a lock chip failure |
| 2 | `0x00410d60` | `lockchip_stage_check` | `call lockchip_self_test` | `mov eax,1` | The per-stage check always passes |
| 3 | `0x00417a06` | `setup_main_menu` | `call lockchip_self_test` | `mov eax,1` | The "Lock OK : n  Err : n" line counts only OK |
| 4 | `0x004174bd` | `set_default_coin_options` | stores 5 | stores 0 | Coins per credit defaults to 0 (free play) |
| 5 | `0x004174c4` | `set_default_coin_options` | stores 1 | stores 0 | Credits per coin defaults to 0 |
| 6 | `0x00418871` | `setup_coin_option_menu` | `inc al` | `xor al,al` | The COIN1 setting does not step up |
| 7 | `0x0041888c` | `setup_coin_option_menu` | `inc al` | `xor al,al` | The COIN2 setting does not step up |
| 8 | `0x0041889d` | `setup_coin_option_menu` | immediate 1 | immediate 0 | COIN2 wraps to 0 instead of 1 |

Sites 1 to 3 replace a 5-byte `call` with `mov eax,1`, so the check reports success without running.

## Behaviour of the arcade build

No unpatched binary was available. What the arcade build did at these sites is recorded in the project notes and is
not independently verified here:

1. A failed lock chip self-test makes the game hang (`lockchip_show_error_and_hang`).
2. The coin setting steps up by 1 (`inc al`) when it is changed in the setup menu.
3. The default for COIN1 is 5 coins per credit.
4. COIN2 is "credits per coin" (the setup menu prints `"%d CREDITS / 1 COIN"`), with a default of 1, cycling from 1 to
   9 and wrapping to 1.

The code agrees with all four. The wrap and the menu strings are in `setup.c`. That agreement is the evidence that the
source keeps the arcade behaviour.

## A lead: the backup file

The project notes record a backup copy of the file, `PIU32.EXE.bak` (`850-MK5-PC-HACK`), whose md5 begins `b25c9c95`,
and a 15-byte `PIU32.dif` between it and `bin/PIU32.EXE`.

The file that this source links to, with only the time stamp and the Rich header of `bin/PIU32.EXE` copied in and no
patch bytes, has this md5:

```text
b25c9c95ea231c9fe7961fa9ee7cf683
```

The `.bak` file is not part of this repository and its full md5 was not recorded, so this is a lead and not a result.
If you have that file and `md5sum PIU32.EXE.bak` gives the value above, then the unpatched build this source produces
is a real file that exists, byte for byte, and the PC-hack patch is exactly the 15 differing bytes. Nothing about the
patch would then be left unexplained.

To produce the file, run `tools/link/build.sh`, make a copy of `PIU32_REBUILT.EXE`, and run
`python3 -I tools/link/patch_pe_header.py bin/PIU32.EXE $LINK_WORK/PIU32_REBUILT.EXE` on the copy.

## How the build handles the patch

The source keeps the arcade behaviour, so in the byte comparison the patch sites differ by design and everything else
is identical. `tools/link/build.sh` therefore produces two files:

1. `PIU32_REBUILT.EXE`, which has the arcade build's bytes.
2. `PIU32_REBUILT.pchack.EXE`, which is the same file with the time stamp, the Rich header and these 20 bytes put in.

Only the second is expected to equal `bin/PIU32.EXE`. The 20 bytes are written by a script, not produced by the
compiler. That is the limit of "byte for byte", and [VERIFICATION.md](VERIFICATION.md) states it wherever the result
is quoted.

## `PIU_NULLPACK`: the patch as source code

For a build from source that behaves like the patched original (no lock chip, free play), compile with
`-DPIU_NULLPACK` together with `PIU_ORIGINAL`. It reproduces the patch's behaviour and not its bytes: a hand patch of
a compiled binary cannot be expected to equal any compiler's output.

| # | Site | Under `PIU_NULLPACK` |
| --- | --- | --- |
| 1 | `lockchip_startup_check` (`system.cpp`) | returns at once, never hangs |
| 2 | `lockchip_stage_check` (`stage.c`) | returns at once |
| 3 | `setup_main_menu` (`setup.c`) | counts OK on every frame, never counts an error |
| 4 | `set_default_coin_options` (`setup.c`) | coins per credit defaults to 0 |
| 5 | `set_default_coin_options` (`setup.c`) | credits per coin defaults to 0 |
| 6 | `setup_coin_option_menu` (`setup.c`), COIN1 | stays 0 |
| 7 | `setup_coin_option_menu` (`setup.c`), COIN2 | stays 0 |
| 8 | `setup_coin_option_menu` (`setup.c`), COIN2 wrap | has no separate code (the value never changes) |

Without the macro the arcade code is untouched, and the byte comparison is the one in
[VERIFICATION.md](VERIFICATION.md).

Build it with `LINK_DEFS=/DPIU_NULLPACK tools/link/build.sh` and run it with
`PIU_NULLPACK=1 tools/hooks/run_all.sh --rebuilt` ([TEST-HARNESS.md](TEST-HARNESS.md)). The layout of this link
differs from the original's because function sizes change, so `apply_pchack.py` refuses it, as it should.

## Lock chip

The arcade machine protects its data with a lock chip on I/O ports `0x2aa` and `0x2ae`. The repository deals with it
in two different ways:

1. The port contains a software chip, `src/game/lockchip_emu.c`, taken from pumptools (The Unlicense). Its Prex 3
   transform matches all 100 self-test vectors stored in `PIU32.EXE` (`tools/test_lockchip.sh`).
2. The hook harness (`tools/hooks`) does not emulate the chip. Reads of I/O port `0x2aa` return all ones (`0xffff`)
   and writes are ignored, so the game data must be the unencrypted (null-packed) set. That is the set the scenarios
   use.
