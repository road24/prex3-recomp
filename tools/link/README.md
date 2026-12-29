# tools/link: link the PIU_ORIGINAL code path into bin/PIU32.EXE

`tools/match` proves, object by object, that the source compiles to the machine code of `bin/PIU32.EXE`.
`tools/link/build.sh` links those objects, with the original linker and libraries, into an EXE laid out like the
original.

**The link works only on the source tagged `v1.0-exact`.** Check that tag out first: the current source has been
reorganised, and `build.sh` stops at the link step on it.

## Result

`PIU32_REBUILT.EXE`, exactly as VC6 `LINK.EXE` writes it, against `bin/PIU32.EXE`
(`python3 -I tools/link/exe_compare.py bin/PIU32.EXE $LINK_WORK/PIU32_REBUILT.EXE`, which compares every byte of the two
files):

| Region | Bytes | Differ |
| --- | --- | --- |
| DOS header and stub, PE headers (every field except the time stamp), section table, header padding | 4096 − 140 | 0 |
| Rich header (file 0x80–0x107) | 136 | 116 |
| `TimeDateStamp` (file 0x110) | 4 | 4 |
| `.text` 0x00401000, virtual size 0x358b5 | 219 317 | 0 outside the PC-hack patch sites; 15 of the 20 patch-site bytes |
| `.rdata` 0x00437000, virtual size 0x2708 (import tables included) | 9 992 | 0 |
| `.data` 0x0043a000, virtual size 0xedbec8 (61 440 bytes in the file) | 15 580 872 | 0 |
| `.rsrc` 0x01316000 | 1 778 480 | 0 |
| padding after each section's virtual size | | 0 |

After the two post-link steps the file **is** the original:

```text
PIU32_REBUILT.EXE  --patch_pe_header.py-->  (time stamp and Rich header COPIED from bin/PIU32.EXE)
                   --apply_pchack.py---->   PIU32_REBUILT.pchack.EXE     md5 d3a7a2c4373152caa6d496fe12d38cde = bin/PIU32.EXE
```

Nothing is unexplained. What is **not derived** from the repository's source and the original tools is listed under
"Stand-ins and copies" below; read that list before quoting the result.

## Use

```sh
tools/link/build.sh              # about 25 s (50 s the first time); needs the toolchains of tools/match/README.md (VC6 SP5 PP, VC7.0 for zlib)
tools/link/loader_check.sh       # starts the EXE in an empty directory, reports, stops it
python3 -I tools/link/exe_compare.py bin/PIU32.EXE $LINK_WORK/PIU32_REBUILT.EXE      # every difference, by region
```

Outputs in `$LINK_WORK` (default `build/link`):

| File | What |
| --- | --- |
| `PIU32_REBUILT.EXE` | the linker's output, untouched: the arcade (unpatched) build with this link's time stamp and Rich header |
| `PIU32_REBUILT.pchack.EXE` | the same + `patch_pe_header.py` + `apply_pchack.py`; the build compares its MD5 with `bin/PIU32.EXE` |
| `PIU32_REBUILT.map`, `.sym.tsv` | linker map and the map as a table (`mapsym.py`) |
| `PIU32_REBUILT.reloc.EXE` | second link with `/fixed:no`, only for `exe_compare.py` (address fields) |
| `link.log`, `link_reloc.log` (`/verbose`), `gen/` (reports, generated sources), `obj/` | |

Nothing under `tools/match`, its work directory or `src/` is written. Environment: `VC6PP`, `VC7DIR`, `LINK_WORK`,
`LINK_ROOT`, `LINK_JOBS`.

## The original link, reconstructed

The command line that reproduces the original (written to `obj/link.rsp`):

```text
/subsystem:windows /base:0x400000 /machine:ix86 /fixed          (no /entry; default /OPT:REF,ICF)
<game objects, in address order> <the .res>
kernel32.lib user32.lib gdi32.lib advapi32.lib ole32.lib strmiids.lib opengl32.lib glu32.lib
zlib.lib libpng.lib winmm.lib dsound.lib   uuid.lib libc.lib oldnames.lib
```

`kernel32 user32 gdi32 advapi32 ole32` are, in this order, the libraries of a default VC6 project that the game uses;
`uuid.lib libc.lib oldnames.lib` stand for the default libraries of the objects (`/ML`; here `/nodefaultlib` and the
three named). Evidence for each point:

