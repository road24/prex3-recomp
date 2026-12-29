# Matching plan (historical): what to work on, when to stop, what is out of scope

This document records how the matching work was organised: which functions to work on first, when to give up on one, and
what to leave out. The work is finished and every function now matches. The current state and tools are described in
[README.md](README.md).

The rules below are written as they were given at the time, so "do", "stop" and "build" are instructions to whoever was
matching then. Some files they propose (`postponed.tsv`, `attempts.tsv`, `baseline.tsv`, `thiscall.py`) are not in this
repository.

### Terms

| # | Term | Meaning |
| --- | --- | --- |
| 1 | Module | One source file of the game |
| 2 | Identical, `IDENT` | The function compiles to the original's bytes, ignoring address fields |
| 3 | Closed module | A module in which every function in scope is identical |
| 4 | Port-only | A function written for the port, with nothing to match in the original |
| 5 | Verdict | The label `triage.py` gives a function to say what to do with it (see [METRICS.md](METRICS.md)) |
| 6 | Tier, `W`, lever | Measures of how far a function is from matching (see [METRICS.md](METRICS.md)) |
| 7 | Round | One cycle of reading the differences, writing variants and compiling them |

### Starting point

The figures in this plan were measured on a build snapshot named `cur` (2026-12-26): 420 compiled functions, 217
identical, 8 modules closed. Expected success rates come from one 76-minute session (`--calib ob`: 31 matches, about
2.5 minutes per match for the easier functions). Numbers marked *(estimate)* were not measured.

## 1. Scope

- **Module goal:** a module is closed when every function *that has an original counterpart and is not listed
  port-only* is identical **and verified** (section 5). Port-only functions are excluded, not failures.
- **Port-only is a list, not a verdict.** New file `tools/match/port_only.tsv`: `function, module, original address
  or "-", reason code, evidence, date`. Reason codes: `NO-ORIGINAL` (no address in the EXE), `PLATFORM` (Win32 window,
  GIVEIO/port I/O, DirectSound, DirectShow), `LOCKCHIP` (hardware replaced by the pumptools algorithm), `PORT-STUB`.
  `triage.py` must take the exclusion from this file only. At the time it derived it from `sim < 0.50` and from `NOADDR`,
  and both leaked (below).
- **Rules that keep the list honest:**
  1. An entry needs a reason that can be checked in the source (an API family, port I/O, a port-side helper), never
     "too hard" or a metric value. `sim`, `W` and size are not admissible as evidence.
  2. An entry with an original address stays visible: reported as `excluded: N functions, B original bytes` per module
     and in the project total, next to the matched share.
  3. A function split by the port into helpers is **not** port-only. Its helpers are (`NO-ORIGINAL`), the parent is
     `POSTPONE (needs re-inlining)`.
  4. The list changes only in its own commit, with the reason in the message.
- **Candidates for the list at the time** (to be confirmed entry by entry): 33 `NOADDR` functions; `ioport` (4),
  `gl_window` (2), `winmain` (`WinMain`, `main_window_proc`), `media_player` (4), `open_music_via_temp_file`,
  `lockchip_dec_chunk`, `lockchip_startup_check`, `lockchip_stage_check`, `log_printf_noop`; and the functions of the
  modules that are not compiled at all (`dsound`, `respack`, GIVEIO install, `media_open_file`,
  `set_fullscreen_display_mode`: about 25 functions, 3,700 original bytes, absent from every denominator at the baseline).
- **Not port-only, although `triage.py` says so:** `apply_mode_mirror` (25 against 198 instructions, helper
  `mirror_rows`), `draw_and_advance_step_rows` (646 against 2,214, helpers `draw_step_column`, `step_column_translate`),
  `console_add_history` (53 of its 67 differing instructions are source form), `exit_setup_menu` (see 5.1).
  They are real work: postponed, counted against their modules.
- Effect on modules: `log` closes at once (7 of 7). `ioport`, `gl_window`, `io_emu`, `lockchip_emu` have nothing in scope.
  `winmain`, `media_player`, `music`, `lockchip`, `system` lose their hard blocker and become ordinary open modules.

## 2. Order of attack

Unit of cost: one **round** = read `triage.py --explain F`, write up to 6 rewrites, one `variants.py` run, read the
statuses. Rank by (chance to match) × (functions matched by the same fix) ÷ rounds, with a bonus for closing a module.

