# The PC-hack patch and `PIU_NULLPACK`

The original, `bin/PIU32.EXE`, is not the arcade build as Andamiro shipped it. It is a patched copy, known as a
PC-hack, that lets the game run on a PC with unencrypted data: the lock chip self-test is skipped and the coin
settings default to free play. The source in `src/game/` is the arcade build. This page lists every place where the
two differ and says how each is handled.

Two words used throughout:

| # | Word | Meaning |
| --- | --- | --- |
| 1 | Lock chip | A copy protection chip on the arcade board, on I/O ports `0x2aa` and `0x2ae`. The game's data is encrypted for it |
| 2 | Null-packed data | The game data with that encryption removed, so that no chip is needed |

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

## The unpatched executable

An unpatched copy of `PIU32.EXE` was obtained after the source was tagged. It is not part of this repository.

| # | Property | Unpatched copy | `bin/PIU32.EXE` (patched) |
| --- | --- | --- | --- |
| 1 | Size | 2 080 768 bytes | 2 080 768 bytes |
| 2 | md5 | `b25c9c95ea231c9fe7961fa9ee7cf683` | `d3a7a2c4373152caa6d496fe12d38cde` |
| 3 | Link time stamp | `0x3f3ad685` | `0x3f3ad685` |

The two files differ in 15 bytes, all at the patch sites above (20 bytes are patched, and 5 of them already had the
value the patch writes). The headers, the Rich header and every other byte are equal.

## Behaviour of the arcade build

These bytes are read from the unpatched copy:

| # | Site | What the unpatched copy does |
| --- | --- | --- |
| 1 | `0x00404543`, `0x00410d60`, `0x00417a06` | Calls `lockchip_self_test` (`0x0041ce80`) |
| 2 | `0x004174bd` | Stores 5 as the default for COIN1 (coins per credit) and 1 for COIN2 (credits per coin) |
| 3 | `0x00418871`, `0x0041888c` | Steps the COIN1 and COIN2 settings up with `inc al` |
| 4 | `0x0041889d` | Wraps COIN2 back to 1 |

This confirms the source, which already had the arcade behaviour: it had been reconstructed from the code before the
unpatched copy was available. The code after each call shows that a failed self-test hangs the game
(`lockchip_show_error_and_hang`).

## The source builds the unpatched executable

Take the file that the source links to at the tag `v1.0-exact`, copy in the time stamp and the Rich header from
`bin/PIU32.EXE`, and write no patch bytes. Its md5 is that of the unpatched copy:

```text
b25c9c95ea231c9fe7961fa9ee7cf683
```

1. This md5 was recorded before the unpatched copy was available.
2. The link was later repeated from the tag, and the two files were compared with `cmp`: they are identical.
3. So the source builds that file byte for byte, apart from the time stamp and the Rich header, which are the same in
   the patched and unpatched files.
4. The PC-hack patch is therefore exactly the 15 differing bytes.

To produce the file yourself:

1. Run `tools/link/build.sh`.
2. Make a copy of `PIU32_REBUILT.EXE`.
3. Run `python3 -I tools/link/patch_pe_header.py bin/PIU32.EXE <your copy>` on that copy.
4. Compare its md5 with the value above.

The origin of the unpatched copy is not documented here, so it does not show what file Andamiro shipped.

## How the build handles the patch

The source keeps the arcade behaviour, so in the byte comparison the patch sites differ by design and everything else
is identical. `tools/link/build.sh` therefore produces two files:

1. `PIU32_REBUILT.EXE`, which has the arcade build's bytes.
2. `PIU32_REBUILT.pchack.EXE`, which is the same file with the time stamp, the Rich header and these 20 bytes put in.

Only the second is expected to equal `bin/PIU32.EXE`. The 20 bytes are written by a script, not produced by the
compiler. That is a limit of the "byte for byte" claim, and [VERIFICATION.md](VERIFICATION.md) says so where it makes the
claim.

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

The repository deals with the lock chip in two different ways:

1. The port contains a software chip, `src/game/lockchip_emu.c`, taken from pumptools (The Unlicense). Its Prex 3
   transform matches all 100 self-test vectors stored in `PIU32.EXE` (`tools/test_lockchip.sh`).
2. The hook harness (`tools/hooks`) does not emulate the chip. Reads of I/O port `0x2aa` return all ones (`0xffff`)
   and writes are ignored, so the game data must be the unencrypted (null-packed) set. That is the set the scenarios
   use.
