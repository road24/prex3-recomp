# Status

Where the project stands: what is done, what was not run, the known limits of the evidence, and what is still open
before a release. For how the results were obtained, see [VERIFICATION.md](VERIFICATION.md).

## Done

Items 1 to 3 and 5 were reached on the source tagged `v1.0-exact`. On the current source item 1 still holds, item 2 does
not, and item 5 cannot be built because it needs the link step ([VERIFICATION.md](VERIFICATION.md)).

1. Every game function that has an address in the original (473 of them) compiles, with the original compiler, to the
   original's bytes. This is a masked, per-function comparison and serves as a diagnostic.
2. The objects link, with the original linker, to the original file apart from the time stamp, the Rich header and
   the 20-byte PC-hack patch. This whole-file comparison has no masks, and the result rests on it.
3. Names and types. No disassembler placeholder names are left in `src/game` or `src/generated`. Locals, parameters,
   globals, struct fields and string labels are named from how the binary uses them. Arrays are real arrays
   (`g_stx_blocks` is `STXBlock[50][10]`), and struct fields have no Hungarian prefixes.
4. The eight classes that the binary shows to be C++ (`this` in `ecx`, constructors returning `this`, vtables) are
   C++ in `src/game/*.cpp`. The rest of the game is C.
5. `PIU_NULLPACK` reproduces the patched original's behaviour from source, with free-play variants of the scenarios
   ([PATCHES.md](PATCHES.md)).
6. The Windows build of the port passes the 17 scenarios ([TEST-HARNESS.md](TEST-HARNESS.md)).

## Not run

1. Native Linux (32 and 64 bit) and the Switch emulator. They need SDL2 development packages and 32-bit libraries, or
   Ryujinx, which the machine used did not have. Run `make test-linux`, `make test-linux64` and `make test-switch` on
   a machine that has them.
2. Port-only code, the `#else` paths of `PIU_ORIGINAL`, is not byte-compared. The scenario scripts are its only check.
3. The scripts are not a full playthrough. They follow boot, menus, coins, setup, step codes, a full game of each mode
   and a failing stage. They do not play every song or check every screen.

## Known limits of the evidence

1. `g_song_table` starts at `0x00ed6fb0` with a leading `int` that no instruction touches. The 150 entries of 76 bytes
   tile exactly between the neighbouring objects, and that tiling is the only evidence for those 4 bytes.
2. Where the original reads or writes outside an array, the source keeps the behaviour. In `stx.c` and `step_mode.c`
   there are unbounded sub-block loops that can walk into the next block, and `[49 + 1][0]` reads into
   `g_stx_block_counts`. With the 2-D array types these accesses are formally out of bounds in the port. GCC `-O1`
   does not exploit that; at `-O2`, add `-fno-aggressive-loop-optimizations`.
3. Some behaviours of the original look like defects and are kept because the bytes require them:
   `song_select_confirm` can increment `song_play_counts[g_song_count]` when the song is not found;
   `install_giveio_driver` overwrites the service manager handle; `set_fullscreen_display_mode` has no exit except
   success; `SglMaterial.line_width` is never loaded by `vsl_load_material`.

## Open before release

These are observations, not decisions.

1. Licence. The repository is under the MIT licence (`LICENSE`). `src/generated/` holds data copied from the original
   (fonts, tables, the lock chip test vectors), and the source is a reconstruction of Andamiro's program; the licence
   does not grant rights to either. The third-party code is listed in the next section.
2. Comments in `src/` left over from the reverse-engineering work: references to the disassembler project and to
   working notes, and some of the `rebuild:` remarks.
3. `tools/match/PLAN.md` and `METRICS.md` describe how the byte-matching work was organised (triage tiers, stopping
   rules). They are a history of the method. `README.md` in the same directory is the reference.
4. Provenance of data files. `tools/functions.tsv` and `tools/hooks/symbols/original.sym` are lists of addresses and
   names exported from the analysis of the original. The generators that made them are not in this repository.
5. `src/generated/` is maintained by hand now. `game_tables.c` came from `tools/extract_tables.py` and has two later
   hand edits that the tool does not write, so regenerating it does not give the committed file.
6. The 369 string labels are named `g_str_<text>` from their own text. Naming them by role would need one check per
   place of use.
7. `tools/link/README.md` and `tools/match/README.md` are still written as working logs. They could be tidied into
   reference form.

## Third-party code

| # | Code | Where | Licence |
| --- | --- | --- | --- |
| 1 | zlib 1.1.4 | `third_party/zlib-1.1.4/` | The zlib licence, in its `README` |
| 2 | libpng 1.2.5 | `third_party/libpng-1.2.5/` | The libpng licence, in its `LICENSE` file |
| 3 | dr_libs (`dr_mp3.h`) | `third_party/dr_libs/` | Public domain (Unlicense) or MIT-0, stated at the end of `dr_mp3.h` |
| 4 | SDL2 2.32.10 | Downloaded by `tools/fetch_sdl2.sh` into `third_party/` | See `LICENSE.txt` in the downloaded package |
| 5 | pumptools, lock chip code | `src/game/lockchip_emu.c` | The Unlicense |
| 6 | mk5-loader | Followed by `src/game/io_emu.c` and `tools/hooks` | MIT |
| 7 | andamiro_mk5 | The design `tools/hooks` is adapted from | No licence file at the commit used |

`tools/hooks/README.md` gives the exact attribution for items 6 and 7, and the header of `src/game/lockchip_emu.c`
for item 5.
