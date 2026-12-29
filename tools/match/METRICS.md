# Matching triage (historical): metrics and decision rules

`tools/match/triage.py` measures how each function of a `build.sh` run differs from `PIU32.EXE` and says whether
to work on it now, later, or not at all. This file defines the metrics and justifies the rules with data.

The matching work these rules steered is finished (see [README.md](README.md)). The counts, module lists and "empty
today" remarks below describe the build they were measured on, not the current source.

`cur` and `ob` are the names of two build snapshots. All numbers below are from build `cur` of 2026-12-26 21:08 (420 functions, 217 identical).
Thresholds are calibrated on one work session: build `ob` (19:52) against `cur`, in which 31 of 201
non-identical functions became identical. Reproduce with `triage.py --hist` and `triage.py --calib ob`.

## Terms

| # | Term | Meaning |
| --- | --- | --- |
| 1 | Identical, `IDENT` | The function compiles to the original's bytes, ignoring address fields |
| 2 | Tier | A, B or C: how alike the two functions are in the calls they make and in their structure |
| 3 | `W` | The number of instructions that differ |
| 4 | Lever | What would have to change to remove a difference: toolchain, register allocation, source form, meaning, or unknown |
| 5 | Verdict | The label that says whether to work on a function now, later or not at all |

## What the data says

1. **The call sequence and the basic-block count predict success. Distance does not.**

   | Group in `ob` | Identical 76 minutes later |
   | --- | --- |
   | Tier A: same call sequence, same number of basic blocks | 24 of 74 (32%) |
   | Tier B: same call sequence, other number of blocks | 6 of 55 (11%) |
   | Tier C: call sequence differs | 1 of 72 (1%) |

   Inside tier A the success rate is flat from 1 to 80 differing instructions (38%, 24%, 38%, 29%, 67% per bucket).
   No size, site count or class mix separated winners from losers inside a tier.
2. **Size sets a ceiling.** No original of 250 instructions or more was matched (0 of 8 in tiers A and B),
   and none with more than 80 (tier A, 0 of 5) or 160 (tier B, 0 of 4) differing instructions.
3. **Most of the difference is not what the rewrite search changes.** `hill.py` rewrites comparison forms,
   float suffixes and operand order. Those classes (CMPFORM, FLOATK) hold 314 of 20,187 differing instructions (1.6%).
   No open function has half of its difference there. Register naming alone (REG) is 13% and occurs in 122 of 170.
4. **The masked comparison hides real differences.** Relocated operands are masked by `modmatch.py`, `idiff.py`
   and `hill.py`. Two functions that are `IDENT` name another symbol than the original at a masked operand
   (see "Symbol check").

## Per-function metrics

Both sides are disassembled once (`objdump`, raw bytes). Jump tables after the code are cut off, trailing padding is
dropped, branch targets become `L`, relocated operands and image addresses become `ADDR`.
Alignment filler inside the function is removed first and counted apart (ALIGN, NPAD).

| Metric | Meaning |
| --- | --- |
| `insn`, `bytes` | Instructions and code bytes, ours / original (tables excluded, so bytes can be lower than `result.txt`) |
| `W` | Differing instructions: sum of the weights of all sites below. The main size measure |
| `Wfrac` | `W` / the larger instruction count |
| `sites` | Number of classified differences |
| `lever` | `W` split by what can remove the difference: `T/A/F/S/U` (next section) |
| `sim` | Share of instructions that have a counterpart anywhere, ignoring order and register names. Low = another routine |
| `blocks` | Basic blocks, ours / original (switch case labels included) |
| `calls`, `call_dist` | Called functions in order, by name; `call_dist` = insertions + deletions between the two sequences |
| `intrinsic_dist` | The same for `strlen strcpy strcmp strcat memset memcpy memcmp`, which `/O2` expands inline (source form, not in `call_dist`) |
| `ref_mismatch` | Aligned, otherwise equal instructions whose masked operand names another symbol |
| `hill` | The score `hill.py` minimises (exact instructions, `difflib` hunks). Reported for comparison only |
| `hill_w`, `hill_fit` | Instructions in classes `hill.py` can change, and their share of `W` |
| `tier` | A, B or C as in the table above |