- **How VC6 LINK searches libraries** (its `/verbose` output shows it, and the rebuilt EXE confirms it byte for byte).
  The linker keeps the undefined symbols in a list, in order of first reference. It visits the libraries in
  command-line order, again and again until a whole round resolves nothing. In one visit it walks the list from the
  start; a member it loads appends its own undefined symbols to the end, and the walk continues over them. So the
  members of one library are loaded breadth-first from the objects' references, and the load order is the order of the
  contributions in `.text`, `.rdata`, `.data`, `.bss` and in the import hint/name table.
- **Library order.** Code after the game: the two GLU32 import thunks (0x0041e5c0), zlib, libpng, the DSOUND thunk
  (0x00429c7c), the C runtime, the KERNEL32 thunk for `RtlUnwind` (0x004364b0), seven more CRT members. The import
  descriptors are in the order KERNEL32, USER32, GDI32, ADVAPI32, ole32, OPENGL32, GLU32, WINMM, DSOUND (order of the
  first visit that loaded something). The hint/name table has KERNEL32's 18 game imports, the other DLLs, then
  KERNEL32's 55 CRT imports in the order of the CRT members that need them: `libc.lib` came after the import libraries
  and KERNEL32 was visited again in the second round. The strmiids GUIDs are in `.rdata` before zlib's constants, so
  `strmiids.lib` came before `zlib.lib` (its exact place is not determined; nor is that of `winmm.lib` between
  `glu32.lib` and the DSOUND library).
- **zlib and libpng are two libraries, and `crc32.c` is in libpng's.** zlib's members are loaded breadth-first from
  `uncompress` (uncompr, inflate, infblock, adler32, zutil, infcodes, inftrees, infutil, inffast) before any libpng
  member; `crc32` sits between `pngtrans` and `pngset` and is VC6 `/O1` code (272 bytes; VC7.0 makes 265), while the
  other zlib members are VC7.0 `/O1`. So `libpng.lib` was built with VC6 together with zlib's `crc32.c`, and `zlib.lib`
  with VC7.0.
- **No `/entry`.** `wincrt0.obj` (`WinMainCRTStartup`, 0x0042b1c8) is loaded after the last member the game refers to
  (`exsup3`) and before the members only zlib and libpng refer to (`memcpy`, `abort`, `memset` ...). The linker adds the
  default entry point to the undefined list after reading the objects; with `/entry:` on the command line it is first.
- **Six C runtime functions are called by their old names** (`chdir`, `getcwd`, `strcmpi`, `access`, `unlink`,
  `strlwr`). The last seven CRT members (chdir, getcwd, stricmp, access, unlink, strlwr, mbtoupr) are loaded in the
  SECOND visit of `libc.lib`, after the `RtlUnwind` thunk of KERNEL32's second visit: in the first round they were
  resolved by the alias members of `oldnames.lib` (`_chdir` → `__chdir`), which comes after `libc.lib`. The eleven
  `0xcc` bytes at 0x004364a5 are the alignment of the alias members' empty 16-byte aligned `.text` sections. The Rich
  header agrees: six alias objects.
- **The order in which the game refers to the libraries** is not the order of this repository's modules. The build
  recovers it from the result: `gen_lead.py` writes `lead.obj`, the first object of the link, which only declares the
  library symbols the game objects refer to (33 CRT members, `uncompress`, libpng's entry points, five GUIDs, the
  imports), ordered by the place of their members in the original (`layout_data/lib_order.txt`, hint/name table). All
  other members (155 of libc's 188) are then loaded by the linker's own walk. `check_lib_order.py` compares the
  `/verbose` log of each build with `lib_order.txt`.

### Import tables

`.idata$5` (the IAT, 0x00437000) and `.idata$4` (the lookup table) are sorted by DLL name, but inside a DLL the slots
are in neither load nor name order (KERNEL32 starts `GetCommandLineA, GetVersionExA, DeleteFileA ... `). Read from
`LINK.EXE` 6.00.8447 (function 0x0040f580 and its caller 0x004422a8), and modelled in `iat_order.py`:

1. each loaded import member appends one slot to the group's list (load order); the member with the DLL's null
   terminator is loaded at the end of the first visit of its library;
2. the list is copied into an array and sorted with `qsort` from `MSVCRT.DLL`; the comparison is `strcmp` of the DLL
   names, so all slots of one DLL are equal and `qsort`, which is not stable, leaves them where its partitioning
   happens to put them;
3. each null terminator is moved to the end of its DLL.

The result is a pure function of the list of ALL slots of the link, and the list includes the slots of imports that
are loaded and later **discarded** as unreferenced (`/OPT:REF`): they appear in no table of the EXE but take part in
the sort. `python3 -I tools/link/iat_order.py bin/PIU32.EXE`:

```text
no discarded slot                                              68 of 171 slots as in the file
+ KERNEL32 SetConsoleCtrlHandler                               67 of 171
+ 3 USER32 before ValidateRect, 1 ADVAPI32 after OpenServiceA 171 of 171
```

- `SetConsoleCtrlHandler` is libc's (`winsig.obj` refers to it; the code using it is dropped): every link has it.
- **The original link loaded four more imports and discarded them:** three of USER32, loaded among the first four
  USER32 imports (before `DestroyWindow`), and one of ADVAPI32, loaded right before or after `OpenServiceA`. No set of
  one, two or three extra slots, each next to a slot of its own DLL, reproduces the table (all 1 198 143 combinations
  tried), and the Rich header counts
  176 import members = 171 + 5. So the original's objects named four imports that no linked code used (dead code the
  compiler removed after it had made the symbol, as with `IID_IMediaSeeking`).
