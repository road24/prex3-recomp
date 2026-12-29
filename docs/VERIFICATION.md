# Verification

This document sets out how the source in this repository was checked against the game's executable, what those checks
establish, and where they stop. It is the technical companion to the short account in the [README](../README.md).

## Which source this is about

| # | State of the source | What holds for it |
| --- | --- | --- |
| 1 | Tag `v1.0-exact` | Everything in this document: the rebuilt executable is the original, byte for byte, once the three items below are copied in or applied |
| 2 | The current source | Every function still compiles to the original's instructions (473 identical, 0 different), and the port passes the 17 scenarios. It does not link into the original file, so no whole-file or data comparison holds for it |

To rebuild the 1:1 executable, check out the tag: `git checkout v1.0-exact`. Your `bin/PIU32.EXE` is not part of the
repository, so it stays where it is.

### Why the 1:1 result is still valid

1. It is a statement about the tagged source, which does not change. Anyone can check it out and repeat it.
2. The changes made after the tag reorganise the source and are not meant to change what the game does:

| # | Change after the tag | How it was checked |
| --- | --- | --- |
| 1 | Variables moved out of the central files into the source files that own them, and the struct that held the zero-initialised ones removed | Function comparison and scenarios |
| 2 | The redundant `__cdecl` keyword removed | The port's 66 object files have identical machine code before and after |
| 3 | The work buffer declared with the size the game reads into it (`0x3c001e` bytes) | Function comparison and scenarios. The scenarios had caught the shorter buffer |

3. The function comparison was run on the current source after all three changes. It ignores address fields (section 2),
   so it shows that the instructions are the original's. It does not show that each instruction refers to the right
   variable. The whole-file comparison showed that for the tag; for the current source the scenarios are the only check
   of it.

The rest of this document describes the tagged source, except where it says otherwise.

## What is established

At the tag, compiled and linked with the compilers and linker that built the game, the source produces a file
that differs from the original `PIU32.EXE` in 135 bytes, all accounted for: 116 in the Rich header, 4 in the link time
stamp and 15 at the sites of the PC-hack patch. With those three items copied in or applied, the two files are
identical (md5 `d3a7a2c4373152caa6d496fe12d38cde`).

An unpatched copy of `PIU32.EXE` obtained later (md5 `b25c9c95ea231c9fe7961fa9ee7cf683`) differs from the patched one in
exactly those 15 bytes. Its md5 is the one recorded for the linked file with only the time stamp and the Rich header
copied in, so against that copy no patch bytes are needed ([PATCHES.md](PATCHES.md)).

The terms used here and in the other documents:

| Term | Meaning |
| --- | --- |
| The original | `PIU32.EXE` as supplied in `bin/PIU32.EXE`, 2 080 768 bytes, md5 `d3a7a2c4373152caa6d496fe12d38cde` ([BRING-YOUR-OWN.md](BRING-YOUR-OWN.md)) |
| The arcade build | The same program before the PC-hack patch was applied to it. The source in `src/game/` is the arcade build |
| The unpatched copy | A file of that build, md5 `b25c9c95ea231c9fe7961fa9ee7cf683`, not in this repository ([PATCHES.md](PATCHES.md)) |
| The PC-hack patch | 20 bytes at 8 sites in the code that the original carries relative to the arcade build, so that it runs on a PC without the lock chip ([PATCHES.md](PATCHES.md)) |
| The rebuilt executable | What this source links to under `PIU_ORIGINAL` with the original compilers and linker: `PIU32_REBUILT.EXE` |
| The port | The SDL2 builds made by `make` for Windows, Linux and the Nintendo Switch |
| `PIU_NULLPACK` | A build option that reproduces the behaviour of the PC-hack patch from source |
| Game data | `AUDIO`, `BGA`, `STEP`, `TITLE` and `Stage.cfg`, which are not in this repository |

Two results follow from the checks below.

1. The rebuilt executable is the original. Every instruction in its 219 317 bytes of code comes out of the compiler
   from this source, and the linked file is compared with the original byte by byte, with nothing hidden from the
   comparison. Since the bytes are equal, the program behaves as the original does.
