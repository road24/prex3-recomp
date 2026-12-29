# tools/match: compile with the original compiler and compare with PIU32.EXE

Goal: prove module by module that the source rebuilds to the **same machine code** as `bin/PIU32.EXE` (relocation sites masked).
A function whose bytes are identical is a real 1:1 proof; a mismatch is a work item. Nothing here replaces the scenario tests.

## Which compiler
| Code | Compiler | Evidence |
| --- | --- | --- |
| zlib 1.1.4 (9 files) | VC7.0, cl 13.00.9466, `/O1` | all 22 linked functions byte-identical (`zlib_insncmp.py`); Rich header build 9466 count 9 |
| game code | VC6 SP5 Processor Pack, c2 13.00.9044, `/O2` | Rich header build 9044; best flag set on the modules (`/O1`, `/Od`, `/Ot` are worse) |
| linker/CRT | VC6 link 6.00 (PE header), CRT objects build 8047 | PE header, Rich header |
Plain VC6 SP6 (`itsmattkc/MSVC600`, c1xx 9782) does not reproduce zlib (10/22): wrong build.

## Toolchain setup (Microsoft software, not part of the repository)
WSL2 runs the Windows `.exe` directly (no Wine). The compilers are installed in `.toolchains/` inside the repository. They cannot
see `/tmp`, so the work directory is inside the repository too (`build/match`).
Pinned archives come from github.com/maci0/recompile-toolchains (`msvc/<version>/Dockerfile`); check the sha256 before use:
```sh
curl -fsSL -o pp.tar.gz https://codeload.github.com/archaic-msvc/msvc600_sp5_vcpp/tar.gz/762e9382c751613c341daa766f0e22cdeb07152c
echo "f07b22eef2382fbb901fbef72540c76c163ffc65cdcd9656bc073eacd02d54c5  pp.tar.gz" | sha256sum -c -
mkdir -p .toolchains/vc6 && tar xzf pp.tar.gz --no-same-owner --strip-components=1 -C .toolchains/vc6
chmod +x .toolchains/vc6/VC98/Bin/*.EXE .toolchains/vc6/VC98/Bin/*.DLL
cp .toolchains/vc6/Common/MSDev98/Bin/MSPDB60.DLL .toolchains/vc6/VC98/Bin/
```
Override locations with `VC6PP` and `MATCH_WORK`. VC7.0 (`archaic-msvc/msvc700`) is only needed for `zlib_insncmp.py`.

## Use
- `tools/match/build.sh [-f "/O2"] [-o NAME] [module ...]`: copies `src/` to `$MATCH_WORK/tree`, compiles with the shims in `shim/`
  (VC6 has no stdbool/stdint/dshow.h/C11 asserts; `long long` becomes `__int64` in the COPY only), compares every function.
- `tools/match/report.sh`: IDENT/total per module. `tools/match/fdiff.sh MODULE FUNCTION`: ours vs original disassembly.
- Status per function: IDENT, DIFF n (same length, n bytes differ), LEN a/b, NOADDR (no entry in `tools/functions.tsv`).
- The harness proves code bytes only. Data tables, jump tables and behaviour are checked elsewhere.
- `triage.py`: what to work on next and what to postpone, per function and per module (`--explain FUNC`, `--hist`, `--calib OLD`, `--json`); see `METRICS.md`.
- `idiff.py MODULE FUNC`: instruction-level diff (relocation operands masked); `bytediff.py MODULE FUNC`: byte offsets that differ;
  `setfunc.py FILE 0xADDR < newtext`: replace one function (found by its `/* 0xADDR */` marker). Partial builds keep the other modules' objects.

## What the byte comparison has shown (source forms the original compiled from)
- Compare/branch form matters: `>= 0x3a` not `0x39 <`; `data & 0x80` on an unsigned byte (`jns`) not signed `char < 0` (`jge`);
  "bit set" branch first (`if (on != 0)`); a signed `int` loop counter (`jl`) not an end pointer (`jb`).
- `float` literals need an `f` suffix when the original multiplies by a 32-bit operand; `strlen`/`isupper` are the CRT calls
  (`/D_CTYPE_DISABLE_MACROS`), so Ghidra's expanded `repnz scasb` loops become `strlen(s)`.