`W` is used instead of `hill` because `difflib` on exact text mis-aligns repeated code. `insert_coin` scores 38 with
`hill` and is 12 register swaps (`ecx`/`edx`) in `W`.

Call names come from the object's relocations and, for the original, from `tools/functions.tsv`, the import table and
`piu32.h`. `malloc`/`operator_new`, `free`/`operator_delete`, `vfs_X`/`fX` and `thunk_X`/`X` count as the same callee.

## Difference classes

Instructions are aligned with register names and stack offsets masked. Every difference gets one class.
A class belongs to a lever: the thing that has to change to remove it.

| Lever | Class | Definition | Instructions | Functions |
| --- | --- | --- | --- | --- |
| **T** toolchain | ALIGN | Run of `nop` inside the function, or a `jmp` over one, on one side only | 40 | 4 |
| **A** allocation | REG | Same instruction, other register names (covers swapped operands of a commutative operation) | 2641 | 122 |
| | FRAMEOFF | Same instruction, other `esp` offset or `esp` adjustment | 407 | 62 |
| | MOVED | Short run present on both sides at different places | 1120 | 109 |
| | SAVEREG | `push`/`pop` of a register or `esp` adjustment on one side only | 83 | 42 |
| | NPAD | Compiler filler before a loop head on one side only (follows from code size) | 14 | 14 |
| **F** source form | LAYOUT | Run of 6+ instructions, or one ending in `jmp`/`ret`, present on both sides at different places | 4100 | 34 |
| | POLARITY | Conditional jump with the opposite condition (branches swapped) | 84 | 47 |
| | CMPFORM | Equivalent comparison: constant ±1 with `jl`/`jle`, operands swapped, `test`/`cmp 0`, x87 status mask | 74 | 15 |
| | IDIOM | Inline string instruction (`rep movs`, `rep stos`, `repnz scas`, `repz cmps`) on one side only | 456 | 29 |
| | FLOATK | x87 instruction on a 4-byte against an 8-byte operand (`float` against `double`) | 240 | 23 |
| | WIDTH | Same integer operation on another width (`char`/`short`/`int`, `movsx`/`movzx`) | 53 | 25 |
| **S** semantics | CALL | Run whose set of called functions differs | 6459 | 58 |
| | COND | Other condition on the same comparison (`jl`/`jle`, signed/unsigned) | 132 | 50 |
| | CONST | Same instruction, other constant or displacement | 124 | 35 |
| **U** unexplained | EXTRA | Instructions on one side only, no counterpart anywhere | 2844 | 136 |
| | OPERAND | Same mnemonic, other operand kinds (register against memory, other addressing mode) | 636 | 113 |
| | REPLACE | Different instructions on both sides, no pattern | 680 | 91 |

Totals: T 0.2%, A 21%, F 25%, S 33%, U 21%. Three functions (`judge_player_steps`, `draw_and_advance_step_rows`,
`song_select_frame`) hold 38% of all `W`, so read the function counts, not the instruction shares.

How to read a lever:

- **T**: no source edit helps. One discovery about the build setup fixes all of them at once. Park them together.
- **A**: the same code, other compiler decisions. There is no edit that maps to the difference: declaration order,
  temporaries and types have to be tried blind. Often a consequence of an F/S/U site and gone when that is fixed.