- The `qsort` is the median-of-three one of a current `msvcrt.dll` (the model's `new_qsort`, checked against the DLL
  with a test program on 120 random arrays). `LINK.EXE` imports `qsort` from `MSVCRT.DLL`, so its output depends on
  the DLL of the machine it runs on; the one of a current Windows gives the original's table.

### COMDAT folding

`/OPT:ICF` (function 0x00433690 of `LINK.EXE`) sorts the linker's table of ALL external and COMDAT symbols with the
same `qsort` by (section size, relocation count) and folds neighbours with equal contents into the first. libc's
`a_map.obj` and `a_cmp.obj` each have a static `strncnt` (43 bytes, same contents); the original kept `a_map.obj`'s
(0x004300f7) and dropped the other. Which one survives depends on the number and order of every symbol of the link
(one more unreferenced small function can flip it). The original's symbol table is not known, so this cannot be
derived. `build.sh` links with N unreferenced one-byte COMDAT functions (`gen_icfpad.py`)
for N = 0, 1, 2 ... and keeps the first N for which the map shows `a_map.obj`'s `strncnt` (N = 1 at the tag). The padding
functions are dropped by the linker; nothing of them is in the EXE.

The three scalar deleting destructors (`??_GHan`, `??_GLogObject`, `??_GMediaPlayer`) stay COMDAT in the link: the
compiler makes them COMDAT without `/Gy` too, and pads them with `nop` as the original has them.

### What the Rich header of the original says

`python3 -I tools/link/rich_header.py bin/PIU32.EXE $LINK_WORK/PIU32_REBUILT.EXE` decodes both. The original's counts,
and what they confirm:

| Product, build | Count | Meaning | Rebuilt |
| --- | --- | --- | --- |
| VC6 C 8047 / C++ 8047 / MASM 6.13 | 125 / 8 / 30 | libc members | equal |
| alias objects | 6 | the six old names of `oldnames.lib` | equal |
| VC7.0 C compiler 9466 | 9 | the nine zlib members | equal |
| LINK 5.12 import-library members | 17 | descriptor and terminator members of the eight SDK import libraries | equal |
| import members | 176 | 171 imports + 5 discarded | equal |
| CVTRES | 1 | the `.res` | equal |
| no `@comp.id` | 6 | the six strmiids GUID members (so `IID_IMediaSeeking` was loaded as a member) | 485: + the generated objects |
| LIB 7.00 build 9210 | 2 | descriptor and terminator of the DSOUND import library (a DirectX SDK library made with VC7 tools) | 0; 2 of LINK 6.00 (the library made here) |
| VC6 SP5 PP C compiler 9044 | 13 | 11 are libpng's ten members and `crc32`; **2 C objects of the game** | 49 |
| VC6 SP5 PP C++ compiler 9044 | 32 | **32 C++ objects of the game** | 11 |

The original game was 32 C++ and 2 C translation units; this build compiles 11 C++ and 38 C modules. That is why the
Rich header cannot come out of this link, and why it is copied.

## What the build does

1. **Source copy** with the same edits as the matching build and the **same compiler command line** (`/O2 /MT
   /DPIU_ORIGINAL`, `/TP /GX` for `.cpp`). The last compile check runs `tools/match/modmatch.py` on these objects.