1. **Hygiene first** (section 5.1, no compiler): it changes which functions are in scope.
2. **Named fixes** *(new verdict `TRY-RECIPE`)*: the difference names its own edit. IDIOM where the original has the
   string instruction and ours a loop (15 workable functions), a wrong literal value, WIDTH. At the baseline most of these were
   `SECOND-PASS` (10% yield) only because a loop against `rep movs` changes the block count. Expected 50% *(estimate)*.
3. **Sibling groups**: one fix, two or three matches. `clear_step_code_buffer5/6/9`, `push_step_code_buffer5/6/9`,
   `big_font_printf_20px/24px`, `poll_coin1/2_switch`, `update_p1/p2_block_speed`, `sp_load_spr/sp2`,
   `check_step_codes_p1/p2`, `combo_draw/max_combo_draw`, `tm_free_all_textures/tm_free_textures_by_tag`.
4. **Module closers**: `big_font` (2 left, siblings), `vsl_scene` (2), then `vsl_model` (3), `text_util` (3).
   `Pclose` is at most 12% for any module, so module closing is a tie-breaker, not the driver: about 0.3 closed
   modules are expected per pass against 20 functions.
5. **Rest of tier A** (`TRY-MANUAL`, 35%), smallest original first: tier A matched 44% under 40 instructions, 28% for
   40 to 100, 20% for 100 to 250, 0 of 6 above.
6. **`SECOND-PASS`** (12%) only after 2 to 5 are exhausted. **`REVIEW-CALLS`** (17 functions, 0 of 18): one read-only
   review each, no build. Outcome is a classification: port bug, port-only (to the list), wrong name in
   `functions.tsv`, or a source fix that moves it to tier A.
7. **Never in this phase:** `POSTPONE` (45 functions, 52% of the bytes, 2% yield), `PARK` modules.

Report three numbers after every session, never one: functions identical and verified, modules closed, share of
in-scope original bytes matched (16.9% at the baseline; the function count, 56%, overstated progress).

## 3. Stopping rules

**Per function**

| Verdict | Budget | Continue only if |
| --- | --- | --- |
| `TRY-RECIPE`, tier A with `W` ≤ 6 | 2 rounds | — |
| Tier A, `W` 7 to 80 | 3 rounds | best `W` fell by 25% or more in the last round |
| `SECOND-PASS` | 2 rounds | the block counts became equal (it is tier A now: restart its budget once) |
| `REVIEW-CALLS` | 1 review, 0 builds | — |
| Sibling group | budget of one function + 1 round per sibling | — |

Stop at once and postpone when: a round does not lower `W`; `call_dist` or the block difference grows; only lever A
is left after one round aimed at it (README: declaration order did not move `inv_bits` / `split_whitespace_tokens`);
an ALIGN site is present (finish the other sites only inside the budget; it still cannot close).
Hard cap: 5 rounds per function per session, whatever the trend.

**Recording.** `tools/match/postponed.tsv`, one row per stop: `function, date, commit, hash of the function text,
W at start, best W, rounds, families tried, residual classes, reason, retry-when`. `triage.py` shows such a function
as `PARKED` and leaves it out of the work list until a retry condition holds: a search family that is not in
"families tried" exists for one of its residual classes; a sibling matched; its `W` changed without an edit to it
(a header or type change); its text hash changed; a toolchain finding. The best variant that did not match is kept
in the commit message or the row, so the next attempt starts from it. A second file, `attempts.tsv`
(`function, round, families, W before, W after`), is what makes the yields honest (section 5.4).

**Per module**

- Closed: rule of section 1.
- **Split** when what is left is only `PARKED`/`POSTPONE`/ALIGN: record `module: n of m in scope identical, k parked
  (names), e excluded (names)` and stop. A split module is not closed and is never reported as closed.
- **Blocked**: two failed sessions on the same blocker, or a toolchain blocker. No time until a retry condition fires.
- A module whose only blocker is an original of 250 instructions or more (`attract`, `stx`, `hud`, `bga`, `result`,
  `texture_manager`, `io_arcade`, `sgl_texture`) is split now: 0 of 8 such functions have ever matched.

## 4. Which tools were worth building