2. The port behaves like the original in 17 scripted scenarios. The port replaces the Windows, OpenGL, DirectSound and
   arcade hardware code with SDL2 and a software I/O board, so it cannot be byte-identical. This result is tested, not
   proven, and it was run on the Windows and Linux builds of the port (section 6).

Three things are copied or written into the rebuilt executable instead of coming from the compiler and linker: the
time stamp, the Rich header and the PC-hack patch. Section 5 lists them with everything else the build takes from the
original, and section 7 lists what none of this shows.

The evidence is in six parts:

1. Which compiler built the game.
2. Compiling function by function.
3. Linking and comparing the whole file.
4. Addresses and constants.
5. Where every byte of the rebuilt executable comes from.
6. Behaviour tests.

## 1. Which compiler built the game

A byte comparison only means something if the compiler is the right one, so the compiler was identified from the
original itself. Linkers of that period leave an undocumented block in the file's header, known as the Rich header,
that counts the object files that went into the link by the tool and build number that produced them.
`tools/link/rich_header.py` decodes it.

| # | Evidence | What it says |
| --- | --- | --- |
| 1 | PE header: linker version 6.0 | The file was linked with the VC6 `LINK.EXE` |
| 2 | Rich header: 13 objects from the VC6 SP5 Processor Pack C compiler and 32 from its C++ compiler, build 9044 | The game's own code is build 9044. 11 of the 13 C objects are libpng and `crc32`, so the game is 32 C++ and 2 C translation units |
| 3 | Rich header: 125 C objects and 8 C++ objects, build 8047 | The static C runtime from VC6's `libc.lib` |
| 4 | Rich header: 9 objects from the VC7.0 C compiler, build 9466 | zlib was built with a different compiler (VC7.0) than the game |
| 5 | Rich header: 6 alias objects, 176 import members, 1 CVTRES | The `oldnames.lib` aliases, the import libraries and the resource compiler |

The Rich header says which compilers to try. Two control experiments show that the comparison can tell a right
compiler from a wrong one:

| # | Experiment | Result |
| --- | --- | --- |
| 1 | Compile zlib 1.1.4 with VC7.0 and `/O1` | 22 of the 22 zlib functions linked into the original are byte-identical |
| 2 | Compile zlib 1.1.4 with plain VC6 SP6 (compiler front end 12.00.9782) | Only 10 of the 22 are identical |

The compiler flags were checked the same way. The game's code is compiled with `/O2`. Twelve other flag sets were
compared with it, function by function: `/O1`, `/Ox`, `/Og /Oi /Ot /Oy /Ob1`, `/O2 /Oy-`, `/G5`, `/G6`, `/GB`, `/Od`,
`/Zp1`, `/Oa`, `/Ow` and `/Ox /Oy-`. None of them makes a function identical that `/O2` does not, so no function was
built with different flags.

The compilers, their exact versions and how to install them are in [TOOLCHAIN.md](TOOLCHAIN.md).

## 2. Compiling function by function

`tools/match/build.sh` copies `src/`, compiles every module with the original compiler (`/O2 /MT /DPIU_ORIGINAL`,
plus `/TP /GX` for the C++ files), and `tools/match/modmatch.py` compares each function with the bytes of the original
at that function's address, taken from `tools/functions.tsv`.

Result on this source tree:

```text
SUMMARY functions=490 IDENT=473 DIFF=0 LEN=0 NOADDR=17
```

| Term | Meaning | Count |
| --- | --- | --- |
| `functions` | Functions in the modules that are compiled with the original compiler | 490 |
| `IDENT` | Same length and same bytes as the original | 473 |
| `DIFF` | Same length, some bytes differ | 0 |
| `LEN` | Different length | 0 |
| `NOADDR` | No address in the original: helpers that exist only in the port (listed in `tools/match/port_only.tsv`) | 17 |

473 is also the number of functions that `tools/functions.tsv` lists in the game's code range, so no function of the
original game is left out. Two modules, `autotest` and `debug_hooks`, are test and debug code for the port and are not
compiled with VC6.

This comparison is a diagnostic. It says which function to fix when something differs, and the result stated at the
top of this document does not rest on it, because it is not a plain byte comparison. It ignores three things:

| # | Ignored | Amount | Why it is ignored | What checks it instead |
| --- | --- | --- | --- | --- |
| 1 | The address fields of relocations (calls, globals, constants) | Every relocation site | The compiler does not know where the linker will place things | Section 3: the whole file is compared after linking |
| 2 | The PC-hack patch bytes in 5 functions: `lockchip_startup_check`, `lockchip_stage_check`, `setup_main_menu`, `set_default_coin_options`, `setup_coin_option_menu` | 20 bytes | The original is patched and the source is the arcade build | [PATCHES.md](PATCHES.md), and the `PIU_NULLPACK` tests in section 6 |
| 3 | `jmp +N; nop x N` blocks in the original: 29 blocks in 29 functions. 25 are the 16-byte `thunk_*` entries. The other 4 sit inside `help_screen_frame`, `result_screen_init`, `eeprom_write_word` and `eeprom_select`, each a `jmp` to the function that follows, plus `nop` fill | 457 bytes | The compiler's output does not contain them; the link does | Section 3: `.text` is compared byte for byte |

Because address fields are ignored, this comparison cannot see the value of a constant that the compiler keeps in a
data section: `float` and `double` literals, string literals, jump tables. Section 4 explains how those are checked.

## 3. Linking and comparing the whole file

`tools/link/build.sh` builds zlib and libpng, creates one object per function, places the objects in the original's
address order, adds the game's data at the original addresses and links with the original `LINK.EXE`. The output,
`PIU32_REBUILT.EXE`, is left exactly as the linker wrote it and compared with the original over the whole file. A
plain `cmp` of the two files reports 135 differing bytes. `tools/link/exe_compare.py` lists them by region:

| # | Region | Bytes | Bytes that differ |
| --- | --- | --- | --- |
| 1 | DOS header, PE headers except the time stamp, section table, padding | 3956 | 0 |
| 2 | Rich header | 136 | 116 |
| 3 | Link time stamp | 4 | 4 |
| 4 | `.text` (code) | 219 317 | 15, all inside the PC-hack patch sites |
| 5 | `.rdata` (import tables, vtables, constants) | 9 992 | 0 |
| 6 | `.data` (game data, zlib, libpng and C runtime data) | 15 580 872 | 0 |
| 7 | `.rsrc` (35 sounds, version information) | 1 778 480 | 0 |

The `.data` row counts the size in memory. Only 61 440 bytes of it are in the file; the rest is memory that starts as
zero.

116 + 4 + 15 = 135. Two post-link steps account for all of them:

1. `tools/link/patch_pe_header.py` copies the time stamp (4 bytes) and the Rich header (136 bytes) from the original.
2. `tools/link/apply_pchack.py` writes the 20 bytes of the PC-hack patch, after checking that each site holds the
   arcade build's bytes.

After these two steps, 0 bytes differ and the file's md5 is `d3a7a2c4373152caa6d496fe12d38cde`, the original's.

After the first step alone the md5 is `b25c9c95ea231c9fe7961fa9ee7cf683`, the unpatched copy's.

This comparison has no masks. Every address operand in the code is compared along with everything else, which is what
covers items 1 and 3 of the table in section 2.

The link also checks that all 743 named globals and 858 functions are at the addresses the original has, and that the
order in which the linker loads the C runtime members matches the original's (`check_lib_order.py`). The order of the
import tables (`iat_order.py`) and the linker's folding of identical functions were reproduced from the linker's own
algorithms and not copied from the result; `tools/link/README.md` describes how.

## 4. Addresses and constants

The whole-file comparison compares every address in the code. That raises a fair question: where did the link get
those addresses? If an address were simply copied from the original, the fact that it matches would prove nothing.
The answer depends on the kind of data.

| # | Kind of data | Where the link gets its address | What the matching address shows | What checks the content |
| --- | --- | --- | --- | --- |
| 1 | Named BSS globals (15.6 MB of arrays, counters and buffers) | `src/generated/piu32.h`, which records the original's own symbol addresses, independently of the code | An instruction that refers to the wrong variable gets a different operand and `.text` differs. This is a real check | Nothing to compare: this memory starts as zero |
| 2 | Initialised data, strings, vtables, `float` and `double` constants | The original's operand at the place the code uses it (`datarefs.py`: symbol address = original operand minus addend) | Nothing. The address is copied from the operand, so it matches by construction | The value. The bytes the compiler produced from this source are compared with the original's bytes at that address |