- **Thiscall:** the original passes `this` in `ecx` for the 34 functions whose first parameter is named `this` in `piu32.h`
  (SglMaterial, VslFrameMatrix, VslModel, VslMesh, AnimTexture, LogObject, Han, MediaPlayer). In C they compile as cdecl, which is why e.g.
  `unload_vsl_scene` differs. Declaring `vsl_model_free` as `__fastcall` in a C++-capable scratch build reproduces the original exactly
  (`mov ecx,edi; call`, no stack cleanup). For that reason the 33 non-variadic `this`-taking
  functions (8 classes) are C++ member functions, in the source both builds use, and `build.sh` compiles their modules as C++ (`/TP`).
  Constructors return `this` in the original (`mov eax,ecx`): `log_object_ctor` and `anim_texture_init` do too.
- **Loop-head alignment:** the original has `jmp` over padding to a 16-byte boundary before some loop heads and aligned `ret`s
  (`eeprom_write_word`, `eeprom_select`). No compiler flag tried (`/O2 /Ox /G5 /G6 /G7 /Gy /Oa /Ow /Ob0 /Oy-`) produces it; cause unknown.
- Register allocation differs in a few small functions (`inv_bits`, `split_whitespace_tokens`); declaration order did not change it.
- Forms that matched in loops: counted `for (i = 8; i != 0; i--)` with compound assignments (`inv_bits`); `data[i] = f(data[i]); data[i] ^= k;`
  in place (`lockchip_decrypt_buffer`).
- Texture-quad functions (`draw_small_digit`, `draw_textured_quad_44x45`, `draw_combo_digit_quad`, `font_tga_draw_glyph`, `big_font_draw_glyph*`) matched
  with `float` locals for the S/T coordinates, `f` literals, signed `idx % n` / `idx / n`, and for the glyph page a `switch (index / 16)` with
  `tm_bind_texture` in each case.

## Speed

- `build.sh` compiles the modules in parallel (`MATCH_JOBS`, default all cores): a full run takes about 25 s.
- `variants.py FILE 0xADDR MODULE FUNC V1.c V2.c ...` tries several candidate rewrites of one function at the
  same time, each in its own scratch copy of `src/` and its own work directory (`$MATCH_WORK-N`), and prints one
  status per variant. `build.sh` honours `MATCH_ROOT` (alternative source root) for this.

## Search results worth knowing

This section and the ones about `declperm.py`, `caseperm.py` and the lessons record the search while it was running. Where
they call a function open or not reachable, it was so at that point; every function was matched afterwards. The same holds
for the sections on source forms further down.

- `hill.py` single-site rewrites (comparison form, operand order, `f` suffix, `++`, declaration-order swaps): 141 functions swept, 1 fixed.
  Declaration-order swaps changed nothing on 8 register-allocation-heavy functions (`insert_coin`, `song_select_init`, `tm_load_texture`, ...), so
  those register differences have another cause (variable lifetimes or the shape of the expression), not the order of the declarations.
- What did fix functions by hand: recognising original idioms (`memset`/`memcpy`/`strcpy`, `strcmp` against a literal inlined as `repz cmpsb`),
  parameter types (`int` instead of `byte`), `switch` case order (it sets the layout of the blocks), local accumulators written once at the end,
  and statement order of independent stores.

## C or C++ per module

The classes are C++ in the real source: the 11 modules `han media_player vsl_model sgl_material anim_texture music log vsl_material vsl_scene system
debug_hooks` are `src/game/*.cpp`, the 33 `this`-taking functions are member functions declared in their `struct` in `piu32.h` (under
`#ifdef __cplusplus`), and `build.sh` compiles every `.cpp` with `/TP`. The rest of the game stays C. Notes:
- `piu32.h` and the port headers wrap their declarations in `extern "C"`, so the C++ modules and the C modules link against each other.
- The vtables of `LogObject`, `Han` and `MediaPlayer` are made by the compiler (classes with a virtual destructor). `src/game/port_new_delete.cpp` is port-only (new/delete for the port build) and is skipped by this build (the link build still compiles it: dropping it changes the Rich header the linker writes).
- Evidence that these are C++ and not C written like C++: `this` in `ecx` at every call, constructors that return `this`, and a vtable
  pointer at offset 0 (see `PLAN.md` section 6). Before the conversion, compiling all 32 modules that accept C++ as C++ changed nothing for 266
  functions, so the bytes of the free functions say nothing either way.