- **F**: the source says the same thing another way. Each class names its fix (swap the `if`/`else`, call
  `strcpy`, change a literal's type).
- **S**: the source says something else. This is a correctness question for the port before it is a matching one.
- **U**: needs reading. The classifier could not tell form from semantics.

## Symbol check (`ref_mismatch`)

Reported for every function, including identical ones. In `cur`, 60 functions have at least one.
In a non-identical function many are alignment artefacts or a swapped operand order. In an identical function each
one is a real disagreement between the source and the names in `functions.tsv`/`piu32.h`:

- `setup_menu_frame`: three calls name `setup_statistics_menu`, `exit_setup_menu`, `setup_clear_bookkeeping`
  where the original has `setup_clear_bookkeeping`, `setup_statistics_menu`, `exit_setup_menu`.
- `sgl_registry_file_name`: `g_sgl_registry_color_count` and `g_sgl_registry_alpha_count` are exchanged.

Float literals are compared by value: `update_p1_block_speed` uses `0.0010000000474974513` (a `float` literal
widened) where the original has the `double` `0.001`. The byte comparison cannot see this.

## Verdicts

Rules are applied in this order.

| Verdict | Rule | Count in `cur` | Matched in calibration |
| --- | --- | --- | --- |
| `MATCHED` | `IDENT` in `result.txt` | 217 | |
| `OUT-NO-ORIGINAL` | `NOADDR`: no counterpart in the original | 33 | |
| `BLOCKED-TOOLCHAIN` | Only ALIGN (and NPAD) differs | 1 | 0 of 1 |
| `OUT-DIVERGENT` | `sim` < 0.50 and `call_dist` > 0: another implementation (Win32, port I/O, lock chip, media player) | 20 | 0 of 20 |
| `REVIEW-CALLS` | Tier C, `call_dist` ≤ 2, `W` ≤ 160, original < 250 instructions | 17 | 0 of 18 |
| `SECOND-PASS` | Tier B, `W` ≤ 160, original < 250 instructions | 44 | 6 of 50 (12%) |
| `TRY-AUTO` | Tier A or B within the size limits, C module, `hill_fit` ≥ 0.5 (or `W` ≤ 6 with one such site) | 0 | 1 of 1 |
| `TRY-MANUAL` | Tier A, `W` ≤ 80, original < 250 instructions (any size when `W` ≤ 6) | 43 | 23 of 65 (35%) |
| `POSTPONE` | Everything else: too large, or calls differ by more than 2 | 45 | 1 of 46 (2%) |

What each verdict asks for:

- `TRY-MANUAL`: one analyst pass with `triage.py --explain`. Start with the F and S sites; A sites often follow.
- `TRY-AUTO`: run `hill.py`. It was empty at that build. `triage.py` also lists the functions where `hill.py` can lower `W`
  without finishing (`result_screen_frame`: 64 of 184, 22 CMPFORM sites).
- `SECOND-PASS`: the block structure differs (an inlined loop, a `switch`, an early return). Do these after tier A.
- `REVIEW-CALLS`: read the one or two differing calls against the original. Decide whether the port is wrong,
  deliberately different, or the name is wrong. Do not run a rewrite search on these.
- `POSTPONE`: skip until the module's other functions are done or a new lever appears.
- `BLOCKED-TOOLCHAIN`, `OUT-*`: not matching work.

### Thresholds

| Threshold | Value | Evidence |
| --- | --- | --- |
| Tier split | calls, then blocks | 32% / 11% / 1% matched (table at the top) |
| `T_DIVERGE_SIM` | 0.50 | 0 of 26 matched below it; lowest `sim` of a matched function was 0.55. In `cur` 25 functions are below, 17 of them below 0.25 |
| `T_NEAR_W` | 80 | Tier A: 24 of 69 matched up to 80, 0 of 5 above |
| `T_FAR_W` | 160 | Tier B: 6 of 51 matched up to 160, 0 of 4 above |
| `T_BIG_INSN` | 250 | Tiers A+B: 0 of 8 matched at 250 or more instructions, 30 of 121 below |
| `T_REVIEW_CALLS` | 2 | `call_dist` 1 to 2: 1 of 30 matched; 3 or more: 0 of 42. Two is one replaced call |
| `T_AUTO_FIT` | 0.5 | Not calibrated: no function reaches it |
| `T_MOD_LEFT` | 3 | Convention |

Yields used for the expectation columns: `TRY-AUTO`/`TRY-MANUAL` 0.34, `SECOND-PASS` 0.10, `REVIEW-CALLS` and
`POSTPONE` 0.02, everything else 0. With them the next pass over `cur` is expected to match about 20 functions.

### When to stop working on a function

- Stop when a pass does not lower `W`, or when it raises `call_dist` or the block difference. Demote it to `POSTPONE`.
- Stop when only lever A is left and `W` did not drop in two attempts.
- A function with ALIGN sites cannot become identical by source work. Fix its other sites only if cheap
  (`eeprom_write_word`: 1 EXTRA + 9 ALIGN).

## Module scope

A module is 1:1 only when every function with an original counterpart is identical.

| Module verdict | Rule | Modules in `cur` |
| --- | --- | --- |
| `CLOSED` | Nothing left | anim_texture, decode, exfile, font, stage_cfg, timer, version, vsl_material |
| `CLOSABLE` | At most 3 left, none postponed or blocked | big_font, text_util, vsl_model, vsl_scene |
| `OPEN` | More than 3 left, none postponed or blocked | han, sgl_material |
| `ONE-BLOCKER` | Exactly one postponed, blocked or divergent function | attract, bga, hud, io_arcade, keyboard, lockchip, log, music, result, sgl_texture, stx, texture_manager |
| `MIXED` | Several blockers, fewer than half of what is left | setup, song_select, sprite, stage, step_mode, system |
| `PARK` | Half or more of what is left is postponed or blocked | console, credit, highscore, name_entry, play_draw, play_judge, title_card |
| `BLOCKED` | Two or more hard blockers (divergent or toolchain), half or more of what is left | eeprom, gl_window, ioport, media_player, winmain |
| `PORT-ONLY` | No function has an original counterpart | io_emu, lockchip_emu |

Columns: `matched` (functions), `bytes%` (original code bytes matched), `easy`/`soft`/`post`/`hard`/`n/a` counts,
`W left`, `E new` (expected new matches, sum of yields), `Pclose` (product of yields: chance the module closes in
one pass), and the blockers by name. A function with ALIGN sites counts as a hard blocker of its module.

Use: finish `CLOSABLE` first. For `ONE-BLOCKER`, do the easy functions, then decide on the named blocker once.
`log` (7 of 8, blocker `log_printf_noop` is a port stub) and `attract` (12 of 13) are one decision from closed.
`PARK` and `BLOCKED` modules get no matching time until a new lever appears.

## Project scope

- Functions: 217 matched, 87 workable (43 + 44), 17 to review, 45 postponed, 21 blocked or divergent, 33 without original.
- Original code bytes in scope (110,559): 16.9% matched, 7.4% easy, 11.9% soft, 52.2% postponed, 11.7% blocked or divergent.
  Function counts overstate progress: the large gameplay functions are all open.
- Levers to look for at project level, because one finding fixes many functions:
  ALIGN (4 functions: `eeprom_select`, `eeprom_write_word`, `console_add_history`, `draw_hit_effects`);
  functions with only lever A left (`insert_coin`, `split_whitespace_tokens`, `max_combo_draw`, `combo_draw`, `bitmap_font_draw_ascii`), which point at a declaration-order or type convention.

## Limits

- **Calibration is one session of 76 minutes with 31 successes.** The analyst chose the targets, so the yields mix
  difficulty with attention. Tier C's 1% partly means nobody tried. Re-run `--calib` after each session.
- **`TRY-AUTO` has no evidence.** The two `hill.py` outputs available when this was written showed no improvement.
- **`W` is not an edit distance.** It depends on a `difflib` alignment. Large reordered functions are over-counted.
- **LAYOUT/MOVED use a 3-instruction match**, so common sequences (`push`/`push`/`call`) can pass as "moved" in
  very different functions. Trust them in tiers A and B only.
- **U is 21%.** `tm_set_wrap_mode` (`return x == k` against an `if`) and `set_coin_counter2` (byte against word
  access of one global) are form differences that land in OPERAND/REPLACE/EXTRA.
- **REG cannot tell a register swap from swapped operands** of a commutative operation.
- **COND and CONST are filed under semantics** but can be form (`unsigned` against `int`, a loop bound written
  another way).
- **Call names depend on `functions.tsv`.** A wrong or duplicate name there appears as a call difference.
  Calls through a register are `*` and compare equal to each other.
- **Data is not compared**: jump tables, byte tables, string contents and anonymous literals. Symbols are
  compared only where both sides resolve to a name.
- **Block counts** ignore which block jumps where. Two functions with equal counts can still differ in structure.
- **Not seen in this data**: differences caused by compiler flags per module, or by inlining of the game's own functions.