For row 2, then, the address is an input and the value is what is checked. `tools/link/layout_data/gen_data.py` does
this for every constant, string and table a function refers to, over the game's own `.rdata` and `.data` ranges
(`0x004372d0`–`0x00437598` and `0x0043a0a0`–`0x00442600`), and writes three counts to `layout_data.report.txt`:

| # | Count | Meaning | Value |
| --- | --- | --- | --- |
| 1 | `WRONG` | A constant whose compiled bytes differ from the original's at the address the code uses | 0 |
| 2 | `FALLBACK` | A byte that had to be taken from the original because the source has no definition for it, or a different one | 0 |
| 3 | `PROBLEMS` | An inconsistency in placement: objects that overlap, a reference that cannot be resolved, or an address that disagrees with the original | 0 |

`tools/verify.sh` fails unless all three are 0.

Two negative controls show that each kind of mistake is caught, and by which check. Each was made on a copy of the
source:

| # | Change | Function comparison (section 2) | Data check (this section) |
| --- | --- | --- | --- |
| 1 | An integer immediate in `credit.c`: `% 200` became `% 201` | `DIFF=1`, and the function is reported | Not needed |
| 2 | A float literal in `credit.c`: `+ 0.2f` became `+ 0.3f` | `IDENT=8`. The change is not seen, because the constant lives in `.rdata` | `WRONG 1`: `__real@3fd3333340000000 (credit.obj): contents differ from the original`. `FALLBACK 1`. `.rdata` differs and the md5 differs |

So a changed instruction is caught by the function comparison, and a changed constant is caught by the data check,
which names the constant and the object file.

Taken together, the whole-file comparison and the data check establish this much: every instruction in `.text` is the
original's, operand included; every named variable the code touches is the one at that address; and every constant,
string and vtable the code touches has the original's value.

They do not make the data layout independent evidence. For row 2 the address is an input, and for row 1 it comes from
the original's symbols. The names, types, sizes and boundaries between neighbouring variables are a reading of how the
code uses each address range. Two variables that the original code reaches through one address, or one array that
this source splits in two, cannot be told apart by this method.

## 5. Where every byte of the rebuilt executable comes from

| # | Part of the file | Where its bytes come from |
| --- | --- | --- |
| 1 | `.text`: 219 317 bytes of code, including zlib, libpng and the C runtime | The compiler, from this source; the library code from the original libraries. 0 bytes differ from the original outside the 20 patch bytes |
| 2 | `.rdata` and `.data` | Constants, strings and vtables are compiled from this source. Tables (fonts, command table, step codes, lock chip vectors) were transcribed from the original into C. 0 bytes are taken from the original at build time |
| 3 | `.rsrc`: 35 sounds and the version information | Copied from the original |
| 4 | PE headers and section table | The linker; equal to the original apart from the time stamp and the Rich header |

The tables in row 2 need a note. `src/generated/game_tables.c` and `lockchip_vectors.c` were extracted from the
original by `tools/extract_tables.py` and are source code now. The data check proves that the transcription is
faithful and sits at the right address. It cannot show that the data was derived independently, because data has no
other source.

### Everything the build reads from the original

A rebuild that reads the file it is compared with proves less, so every read is listed.