## Source forms that matched (what to try first)

- A failure `return 0` written as the last `else` of an if/else-if chain lands at the end of the function, as in the original (`sp_load_sprite`).
- When two branches assign the same variable, write one if/else that assigns it and then the shared store and call (`sync_media_tick_from_position`); duplicating the store in each branch makes the compiler use a constant instead of the register.
- A separate `double` temporary for a float product, the zero case tested first, and the field load after the previous store (`update_p1_block_speed`, `update_p2_block_speed`): that gives the original `fimul`.
- Typed field access (`pf->model[i]`) instead of offset arithmetic (`draw_vsl_scene`).
- A flag that is an `int` set in the fallback branch and compared to 1 (`open_music_via_temp_file`).
- `log_printf_noop` is called with the format first (no `&g_log_object`) in the sgl_*, vsl_scene functions: check the raw call shape per site.
- The PC-hack binary has three patched self-test sites (`modmatch.py` PATCHED_SITES); the source keeps the call.
- Not reachable so far: the position of an out-of-line else block (`start_screen_frame`), early returns that reuse a register already known to be 0 (`vsl_model_load`), and which register the compiler picks for a vtable pointer (`insert_coin`).

## declperm.py (declaration-order search)

`python3 -I tools/match/declperm.py FILE FUNC [--max=N] [--apply]` tries the orderings of a function's local declarations
(VC6 allocates registers and stack slots in declaration order) through variants.py and reports any identical one.
Run over all 55 near-miss functions with at least two declarations (up to 40 orderings each): no ordering made any
function identical, so declaration order is not the missing lever for them.

## Findings on scan_step_sensors