2. **BSS** (`gen_defs.py`): one page-aligned `.bss` section the size of the original's zero-initialised range with a
   symbol per global at its original offset (`link_bss.obj`); `gen_abs.py` gives the 23 variables of
   `static_init_unused` absolute addresses.
3. **C and C++ names** (`gen_alias.py`): weak aliases between C and C++ decorated names (195).
4. **zlib 1.1.4** (VC7.0 `/O1`) and **libpng 1.2.5** + zlib's `crc32.c` (VC6 `/O1`) as `zlib.lib` and `libpng.lib`.
5. **DSOUND by ordinal**: an import library made from a `.def` (`DirectSoundCreate @1 NONAME`).
6. **Resources** (`gen_res.py`): the original's `.rsrc` copied into a `.res` (35 `WAVE`, one version resource).
7. **Game code** (`explode.py`): every function with an original address becomes an object of its own (16-byte
   aligned, `nop` padded), linked in address order; the rest of each module (statics, initializer table) is linked
   before them. The C++ initializer table of `crt_init.c` gets alignment 4 (26 entries from 0x0043a004).
8. **Game data** (`layout_data/gen_data.py`): `layout_data.obj` holds the game's `.rdata` (0x004372d0–0x00437598) and
   `.data` (0x0043a0a0–0x00442600) at the original addresses, built from the COMPILED objects (string literals and
   constants of the modules, `link_strings.obj`, `game_tables.obj`, `lockchip_vectors.obj`); every byte is checked
   against the original and a fallback to the original's bytes would be reported (`gen/layout_data.report.txt`:
   0 fallbacks). See `layout_data/README.md`.
9. **`lead.obj`** (`gen_lead.py`) and the **link** as described above; the COMDAT-folding calibration; a second,
   `/fixed:no /verbose` link.
10. **Checks**: imports, addresses of the 743 named globals and 858 functions, `modmatch.py`, `check_lib_order.py`,
    `exe_compare.py` on the whole file, then `patch_pe_header.py` + `apply_pchack.py` and the MD5 against
    `bin/PIU32.EXE`.

## Stand-ins and copies: what is NOT derived

| Item | What it is | Why |
| --- | --- | --- |
| time stamp, Rich header | **copied from `bin/PIU32.EXE`** by `patch_pe_header.py`, after the link | VC6 LINK always writes the current time; the Rich header counts the original's objects (see above). `PIU32_REBUILT.EXE` itself is left as linked |
| PC-hack patch | 20 bytes at 8 sites, written out in `apply_pchack.py` (each site is checked before it is changed) | `bin/PIU32.EXE` is a patched copy of the arcade build; the source is the arcade build |
| `.rsrc` | copied from the original into a `.res` | the sound effects and version resource are data |
| four discarded imports | `GetKeyState`, `GetAsyncKeyState`, `SetCursor` (USER32), `ControlService` (ADVAPI32), declared in `lead.obj` | number and place are evidence (import table order, Rich header); the **names are arbitrary**: a discarded import leaves no trace |
| COMDAT-folding padding | N unreferenced one-byte functions, N found by trial (`gen_icfpad.py`) | the survivor of two identical functions depends on the original's unknown symbol table |
| `lead.obj` | declarations in the original's order of first reference | the original's objects and their order of reference are not the repository's modules; the order is read off the original's layout |
| `_IID_IMediaSeeking` | declared in `lead.obj` | the GUID is in the original (0x004375f8) and no code refers to it |
| `layout_data.obj`, one object per function | the repository's compiled data and code, re-cut to the original's addresses | the original's 34 translation units are not known; address order stands for object order |
| alignment 4 of the initializer table | flag patched in `x/rest/crt_init.obj` | the table is one array in `crt_init.c`; the original had 26 separate four-byte entries |
| `strcmpi` | chosen over `stricmp` | the layout proves an old name of `stricmp.obj` was used, not which of the two |
| DSOUND import library | made here with VC6 LIB | the original's was a DirectX SDK library (Rich header); the linked bytes are equal |

## Source forms the layout requires

The layout only matches when the source is written as follows. Each row gives the form used and why it is needed.

