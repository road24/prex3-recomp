# tools/link/layout_data: the game's data at the original addresses

Part of `tools/link/build.sh` (see `tools/link/README.md` for the whole link and its result: `.rdata` and `.data` of
the rebuilt EXE are byte-identical to `bin/PIU32.EXE`).

| File | What it does |
| --- | --- |
| `gen_data.py` | Writes `layout_data.obj`: the game's floating constants and vtables (`.rdata` 0x004372d0-0x00437598) and strings and tables (`.data` 0x0043a0a0-0x00442600) at their original addresses. Bytes come from the compiled `link_strings.obj`, `game_tables.obj`, `lockchip_vectors.obj` and from the COMDATs of the game modules; each is compared with the original. Writes a report with every fallback (original bytes used). These three objects are then not linked. |
| `datarefs.py` | Original address of each data symbol: the operand the original has at every relocation site of a function that is byte-identical to it. |
| `lib_order.txt` | The members of strmiids, zlib, libpng and libc in the order the original linker loaded them, with the evidence for each member without code. `tools/link/gen_lead.py` orders the game's references by it; `tools/link/check_lib_order.py` compares each build's `/verbose` log with it. |
| `extract_members.py` | Extracts those members as objects; `gen_data.py` reads them (which constants the libraries bring themselves). They are not linked: the libraries are. |
| `find_lib_order.py` | How `lib_order.txt` was found: each member's `.text`, relocation sites masked, searched in the original. |
| `cmp_data.py` | `cmp_data.py ORIGINAL REBUILT [--section NAME] [--ranges N] [--map MAP]`: differing bytes and ranges per section. |
| `coff.py`, `pe.py` | COFF object / library reader and writer, PE reader. |

## Result

- `gen/layout_data.report.txt` of the build: 142 `.rdata` and 515 `.data` objects placed, 0 fallbacks, 0 problems,
  nothing unplaced. Every byte of `layout_data.obj` comes from a compiled object of the repository.
- This step depends on particular source forms (`tools/link/README.md`, "Source forms the layout requires"), among them: `credit.c`
  `0.2f`, the tempo constant of `stage.c`, the format strings of `song_select_confirm`, the port-only lock functions of
  `lockchip.c`, `g_dir_suffixes`, the unreferenced pointer to "LogFile.txt" at 0x0043a4b8.
- Import tables, the order of the library members and the CRT's `.bss` are the linker's work, driven by `lead.obj`
  (`tools/link/README.md`, "The original link, reconstructed").
- "WAVE" at 0x00437580 is in `.rdata` in the original; the repository has a literal (a `.data` COMDAT of dsound.obj),
  which `layout_data.obj` places there.