| Item | Data | Cost | Expected gain | Decision |
| --- | --- | --- | --- | --- |
| `port_only.tsv`, `postponed.tsv`, `attempts.tsv` read by `triage.py`; `TRY-RECIPE` verdict; sibling column | sections 1 to 3 | 2 h | removes blind retries; makes yields per attempt | **Build first** |
| Verification gate `IDENT+` (section 5.2) | 2 known false identicals, data never compared | 3 h | no matches; protects all 217 | **Build first** |
| `hill.py`/`hill_all.sh` for the 10 C++ modules (apply `thiscall.py` to the variant) | 30 of 170 open and 18 of 87 workable functions were skipped at the baseline | 1 h; 0 h once the port is C++ (section 6) | reach +21% | Build, or wait for section 6 |
| Type family: `char`/`short`/`int` and signedness of one local or cast per variant | WIDTH 25 functions (10 workable), COND 50 | 3 h | 3 to 5 functions *(estimate)* | **Build**; changes semantics, so each winner needs a review and the tests |
| Polarity family: swap `if`/`else` arms, early `return` against nested block | POLARITY 47 functions (13 workable), 84 instructions, 1 to 3 sites each | 4 h (brace matching, no parser) | 2 to 4 functions *(estimate)* | Build after the type family |
| Declaration-order / temporaries permutation | lever A: 21% of `W`, REG in 122 of 170, 5 functions with only A left; 2 negative results | 1 h experiment, 4 h tool | unknown | **Experiment first**: all orders of the locals of the 5 A-only functions (at most 120 variants each). Build only if 1 or more matches |
| IDIOM search | 29 functions, 456 instructions | — | — | **No tool.** One manual round does it (recipe) |
| LAYOUT search | 4,100 instructions, but 3 functions hold most | high | low | **No** |
| More CMPFORM/FLOATK rewrites | 1.6% of `W`; no open function has half its `W` there | — | — | **No.** Run the existing `hill_all.sh` unattended after each session; it costs no tokens |
| ALIGN cause | 4 functions, 40 instructions; 10 flag sets tried | 2 h time box | 1 module (`eeprom`) | One time box, then park. Not source work |

## 5. Keeping the metrics honest

1. **Symbol table hygiene (the first task).** `tools/functions.tsv` has 26 duplicated names. `exit_setup_menu` is at
   `0x00417340` and `0x00419040`; the harness therefore gives it no address, it is filed `OUT-NO-ORIGINAL` and never
   compared, and the three "wrong" calls of `setup_menu_frame` follow from it. Make names unique (evidence from
   Ghidra), make the harness fail on a duplicate, and list every game-range address that no module
   compares (79 addresses, 4,960 bytes at the baseline: static initialisers, thunks, and the uncompiled modules).
2. **`IDENT+` = what is counted.** Identical bytes, and: no `ref_mismatch`; every float/double literal equal by value
   (`update_p1/p2_block_speed`: `0.001` and `1/14400` are widened `float`s); every string literal, jump table and
   static table referenced by the function equal to the bytes at the original's address. `IDENT` without `+` is shown
   apart and does not close a module. A `ref_mismatch` is resolved by reading the targets in Ghidra, never by editing
   a name until the check passes.
3. **Regression baseline.** Commit `tools/match/baseline.tsv` (function, status). A build in which an `IDENT+`
   function is no longer identical fails. Type and header edits made for one function are the usual cause.
4. **Recalibrate per attempt.** After each session: `triage.py --calib PREVIOUS`, with yields computed over
   `attempts.tsv`. At the baseline they were over all existing functions, so "tier C 1%" and "tier B with `W` under 26: 0 of 18"
   mostly say nobody tried. Change a threshold only when the bucket has 10 or more attempts.
5. **Frozen snapshots.** Run `build.sh -o sNN` and `triage.py --out sNN`. While this plan was written another job
   rebuilt `cur` and `triage.py` reported 200 matched with 40 `NO-OBJECT`. `triage.py` should refuse an incomplete build.
6. **Behaviour.** A rewrite found by search is only accepted when the scenario tests pass (type and signedness
   rewrites are not semantics-preserving). Functions matched through a transform of the scratch copy (`thiscall.py`,
   33 methods) are counted apart until the real source has that form (section 6).

## 6. Related decision: use C++ in the port where the original does

Decision: yes, for the classes with evidence; the rest stays C. Evidence held: `this` in `ecx` for 33 non-variadic
methods in 8 classes (SglMaterial, VslFrameMatrix, VslModel, VslMesh, AnimTexture, LogObject, Han, MediaPlayer),
constructors return `this`, a vtable pointer at offset 0 in CHAN, LogObject and MediaPlayer.
Modules: `han`, `media_player`, `vsl_model`, `sgl_material`, `anim_texture`, `music`, `log`, `vsl_material`,
`vsl_scene`, `system`. Model: what `thiscall.py` does to the copy.

- Steps: one module per commit, smallest first (`log`, `anim_texture`, `vsl_material`); `extern "C"` for everything
  the C modules call; then `thiscall.py` becomes a no-op for that module and is deleted at the end.