The original does not write g_p1/g_p2_ccfl_cmd with one dword store (Ghidra's `_g_p1_ccfl_cmd` overlay): it updates each
as a 16-bit value (`mov ax,[g]; and al,0xfc; ... mov [g],ax`), and it reads the sensor words by byte
(`mov dl,[g_p1_sensor+2]; and edx,0xe`), so the sensor is a struct or union of bytes, not one uint. A matching body
needs that type (a byte-wise view of g_p1_sensor / g_p2_sensor); wrapping the raw body gives 1192 vs 1444 bytes.

How it was resolved: the function is identical with `PadSensorBits` (a `uint` plus a 4-bit bitfield at bit 16)
and with the two lamp words as ONE 4-byte object, `OutPortWords g_ccfl_cmd` (two 16-bit words with a 2-bit bitfield each). As two
separate `ushort` globals the compiler loads both with `mov ax,[..]`; the original loads the first with `mov eax,[0x00f3ee60]` in
phases 1 and 2, which VC6 only does when the object is 4 bytes long. Plain bitfield stores then give the original bytes.

## Source forms: switches, divisions and comparisons

- Each `switch` case that ends in the same call can need its own copy of the call instead of one shared call after the
  switch: `sprintf` per case in `song_select_confirm`, `glColor3fv(...)` per branch in `setup_main_menu`.
- The order of the `case` blocks sets the layout of the code. When only LAYOUT differences remain, try permutations of the
  case order (28 random orders found 4 identical ones for `song_select_confirm`).
- A decompiler expression such as `x / 0xf + (x >> 0x1f) != (x >> 0x1f)` or `(x + (x >> 0x1f & 3)) >> 2` is a signed
  division: write `x / 0xf != 0`, `x / 4` (`console_draw`, `play_stage_frame`).
- Four byte stores to the end of a char array can be one dword store in the original (`song_select_init`).
- A comparison against a float literal: `!(x < 0.6f)`, not `0.6 <= x` (`result_screen_init`).
- A value masked in several later tests may be masked once where it is read (`update_game_input`: `port_in_word(0x2a4) & 0xc600`).

`caseperm.py FILE FUNC [--max=N] [--which=K] [--seed=S] [--apply]` runs that case-order search on any function's switch
(groups that fall through are kept together). Tried on 9 open functions: no order closed any of them (`console_handle_key`
got from 486 to 474 bytes against 466 and stayed there over 145 orders); `main_window_proc` does not build through
variants.py (every candidate fails to compile).

- Decompiler loops that count down (`for (n = k; n != 0; n = n - 1) *d++ = *s++`) are `rep stos`/`rep movs` code: write them
  as `memset`/`memcpy`/`memmove`/`strcpy` (`sgl_create_material`, `copy_path_basename`, `png_read_from_memory_callback`,
  `set_default_coin_options` as a plain `for` over the ushort array). Check the byte count: 0x680 dwords is 0x1a00 bytes.
- A port helper that replaces a Win32 call (`plat_gl_proc_address` for `wglGetProcAddress`) changes the length of the call
  by one byte (direct call vs call through the import): keep the original call under `PIU_ORIGINAL`.
- `caseclimb.py FILE FUNC` hill-climbs the case order by differing-byte count (about 5 minutes a step on 10 groups).

- **Batch rewrites need a semantic check, not just the byte comparison.** A regex that inlines a selected value into each
  branch broke precedence (`v * 15.0` became `(float)x + 1.0 * 15.0`), left uses of a removed variable, and reordered a
  `va_arg` against `args` in one call. Wrap the inlined expression in parentheses, grep the function for later uses of the
  variable, and keep only functions that got closer. `revert_worse.py`-style per-function restore from HEAD is the safe way.

- `stmtclimb.py FILE FUNC FIRST LAST` hill-climbs the order of a block of independent statements (swaps and single moves,
  about 12 minutes a step for 16 statements). It closed `vsl_read_matrix_4x3`; the winner was the natural row-by-row order, so
  try writing a block in its natural order before searching.

- `MATCH_CXXFLAGS` (default `/TP /GX`) sets the flags for the `.cpp` modules. Dropping `/GX` makes `create_media_player` worse
  (48/84) and changes `init_subsystems`, so the default stays; `vsl_model_load` is unchanged by it.

- **`setfunc.py` and `#ifdef PIU_ORIGINAL` functions.** `variants.py` compiles the first definition of a function, which is
  the `#ifdef PIU_ORIGINAL` copy when one exists, and `setfunc.py` then replaces the whole conditional block with that body.
  For a wrapped function, edit both bodies by hand (the port body keeps its `plat_*` calls). Always run `make` and the 64-bit
  `g++ -fsyntax-only` check before committing.

- **Types the shim decides.** `tools/match/shim/stdbool.h` makes `bool` a byte (as C99 and the original's byte flags), and
  `vfs_off` is a 32-bit `int` under `PIU_ORIGINAL` (the original seeks with 32-bit offsets; a 64-bit offset adds `cdq` and an
  extra push at every call). A function whose flag is an int in the original (`setup_eeprom_test`, `sgl_find_texture`,
  `main_window_proc`) declares it `int`.

- **Which compiler built the game.** The Rich header of `PIU32.EXE` lists 13 C and 32 C++ objects for build 9044: 11 of the C ones are
  libpng and `crc32`, so the game is 32 C++ and 2 C objects (`tools/link/README.md`). Build 8047 (125 C, 8 C++) is the static CRT, 9466 (9 objects) is zlib built with VC7.0. The SP5 Processor Pack (c2 9044)
  therefore is the right compiler; other VC6 service packs need not be tried.

- **Per-function flag check.** Twelve more flag sets (`/O1`, `/Ox`, `/Og /Oi /Ot /Oy /Ob1`, `/O2 /Oy-`, `/G5`, `/G6`, `/GB`, `/Od`,
  `/Zp1`, `/Oa`, `/Ow`, `/Ox /Oy-`) were compared function by function against `/O2`: none identifies a single function that `/O2` misses
  (`/Ox`, `/Og…`, `/G5`, `/GB`, `/Zp1` give the same set; the others are strict subsets). So no function was built with different flags.

## Source forms: bitfields, uninitialised locals and exit labels

Found while matching `big_font` and `lockchip`.

- An `xor/and/xor` merge and `or X,bit` / `and X,~bit` if/else pairs are **bitfield stores** in the original source (a local
  `union { byte b; struct { b0:1; pad:5; b6:1; b7:1 } s; struct { lo2:2; mid:4; hi2:2 } t; }`), not shifts and masks.
- A load from an argument slot that looks like a dead read can be an **uninitialised local** that VC6 placed in that slot
  (`lockchip_dec_chunk`'s accumulator lives in the `len` slot). Port side: initialise it under `#ifndef PIU_ORIGINAL`.
- `mov reg,0` where the original has `xor reg,reg`: the zeroing statement sits after a flag-setting statement whose flags the
  branch reuses. Move the `= 0` earlier (`i = 0; n = len;`).
- A return value zeroed before unrelated work in a failure path means **one result variable and one exit label** (`goto out`).
- A value used once as a call argument right after the loop test is `buf[i++]` inside the call (no cached char variable).
- Unsigned `i`/`n` loop counters give the `jbe` guard.

## Source forms: locals, stack slots and calls

- `ex_fgets`: Ghidra's `&buf` / `(char)buf` was a real `char c` local that VC6 placed in the argument slot; `break`s to one shared tail
  reproduce the duplicated terminator store and the three epilogues. Writing the duplication out in source made it worse.
- A run of adjacent zero stores to a small global array that shares `eax` with a following `rep stos` is a `memset` of that array.
- `sub esp,8` versus `push ecx` plus a reused argument slot can hinge on declaration initialisers or declaration order.
- A 16-bit `movzx ax,..` followed by a 32-bit push with no extension means the callee's parameter is `ushort`.
- A function that duplicates a block (credit sound, coin display) is often the same text written twice in the original, not a shared call.
- Ordering matters inside a `switch` fall-through: a missing `break` in the decompile (a case that "falls into" the next) can be a decompiler
  artefact; the original had a `jmp`. Check the case boundaries before searching other forms (`main_window_proc`).
- `HIWORD(x)` expands to `((WORD)(((DWORD)(x) >> 16) & 0xFFFF))`; the original's `shr ecx,0x10; jne` only comes from that macro form.
- `tools/match/idiff.py` mis-matches `__stdcall` symbols (`_name@16`); a copy that strips the `@N` works.
- A stuck function is best handed to someone fresh with the instruction diff and the list of forms already tried; that closed 13 functions in about
  90 minutes, after about 50 single-site forms had failed.

## Source forms: control flow, register allocation and loops

- A `push` hoisted above a test with a join in the middle of a push sequence means the whole call or block is written in both arms.
- A global flag expression CSE'd into a stack slot means the source repeats the expression; an invariant computed after the loop guard means it sits inside the loop.
- A function ending in `jmp` to an address missing from `functions.tsv` is a separate function Ghidra merged (also inflates the previous function's length).
- Port-only hook calls must be compiled out under `PIU_ORIGINAL`.
- VC6 `/O2` turns a forward byte loop `a[i] = a[i+1]` into `rep movsb`; `memcpy` always gives `shr ecx,2`.
- Reusing one counter for a later loop forces a register copy; a separate counter keeps induction variables apart.
- Routing a choice through a 0/1 flag (`on`) changes the block layout the way the original has it (out-of-line ON blocks in `setup_io_test_menu`).
- VC6 orders stack slots by weighted reference count after CSE, not declaration; block-scoped locals go after function-level ones; two unrelated regions can share one hoisted temporary, so a slot swap can mean the original used a different variable in one region.
- An `(x & mask) ^ bit` stays and-then-xor only when the loaded variable is signed.
- Statement order inside a switch that updates three globals can flip the whole function's register allocation (`song_select_frame`).
- A float CSE temporary with an `fstp`/`fld` round trip next to a second `fild` of the same int means a `(double)int * float` product stored to a float variable.
- `draw_and_advance_step_rows` (closed after five attempts): the declared float/double type of locals changes the IR without changing instructions and can flip scheduling and operand order. The position expression goes into a `double row_position` local and `diff` is a `float`; with that the head and the per-site cell-address mixture (`CCCCC ppCCC pCpCpCpCpC`) both match. Spellings of the cell expressions never mattered; the count of expression nodes before the loop did.

## Which modules could be C++ (MATCH_ALLCXX)
`MATCH_ALLCXX=1 MATCH_WORK=<dir> tools/match/build.sh` compiles every module as C++ (`/TP /GX`). The Rich header of bin/PIU32.EXE says
32 of the game's 34 own objects were compiled by the C++ compiler and 2 by the C compiler (`tools/link/README.md`), while the
repository has 12 `.cpp` files. Of the 41 `.c` modules, 23 compile as C++ and match exactly as many functions as they do as C
(no module differs), and 18 do not compile as C++ as written (`void *` conversions, COM through `lpVtbl`, `const` casts: our source, not
proof about the original). The codegen of these modules is the same in C and in C++, so this check gives no evidence for or against C++;
the 32 C++ objects cannot be assigned to modules from the compiler output.