| File | Form used | Evidence |
| --- | --- | --- |
| `src/game/music.cpp`, `ioport.c`, `system.cpp`, `exfile.c`, `src/platform/vfs.h`; `console.c`, `font.c`, `respack.c`, `sprite.c`, `stage.c`, `step_mode.c`, `texture_manager.c` | `_unlink`, `_access`, `_getcwd`, `_strlwr`, `_chdir`, `_strcmpi` → `unlink`, `access`, `getcwd`, `strlwr`, `chdir`, `strcmpi` (`win32_compat.h` maps `strcmpi` and `strlwr` for the non-Windows port) | the seven CRT members are loaded in the second visit of `libc.lib` (see "Six C runtime functions"); same call bytes |
| `src/game/lockchip.c` | `lockchip_mode`, the port's `lockchip_dec_chunk`, `lockchip_dec_chunk_self_test`, `lockchip_show_error_and_hang` are `#ifndef PIU_ORIGINAL` | `static int mode = -1` put 4 bytes into `.data` before zlib's data at 0x00442600 |
| `src/generated/game_tables.c` | `g_dir_suffixes` = `{ g_empty_string, g_empty_string }` (was `""` twice) | the original's two pointers are 0x00ed080c |
| `src/generated/game_tables.c`, `.h` | new `char *g_unreferenced_43a4b8 = "LogFile.txt";` | 0x0043a4b8 holds a pointer to the literal that follows it; nothing refers to it. `tools/extract_tables.py` generates this file and does not write these two edits |
| `tools/link/` | no shim object | `plat_swap_buffers` is only named by the port-only lock code |

The code layout requires these as well: `operator new`/`delete` instead of `malloc`/`free` in three C++ modules, the thunk
`thunk_sgl_clear_material_table`, two functions that the disassembler had merged (`eeprom_wait_ready`, `eeprom_empty_0041c0c0`), case
orders (`idle_frame_update`, `main_window_proc`, `song_select_confirm`), operand orders (`png_read_from_memory_callback`,
`ex_feof`), the CRT calls behind the `vfs_*` names, `credit.c` `0.2f`, the tempo constant of `stage.c`.

## Running it

- `PIU32_REBUILT.pchack.EXE` is `bin/PIU32.EXE` (same MD5): `tools/hooks/run_hooked.sh` with its default EXE is the run
  of that file.
- `PIU32_REBUILT.EXE` is the arcade build: it runs the lock-chip self-test. `tools/hooks/run_all.sh --rebuilt` makes
  `PIU32_REBUILT_NOLOCK.EXE` with `patch_nolock.py` (`lockchip_self_test` → `mov eax,1; ret`, found through the map; the
  function is at its original address 0x0041ce80 now) and a symbol file from the map (`tools/hooks/mksym.py`).
- `loader_check.sh` starts the EXE in an empty directory: CRT startup, static initializers, `WinMain`, then the
  original's message box ("Illegal use or copy of this game") because `\\.\giveio` does not exist.

## Finding symbols: the map

Every function and named global of the rebuilt EXE is at its original address, so the addresses of the original
(`tools/functions.tsv`, `piu32.h`) are valid. The map still names them:

```sh
python3 -I tools/link/mapsym.py $LINK_WORK/PIU32_REBUILT.map port_out_byte eeprom_read_word g_main_hwnd
python3 -I tools/link/mapsym.py MAP --compare tools/functions.tsv               # rebuilt against original, per function
python3 -I tools/link/mapsym.py MAP --compare-data TREE/src/generated/piu32.h   # the same for globals
```

## Files

| File | Role |
| --- | --- |
| `build.sh` | the one entry point |
| `gen_defs.py`, `gen_abs.py`, `gen_alias.py`, `gen_order.py`, `gen_res.py`, `explode.py`, `coffsyms.py` | BSS object, absolute symbols, C/C++ aliases, module order, `.res`, one object per function |
| `layout_data/` | `gen_data.py` (game data at original addresses), `datarefs.py`, `lib_order.txt`, `extract_members.py`, `find_lib_order.py`, `cmp_data.py`, `coff.py`, `pe.py` |
| `gen_lead.py`, `gen_icfpad.py` | `lead.obj`; COMDAT-folding padding |
| `check_lib_order.py`, `iat_order.py`, `rich_header.py` | load order against `lib_order.txt`; model of the import table order; Rich header decoder |
| `exe_compare.py`, `mapsym.py`, `peimports.py`, `pesections.py` | comparisons |
| `patch_pe_header.py`, `apply_pchack.py`, `patch_nolock.py` | post-link: header copy, PC-hack patch, lock self-test skip for the hook runs |
| `link_crt_init.c`, `link_dsound_stub.c` | used only if `crt_init.c` or `dsound.c` does not compile with VC6 (both compile) |
| `loader_check.sh` | start the EXE once |