- Acceptance per module: the matching build gives the same `IDENT+` set without `thiscall.py`; native 32-bit,
  64-bit and Switch builds; the 17 scenario tests; the data byte checks.
- Risks: parameters named `this` in `piu32.h` (34 functions); C-only constructs that C++ rejects (implicit `void *`
  conversions, designated initialisers, `enum`/`int` mixing); linkage between C and C++ modules; real `virtual`
  functions only where a vtable exists in the EXE, because the vtable layout differs between MSVC and the
  GCC/Switch ABI (deleting destructors); object size and the pinned-globals layout on 64-bit; the order of static
  constructors; the Switch build needs `-fno-exceptions -fno-rtti` and no dependency on libstdc++;
  `media_player` and `log_printf_noop` are in these modules and are port-only, so they convert but do not match.
- Open evidence question (section 7.1): the EXE may be C++ beyond these classes.

## 7. Questions open when the plan was written

1. **How far does C++ go?** The Rich header counts 32 C++ and 13 C objects for compiler build 9044, and C++ dynamic
   initialisers (`static_init_unused_*`) sit in at least 13 places of the game code range. That fits "game = C++,
   libpng = C" better than "8 classes". Recommendation: before section 6, compile every closed C module with `/TP` in
   the scratch copy; if all stay identical and open ones improve, the evidence covers the whole game.
2. **Uncompiled modules with originals** (`dsound`, `respack`, GIVEIO install: 3,700 bytes). Recommendation:
   `PLATFORM` port-only for `dsound` and GIVEIO; `respack` (`res_*`, `ovr_*`, `piu_adler32`) is plain file code and
   should be in scope unless the port's version is deliberately different.
3. **The three functions the port split into helpers** (2,500 original bytes in `play_draw`, `step_mode`).
   Recommendation: postponed, not excluded; they need the helpers inlined back.
4. **ALIGN functions** (4; blocks `eeprom`). Recommendation: one 2-hour time box, then accept `eeprom` as split.
5. **Bytes or functions as the headline number.** Recommendation: both, plus modules; 52% of the bytes are in
   functions nobody should touch yet.

## 8. The first batch of functions

Rounds are the budget. Expected from this batch: 9 to 11 matches of 24 functions *(estimate: 0.5 for named fixes,
0.34 for the rest)*, `big_font` closed, `log` closed by scope.

| # | Function(s) | Why | Rounds |
| --- | --- | --- | --- |
| 0 | `functions.tsv` duplicates; `exit_setup_menu`, `setup_menu_frame`; `port_only.tsv`; `log` | scope and false identicals; no search | 0 |
| 1 | `big_font_printf_20px`, `_24px` | siblings, `W` 7 each, same diff; closes `big_font` | 3 |
| 2 | `push_step_code_buffer5/6/9` | original is `rep movs` (a `memcpy`), ours a byte loop | 2 + 2 |
| 3 | `clear_step_code_buffer5/6/9` | original stores a dword and a byte, ours 5 bytes | 2 + 2 |
| 4 | `reset_eeprom_options` | original is `rep stos` of 0x200 dwords of -1 from `g_eeprom_image`; ours starts at `+2` | 2 |
| 5 | `spr_parse_num_line` | IDIOM 9 of `W` 16 | 2 |
| 6 | `tm_free_all_textures`, then `tm_free_textures_by_tag` | IDIOM 9 each; the second is its sibling | 2 + 1 |
| 7 | `update_p1_block_speed`, `update_p2_block_speed` | literal values known wrong (`double` 0.001, 1/14400) | 2 + 1 |
| 8 | `hangul_ks_to_johab` | `W` 1: one extra `movzx cx,cl` (type of a local) | 2 |
| 9 | `sgl_clear_material_table` | `W` 1: stores `eax` where the original stores constant 0 | 2 |
| 10 | `build_song_list_for_mode` | `W` 1: ours writes a global the original does not write there; review first | 1 + 1 |
| 11 | `draw_pad_sensor_groups` | `W` 6, all WIDTH | 2 |
| 12 | `apply_keyboard_game_input` | `W` 4, all LAYOUT (block order) | 2 |
| 13 | `poll_coin1_switch`, `poll_coin2_switch` | siblings, `W` 15 | 3 + 1 |
| 14 | `load_vsl_scene`, `draw_vsl_scene` | `W` 20 each; closes `vsl_scene` | 3 each |

`setup.c` and `sgl_texture.c` had uncommitted edits by another job when this was written: coordinate items 0 and 4.