| # | Tool | What it takes from `bin/PIU32.EXE` | What it is used for |
| --- | --- | --- | --- |
| 1 | `tools/match/modmatch.py` | The bytes at each function's address | The comparison target only |
| 2 | `tools/functions.tsv` (a file, from the analysis of the original) | Function names and addresses | Which bytes belong to which function; one object per function |
| 3 | `tools/link/layout_data/gen_data.py` | The bytes of the game's `.rdata` and `.data` | A check. 0 bytes are emitted from it (the report has 0 fallbacks) |
| 4 | `tools/link/gen_res.py` | The `.rsrc` section | Copied into a `.res` (sounds, version information) |
| 5 | `tools/link/gen_lead.py`, `layout_data/lib_order.txt` | The order in which the original link first met each library symbol | The order of library members in the link |
| 6 | `tools/link/iat_order.py`, `gen_lead.py` | The import tables | A model of the linker's import ordering is checked against them; four discarded imports are inferred from them |
| 7 | `tools/link/gen_icfpad.py` | Which of two identical C runtime functions survived | The folding padding |
| 8 | `tools/link/patch_pe_header.py`, `apply_pchack.py` | The time stamp, the Rich header, the 20 patch bytes | The two post-link steps of section 3 |
| 9 | `tools/extract_tables.py`, `tools/extract_waves.py` | The tables, the 35 WAVE resources | Source data and assets |

No instruction byte of `.text` is read from the original by the build.

### What is copied or not derived

| # | Item | What it is | Why it cannot be derived |
| --- | --- | --- | --- |
| 1 | Link time stamp | 4 bytes copied from the original by `tools/link/patch_pe_header.py` | `LINK.EXE` writes the current time |
| 2 | Rich header | 136 bytes copied by the same script | It counts the original's 34 game translation units (32 C++, 2 C). This repository splits the game into a different set of files, and the original's file boundaries cannot be recovered from the binary |
| 3 | PC-hack patch | 20 bytes at 8 sites, written by `tools/link/apply_pchack.py` | The original is a patched copy of the arcade build, and the source is the arcade build. See [PATCHES.md](PATCHES.md) |
| 4 | `.rsrc` | Copied from the original into a `.res` | It holds the 35 sound effects and the version resource: data, not code |
| 5 | Four discarded imports | `GetKeyState`, `GetAsyncKeyState`, `SetCursor` and `ControlService`, declared in `lead.obj` | The import table proves that the original linked four more imports and dropped them. Their names are arbitrary: a dropped import leaves no trace |
| 6 | Folding padding | One unreferenced one-byte function, found by trial (`gen_icfpad.py`) | Which of two identical C runtime functions survives depends on the original's complete symbol table |
| 7 | Object order | The function objects are linked in the original's address order | The original's object boundaries are unknown, so the order is read from the result |
| 8 | Addresses of globals, tables and constants | `tools/link/gen_defs.py` puts every BSS global at its original offset, `gen_abs.py` gives 23 variables absolute addresses, and `layout_data/gen_data.py` puts the game's data and constants at their original addresses | The original linker assigned these from object files that no longer exist, so the addresses are given to the link, not derived by it. Section 4 says what that does and does not weaken |

Items 7 and 8 mean the following. The bytes of every function come from the source and the compiler. The placement of
those functions and of the data in the file is fitted to the original. It is verified, since every address matches,
but it is not independent evidence that the original source had the same file structure.

## 6. Behaviour tests

Byte equality already implies that the rebuilt executable behaves as the original does. The scenario scripts exist for
the builds that are not byte-identical:

1. The port (`make`, `make linux`, `make linux64`, `make switch`) replaces Windows, DirectSound, OpenGL and the arcade
   I/O with SDL2 and a software I/O board. The 17 scripts in `tests/*.piu` test it.
2. A `PIU_NULLPACK` build ([PATCHES.md](PATCHES.md)) reproduces the patched behaviour from source. Its scripts are
   `tests/*.piu` with eight free-play variants from `tests/freeplay/`.
3. The original itself runs the scripts through `tools/hooks`, a proxy `dsound.dll` that emulates the I/O board. The
   expectations in the scripts were therefore observed on the original and not only on the port.

[TEST-HARNESS.md](TEST-HARNESS.md) describes the scripts and both harnesses.

Results, all run on one machine (Windows 11 host, WSL2, no Wine). Rows 1 and 3 are from the tagged source. Row 2 was
run on the tagged source and again on the current one:

| # | Binary | Scripts | Result |
| --- | --- | --- | --- |
| 1 | The original, `bin/PIU32.EXE` (patched, free play), under the hook harness | `tests/*.piu`, with the 8 free-play variants from `tests/freeplay/` | 17 of 17 pass |
| 2 | The port's Windows build (`build/piu32.exe`, MinGW), run with `tools/run_test_windows.sh` | `tests/*.piu` | 17 of 17 pass |
| 3 | An executable linked from this source with `PIU_NULLPACK`, under the hook harness | 9 unchanged scripts and the 8 free-play variants | 17 of 17 pass |
| 4 | The port's Linux builds (`build/linux64/piu32` and the 32-bit one), run in Ubuntu 26.04 containers with the data of the unpatched copy and `PIU_LOCKCHIP=prex3` | `tests/*.piu` | 17 of 17 pass on each |

Rows 1 and 3 are the evidence that `PIU_NULLPACK` behaves like the patched original: the same free-play scripts pass
on the original and on the file built from source. Rows 2 and 4 are the evidence for the port's replacement of the Windows,
OpenGL, DirectSound and arcade I/O code, for the Windows and Linux builds.

The Switch build was compiled and not run. The Linux runs used a virtual display, software rendering and no audio
device.

## 7. What is not established

1. The original source text. Many different sources compile to the same bytes. The names of functions, variables,
   struct fields and types are ours, chosen from how the binary uses them. Only their behaviour and layout are
   established.
2. The file and module boundaries of the original source, and which modules were C or C++. It is known that there were
   32 C++ and 2 C objects, but not which source file each one was. Compiling the 41 C files as C++ changes nothing for
   23 of them, so the bytes do not tell.
3. Layout independence. The placement of functions and data is fitted to the original, as sections 4 and 5 explain.
4. Port-only code. The `#else` paths of `PIU_ORIGINAL` are tested by the scenarios and are not compared byte for byte.
5. Where the unpatched copy comes from. It confirms the arcade build's behaviour at the 8 patch sites and matches the
   md5 recorded for the linked file ([PATCHES.md](PATCHES.md)), and the linked file has been compared
   with it byte by byte, but how it relates to the file Andamiro shipped is not documented.
6. The game data (`AUDIO`, `BGA`, `STEP`, `TITLE`, `Stage.cfg`). It is not part of this repository. The loaders are
   exercised by the scenarios with your own copy.

## Reproducing

Start from the tag (`git checkout v1.0-exact`). You need the original in `bin/PIU32.EXE` ([BRING-YOUR-OWN.md](BRING-YOUR-OWN.md)) and the two compilers
([TOOLCHAIN.md](TOOLCHAIN.md)).

```sh
export VC6PP=$PWD/.toolchains/vc6 VC7DIR=$PWD/.toolchains/vc7
tools/fetch_toolchains.sh     # once, BEFORE the checkout: the tag has an older version of this script
git checkout v1.0-exact
# at this tag the scripts default to folders on the Windows drive; keep everything inside the repository instead
export MATCH_WORK=$PWD/build/match LINK_WORK=$PWD/build/link
export TMP=$PWD/build/tmp TEMP=$PWD/build/tmp INCLUDE=.
export WSLENV=TMP/p:TEMP/p:INCLUDE${WSLENV:+:$WSLENV}      # pass these on to the Windows compilers
mkdir -p build/match build/link build/tmp
tools/check_inputs.sh         # bin/PIU32.EXE has the expected md5
tools/verify.sh               # sections 2, 3 and 4: expect PASS (about 1.5 minutes)
```

`tools/verify.sh` ends with `PASS: 473 functions identical, rebuilt EXE identical to bin/PIU32.EXE`. To see the
differences of section 3 yourself:

```sh
python3 -I tools/link/exe_compare.py bin/PIU32.EXE $LINK_WORK/PIU32_REBUILT.EXE
```

On the current source `tools/verify.sh` stops at the link step, which expects the variables where the tag has them. The
function comparison of section 2 still runs on its own with `tools/match/build.sh`; its `SUMMARY` line should read as
shown there.

The behaviour tests of section 6 need the game data as well; the commands are in [TEST-HARNESS.md](TEST-HARNESS.md).

More detail on each piece: `tools/match/README.md` (the function comparison and per-function diffs),
`tools/link/README.md` (how the original link was reconstructed) and `tools/hooks/README.md` (the hook harness).
