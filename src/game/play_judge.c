/* play_judge.c: step judgement and autoplay
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "debug_hooks.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
/* used by other files too: declared in piu32.h */
byte g_hit_effect_frame[10];  /* 0x00ed52e4 */

#ifdef PIU_ORIGINAL
/* debug_judge_record is a port-only hook (PIU_CALIBRATE): the original has no call there. */
#define debug_judge_record(judgment,timer_units,bpm) ((void)0)
#endif

/* 0x0040d580 */
void autoplay_press_due_notes(int player)
{
  PlayerState *ps;
  int block;
  uint row;
  BYTE *line;
  BYTE c;

  if ((g_game_flags & 0xa80) != 0) {
    if ((g_game_flags & 1) != 0) {
      ps = g_players;
    }
    else {
      ps = g_players + 1;
    }
  }
  else {
    ps = g_players + player;
  }
  for (row = g_judge_row_base; row < g_judge_row_base + 0x14; row++) {
    /* the sub-block index is not kept in a local: the original compiler output only comes out with
       the block number cached and block_sub_index read in each expression */
    block = ps->block_index;
    if (row >= (uint)g_stx_blocks[block][ps->block_sub_index].num_lines) {
      return;
    }
    if (g_row_timers[row - g_judge_row_base] <= 0) {
      if ((g_game_flags & 0xa80) != 0) {
        line = g_stx_blocks[block][ps->block_sub_index].lines + row * 10;
        if ((((line[0] == 1) || (line[0] == 10)) || (line[0] == 11)) || (line[0] == 12)) {
          g_game_input = g_game_input | 0x1;
        }
        if ((((line[1] == 1) || (line[1] == 10)) || (line[1] == 11)) || (line[1] == 12)) {
          g_game_input = g_game_input | 0x8;
        }
        if ((((line[2] == 1) || (line[2] == 10)) || (line[2] == 11)) || (line[2] == 12)) {
          g_game_input = g_game_input | 0x4;
        }
        if ((((line[3] == 1) || (line[3] == 10)) || (line[3] == 11)) || (line[3] == 12)) {
          g_game_input = g_game_input | 0x10;
        }
        if ((((line[4] == 1) || (line[4] == 10)) || (line[4] == 11)) || (line[4] == 12)) {
          g_game_input = g_game_input | 0x2;
        }
        if ((((line[5] == 1) || (line[5] == 10)) || (line[5] == 11)) || (line[5] == 12)) {
          g_game_input = g_game_input | 0x100;
        }
        if ((((line[6] == 1) || (line[6] == 10)) || (line[6] == 11)) || (line[6] == 12)) {
          g_game_input = g_game_input | 0x800;
        }
        if ((((line[7] == 1) || (line[7] == 10)) || (line[7] == 11)) || (line[7] == 12)) {
          g_game_input = g_game_input | 0x400;
        }
        if ((((line[8] == 1) || (line[8] == 10)) || (line[8] == 11)) || (line[8] == 12)) {
          g_game_input = g_game_input | 0x1000;
        }
        if ((((line[9] == 1) || (line[9] == 10)) || (line[9] == 11)) || (line[9] == 12)) {
          g_game_input = g_game_input | 0x200;
        }
      }
      else if (player == 0) {
        line = g_stx_blocks[block][ps->block_sub_index].lines + row * 10;
        if ((((line[0] == 1) || (line[0] == 10)) || (line[0] == 11)) || (line[0] == 12)) {
          g_game_input = g_game_input | 0x1;
        }
        if ((((line[1] == 1) || (line[1] == 10)) || (line[1] == 11)) || (line[1] == 12)) {
          g_game_input = g_game_input | 0x8;
        }
        if ((((line[2] == 1) || (line[2] == 10)) || (line[2] == 11)) || (line[2] == 12)) {
          g_game_input = g_game_input | 0x4;
        }
        if ((((line[3] == 1) || (line[3] == 10)) || (line[3] == 11)) || (line[3] == 12)) {
          g_game_input = g_game_input | 0x10;
        }
        if ((((line[4] == 1) || (line[4] == 10)) || (line[4] == 11)) || (line[4] == 12)) {
          g_game_input = g_game_input | 0x2;
        }
      }
      else {
        line = g_stx_blocks[block][ps->block_sub_index].lines + row * 10;
        if ((((line[5] == 1) || (line[5] == 10)) || (line[5] == 11)) || (line[5] == 12)) {
          g_game_input = g_game_input | 0x100;
        }
        if ((((line[6] == 1) || (line[6] == 10)) || (line[6] == 11)) || (line[6] == 12)) {
          g_game_input = g_game_input | 0x800;
        }
        if ((((line[7] == 1) || (line[7] == 10)) || (line[7] == 11)) || (line[7] == 12)) {
          g_game_input = g_game_input | 0x400;
        }
        if ((((line[8] == 1) || (line[8] == 10)) || (line[8] == 11)) || (line[8] == 12)) {
          g_game_input = g_game_input | 0x1000;
        }
        if ((((line[9] == 1) || (line[9] == 10)) || (line[9] == 11)) || (line[9] == 12)) {
          g_game_input = g_game_input | 0x200;
        }
      }
    }
  }
  return;
}

/* judge_player_steps repeats its array expressions at every use (the original has no cached pointers:
   the compiler's own CSE temporaries and their stack slots only come out right that way). The macros
   below are plain text shorthands for those expressions; they expand to the same tokens.
   - CUR_BLOCK: the step block the player is in; DIV_BLOCK(i): candidate i of the next division group.
   - ROW_TIMER: time distance of `row` from the judgement line; PANEL_MASK: input bit of panel `col`.
   - JUDGE_F: the score weights are float constants in the original, which evaluates the expression on
     the x87 stack. The port widens them to double so a 64-bit build rounds once, like the original. */
#define CUR_BLOCK g_stx_blocks[ps->block_index][ps->block_sub_index]
#define DIV_BLOCK(i) g_stx_blocks[ps->block_index + 1][i]
#define ROW_TIMER g_row_timers[row - g_judge_row_base]
#define PANEL_MASK g_panel_input_mask[player * 10 + col]
#ifdef PIU_ORIGINAL
#define JUDGE_F(x) x##f
#else
#define JUDGE_F(x) ((double)x##f)
#endif

/* 0x0040d820 */
void judge_player_steps(int player)
{
  PlayerState *ps;
  int col;
  uint row;
  uint mask;
  int i;
  int p;   /* double modes: side being scanned. A variable of its own: with `player` reused here the
              hoisted `player * 10` of both modes becomes one temporary and its stack slot moves. */
  int total;

  if ((g_game_flags & 0xa80) != 0) {
    if ((g_game_flags & 1) != 0) {
      ps = g_players;
    }
    else {
      ps = g_players + 1;
    }
  }
  else {
    ps = g_players + player;
  }
  ps->judgment = 0;
  if ((g_game_flags & 0xa80) != 0) {
    /* double modes: one player on all ten panels; a row is judged once every note in it is hit */
    for (p = 0; p < 2; p++) {
      for (col = 0; col < 10; col++) {
        mask = g_panel_input_mask[p * 10 + col];
        if (mask == 99) {
          continue;
        }
        if ((g_game_input_stat & mask) != 0) {
          for (row = g_judge_row_base; row < g_judge_row_base + 0x14; row++) {
            if (ROW_TIMER > g_judge_windows[0] && ROW_TIMER < g_judge_windows[1]) {
              if (row >= (uint)CUR_BLOCK.num_lines) {
                break;
              }
              if (CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] == 10 ||
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] == 11 ||
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] == 12) {
                g_game_input = g_game_input | mask;
                break;
              }
            }
          }
        }
        if ((mask & g_game_input) != 0) {
          for (row = g_judge_row_base; row < g_judge_row_base + 0x14; row++) {
            if (ROW_TIMER > g_judge_windows[0] && ROW_TIMER < g_judge_windows[1]) {
              if (row >= (uint)CUR_BLOCK.num_lines) {
                break;
              }
              if (CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] != 0) {
                debug_judge_record(1,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
                CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] += 0x80;
                if ((CUR_BLOCK.lines[row * 10 + 0] > 0x80 || CUR_BLOCK.lines[row * 10 + 0] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 1] > 0x80 || CUR_BLOCK.lines[row * 10 + 1] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 2] > 0x80 || CUR_BLOCK.lines[row * 10 + 2] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 3] > 0x80 || CUR_BLOCK.lines[row * 10 + 3] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 4] > 0x80 || CUR_BLOCK.lines[row * 10 + 4] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 5] > 0x80 || CUR_BLOCK.lines[row * 10 + 5] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 6] > 0x80 || CUR_BLOCK.lines[row * 10 + 6] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 7] > 0x80 || CUR_BLOCK.lines[row * 10 + 7] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 8] > 0x80 || CUR_BLOCK.lines[row * 10 + 8] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 9] > 0x80 || CUR_BLOCK.lines[row * 10 + 9] == 0)) {
                  for (i = 0; i < 10; i++) {
                    if (CUR_BLOCK.lines[row * 10 + i] > 0x80) {
                      g_hit_effect_frame[i] = 0;
                      if (CUR_BLOCK.lines[row * 10 + i] == 0x8a ||
                          CUR_BLOCK.lines[row * 10 + i] == 0x8b ||
                          CUR_BLOCK.lines[row * 10 + i] == 0x8c) {
                        g_hold_active[i] = 1;
                      }
                    }
                    CUR_BLOCK.lines[row * 10 + i] = 0;
                  }
                  ps->judgment = 1;
                  break;
                }
              }
            }
            else if (ROW_TIMER > g_judge_windows[2] && ROW_TIMER < g_judge_windows[3]) {
              if (CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] != 0) {
                debug_judge_record(2,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
                CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] += 0x80;
                if ((CUR_BLOCK.lines[row * 10 + 0] > 0x80 || CUR_BLOCK.lines[row * 10 + 0] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 1] > 0x80 || CUR_BLOCK.lines[row * 10 + 1] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 2] > 0x80 || CUR_BLOCK.lines[row * 10 + 2] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 3] > 0x80 || CUR_BLOCK.lines[row * 10 + 3] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 4] > 0x80 || CUR_BLOCK.lines[row * 10 + 4] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 5] > 0x80 || CUR_BLOCK.lines[row * 10 + 5] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 6] > 0x80 || CUR_BLOCK.lines[row * 10 + 6] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 7] > 0x80 || CUR_BLOCK.lines[row * 10 + 7] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 8] > 0x80 || CUR_BLOCK.lines[row * 10 + 8] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 9] > 0x80 || CUR_BLOCK.lines[row * 10 + 9] == 0)) {
                  for (i = 0; i < 10; i++) {
                    if (CUR_BLOCK.lines[row * 10 + i] > 0x80) {
                      g_hit_effect_frame[i] = 0;
                      if (CUR_BLOCK.lines[row * 10 + i] == 0x8a ||
                          CUR_BLOCK.lines[row * 10 + i] == 0x8b ||
                          CUR_BLOCK.lines[row * 10 + i] == 0x8c) {
                        g_hold_active[i] = 1;
                      }
                    }
                    CUR_BLOCK.lines[row * 10 + i] = 0;
                  }
                  ps->judgment = 2;
                  break;
                }
              }
            }
            else if (ROW_TIMER > g_judge_windows[4] && ROW_TIMER < g_judge_windows[5]) {
              if (CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] != 0) {
                debug_judge_record(3,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
                CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] += 0x80;
                if ((CUR_BLOCK.lines[row * 10 + 0] > 0x80 || CUR_BLOCK.lines[row * 10 + 0] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 1] > 0x80 || CUR_BLOCK.lines[row * 10 + 1] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 2] > 0x80 || CUR_BLOCK.lines[row * 10 + 2] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 3] > 0x80 || CUR_BLOCK.lines[row * 10 + 3] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 4] > 0x80 || CUR_BLOCK.lines[row * 10 + 4] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 5] > 0x80 || CUR_BLOCK.lines[row * 10 + 5] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 6] > 0x80 || CUR_BLOCK.lines[row * 10 + 6] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 7] > 0x80 || CUR_BLOCK.lines[row * 10 + 7] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 8] > 0x80 || CUR_BLOCK.lines[row * 10 + 8] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 9] > 0x80 || CUR_BLOCK.lines[row * 10 + 9] == 0)) {
                  for (i = 0; i < 10; i++) {
                    if (CUR_BLOCK.lines[row * 10 + i] == 0x8a ||
                        CUR_BLOCK.lines[row * 10 + i] == 0x8b ||
                        CUR_BLOCK.lines[row * 10 + i] == 0x8c) {
                      g_hit_effect_frame[i] = 0;
                      g_hold_active[i] = 1;
                      CUR_BLOCK.lines[row * 10 + i] = 0;
                    }
                  }
                  ps->judgment = 3;
                  break;
                }
              }
            }
            else if (ROW_TIMER > g_judge_windows[6] && ROW_TIMER < g_judge_windows[7]) {
              if (CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                  CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] != 0) {
                debug_judge_record(4,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
                CUR_BLOCK.lines[(p + row * 2) * 5 + g_panel_column[col]] += 0x80;
                if ((CUR_BLOCK.lines[row * 10 + 0] > 0x80 || CUR_BLOCK.lines[row * 10 + 0] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 1] > 0x80 || CUR_BLOCK.lines[row * 10 + 1] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 2] > 0x80 || CUR_BLOCK.lines[row * 10 + 2] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 3] > 0x80 || CUR_BLOCK.lines[row * 10 + 3] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 4] > 0x80 || CUR_BLOCK.lines[row * 10 + 4] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 5] > 0x80 || CUR_BLOCK.lines[row * 10 + 5] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 6] > 0x80 || CUR_BLOCK.lines[row * 10 + 6] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 7] > 0x80 || CUR_BLOCK.lines[row * 10 + 7] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 8] > 0x80 || CUR_BLOCK.lines[row * 10 + 8] == 0) &&
                    (CUR_BLOCK.lines[row * 10 + 9] > 0x80 || CUR_BLOCK.lines[row * 10 + 9] == 0)) {
                  for (i = 0; i < 10; i++) {
                    if (CUR_BLOCK.lines[row * 10 + i] == 0x8a ||
                        CUR_BLOCK.lines[row * 10 + i] == 0x8b ||
                        CUR_BLOCK.lines[row * 10 + i] == 0x8c) {
                      g_hit_effect_frame[i] = 0;
                      g_hold_active[i] = 1;
                      CUR_BLOCK.lines[row * 10 + i] = 0;
                    }
                  }
                  ps->judgment = 4;
                  break;
                }
              }
            }
            if (row >= (uint)CUR_BLOCK.num_lines) {
              break;
            }
          }
        }
      }
    }
    /* miss: a row past the bad window that still has an unhit note */
    for (row = g_judge_row_base; row < g_judge_row_base + 10; row++) {
      if (row >= (uint)CUR_BLOCK.num_lines) {
        break;
      }
      if (g_judge_windows[6] > ROW_TIMER) {
        if ((CUR_BLOCK.lines[row * 10] < 0x80 && CUR_BLOCK.lines[row * 10] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 1] < 0x80 && CUR_BLOCK.lines[row * 10 + 1] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 2] < 0x80 && CUR_BLOCK.lines[row * 10 + 2] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 3] < 0x80 && CUR_BLOCK.lines[row * 10 + 3] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 4] < 0x80 && CUR_BLOCK.lines[row * 10 + 4] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 5] < 0x80 && CUR_BLOCK.lines[row * 10 + 5] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 6] < 0x80 && CUR_BLOCK.lines[row * 10 + 6] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 7] < 0x80 && CUR_BLOCK.lines[row * 10 + 7] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 8] < 0x80 && CUR_BLOCK.lines[row * 10 + 8] != 0) ||
            (CUR_BLOCK.lines[row * 10 + 9] < 0x80 && CUR_BLOCK.lines[row * 10 + 9] != 0)) {
          if (CUR_BLOCK.lines[row * 10] < 0x80) {
            CUR_BLOCK.lines[row * 10] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 1] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 1] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 2] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 2] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 3] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 3] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 4] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 4] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 5] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 5] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 6] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 6] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 7] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 7] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 8] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 8] += 0x80;
          }
          if (CUR_BLOCK.lines[row * 10 + 9] < 0x80) {
            CUR_BLOCK.lines[row * 10 + 9] += 0x80;
          }
          ps->judgment = 5;
          break;
        }
      }
    }
  }
  else if ((g_game_flags & 0x530) != 0) {
    /* single modes: five panels per player; step codes 2 and 3 pick the next division block.
       The mask is not kept in a variable here: the original repeats the table expression. */
    for (col = 0; col < 10; col++) {
      if (PANEL_MASK == 99) {
        continue;
      }
      if ((g_game_input_stat & PANEL_MASK) != 0) {
        for (row = g_judge_row_base; row < g_judge_row_base + 0x14; row++) {
          if (ROW_TIMER <= 0.0f) {
            if (row >= (uint)CUR_BLOCK.num_lines) {
              break;
            }
            if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 10 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 11 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 12) {
              g_game_input = g_game_input | PANEL_MASK;
              break;
            }
          }
        }
      }
      if ((g_game_input & PANEL_MASK) != 0) {
        for (row = g_judge_row_base; row < g_judge_row_base + 0x14; row++) {
          if (ROW_TIMER > g_judge_windows[0] && ROW_TIMER < g_judge_windows[1]) {
            if (row >= (uint)CUR_BLOCK.num_lines) {
              break;
            }
            if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 0) {
              debug_judge_record(1,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
              if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 3) {
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 10 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 11 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 12) {
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] += 0x80;
                }
                else {
                  g_hold_active[g_panel_column[col] + player * 5] = 1;
                  g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
                }
              }
              else {
                bool perfect_on, great_on, good_on, bad_on, miss_on, step_g_on, step_w_on, step_a_on, step_b_on, step_c_on;
                int match;
                int i;

                ps->attention_flag = 0;
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 2) {
                  ps->stepg_count++;
                }
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 3) {
                  ps->stepw_count++;
                }
                ps->next_sub_index = 0;
                g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                for (i = 0; i < 10; i++) {
                  perfect_on = 1;
                  great_on = 1;
                  good_on = 1;
                  bad_on = 1;
                  miss_on = 1;
                  step_g_on = 1;
                  step_w_on = 1;
                  step_a_on = 1;
                  step_b_on = 1;
                  step_c_on = 1;
                  match = 1;
                  if (DIV_BLOCK(i).num_lines == 0) {
                    break;
                  }
                  if (DIV_BLOCK(i).header.div_perfect[0] == 0 && DIV_BLOCK(i).header.div_perfect[1] == 0) {
                    perfect_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_great[0] == 0 && DIV_BLOCK(i).header.div_great[1] == 0) {
                    great_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_good[0] == 0 && DIV_BLOCK(i).header.div_good[1] == 0) {
                    good_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_bad[0] == 0 && DIV_BLOCK(i).header.div_bad[1] == 0) {
                    bad_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_miss[0] == 0 && DIV_BLOCK(i).header.div_miss[1] == 0) {
                    miss_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_g[0] == 0 && DIV_BLOCK(i).header.div_step_g[1] == 0) {
                    step_g_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_w[0] == 0 && DIV_BLOCK(i).header.div_step_w[1] == 0) {
                    step_w_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_a[0] == 0 && DIV_BLOCK(i).header.div_step_a[1] == 0) {
                    step_a_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_b[0] == 0 && DIV_BLOCK(i).header.div_step_b[1] == 0) {
                    step_b_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_c[0] == 0 && DIV_BLOCK(i).header.div_step_c[1] == 0) {
                    step_c_on = 0;
                  }
                  if (perfect_on) {
                    if (DIV_BLOCK(i).header.div_perfect[0] > ps->dv_perfect ||
                        DIV_BLOCK(i).header.div_perfect[1] < ps->dv_perfect) {
                      match = 0;
                    }
                  }
                  if (great_on) {
                    if (DIV_BLOCK(i).header.div_great[0] > ps->dv_great ||
                        DIV_BLOCK(i).header.div_great[1] < ps->dv_great) {
                      match = 0;
                    }
                  }
                  if (good_on) {
                    if (DIV_BLOCK(i).header.div_good[0] > ps->dv_good ||
                        DIV_BLOCK(i).header.div_good[1] < ps->dv_good) {
                      match = 0;
                    }
                  }
                  if (bad_on) {
                    if (DIV_BLOCK(i).header.div_bad[0] > ps->dv_bad ||
                        DIV_BLOCK(i).header.div_bad[1] < ps->dv_bad) {
                      match = 0;
                    }
                  }
                  if (miss_on) {
                    if (DIV_BLOCK(i).header.div_miss[0] > ps->dv_miss ||
                        DIV_BLOCK(i).header.div_miss[1] < ps->dv_miss) {
                      match = 0;
                    }
                  }
                  if (step_g_on) {
                    if (DIV_BLOCK(i).header.div_step_g[0] > ps->stepg_count ||
                        DIV_BLOCK(i).header.div_step_g[1] < ps->stepg_count) {
                      match = 0;
                    }
                  }
                  if (step_w_on) {
                    if (DIV_BLOCK(i).header.div_step_w[0] > ps->stepw_count ||
                        DIV_BLOCK(i).header.div_step_w[1] < ps->stepw_count) {
                      match = 0;
                    }
                  }
                  if (step_a_on) {
                    if (DIV_BLOCK(i).header.div_step_a[0] > ps->stepa_count ||
                        DIV_BLOCK(i).header.div_step_a[1] < ps->stepa_count) {
                      match = 0;
                    }
                  }
                  if (step_b_on) {
                    if (DIV_BLOCK(i).header.div_step_b[0] > ps->stepb_count ||
                        DIV_BLOCK(i).header.div_step_b[1] < ps->stepb_count) {
                      match = 0;
                    }
                  }
                  if (step_c_on) {
                    if (DIV_BLOCK(i).header.div_step_c[0] > ps->stepc_count ||
                        DIV_BLOCK(i).header.div_step_c[1] < ps->stepc_count) {
                      match = 0;
                    }
                  }
                  if (match) {
                    ps->next_sub_index = i;
                  }
                }
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
              }
              if ((CUR_BLOCK.lines[(player + row * 2) * 5] <= 0x80 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 0 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 3 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 4)) {
                ps->pending_judgment = 1;
              }
              else {
                ps->judgment = 1;
                if (ps->pending_judgment > 1) {
                  ps->judgment = ps->pending_judgment;
                  ps->pending_judgment = 0;
                }
                if (ps->judgment == 1 || ps->judgment == 2) {
                  if (CUR_BLOCK.lines[(player + row * 2) * 5] > 0x80) {
                    g_hit_effect_frame[player * 5] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] > 0x80) {
                    g_hit_effect_frame[player * 5 + 1] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] > 0x80) {
                    g_hit_effect_frame[player * 5 + 2] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] > 0x80) {
                    g_hit_effect_frame[player * 5 + 3] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] > 0x80) {
                    g_hit_effect_frame[player * 5 + 4] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5] > 0x80) {
                    CUR_BLOCK.lines[(player + row * 2) * 5] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] > 0x80) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 1] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] > 0x80) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 2] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] > 0x80) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 3] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] > 0x80) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 4] = 0;
                  }
                }
              }
              break;
            }
          }
          else if (ROW_TIMER > g_judge_windows[2] && ROW_TIMER < g_judge_windows[3]) {
            if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 0) {
              debug_judge_record(2,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
              if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 3) {
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 10 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 11 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 12) {
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] += 0x80;
                }
                else {
                  g_hold_active[g_panel_column[col] + player * 5] = 1;
                  g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
                }
              }
              else {
                bool perfect_on, great_on, good_on, bad_on, miss_on, step_g_on, step_w_on, step_a_on, step_b_on, step_c_on;
                int match;
                int i;

                ps->attention_flag = 0;
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 2) {
                  ps->stepg_count++;
                }
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 3) {
                  ps->stepw_count++;
                }
                ps->next_sub_index = 0;
                g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                for (i = 0; i < 10; i++) {
                  perfect_on = 1;
                  great_on = 1;
                  good_on = 1;
                  bad_on = 1;
                  miss_on = 1;
                  step_g_on = 1;
                  step_w_on = 1;
                  step_a_on = 1;
                  step_b_on = 1;
                  step_c_on = 1;
                  match = 1;
                  if (DIV_BLOCK(i).num_lines == 0) {
                    break;
                  }
                  if (DIV_BLOCK(i).header.div_perfect[0] == 0 && DIV_BLOCK(i).header.div_perfect[1] == 0) {
                    perfect_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_great[0] == 0 && DIV_BLOCK(i).header.div_great[1] == 0) {
                    great_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_good[0] == 0 && DIV_BLOCK(i).header.div_good[1] == 0) {
                    good_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_bad[0] == 0 && DIV_BLOCK(i).header.div_bad[1] == 0) {
                    bad_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_miss[0] == 0 && DIV_BLOCK(i).header.div_miss[1] == 0) {
                    miss_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_g[0] == 0 && DIV_BLOCK(i).header.div_step_g[1] == 0) {
                    step_g_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_w[0] == 0 && DIV_BLOCK(i).header.div_step_w[1] == 0) {
                    step_w_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_a[0] == 0 && DIV_BLOCK(i).header.div_step_a[1] == 0) {
                    step_a_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_b[0] == 0 && DIV_BLOCK(i).header.div_step_b[1] == 0) {
                    step_b_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_c[0] == 0 && DIV_BLOCK(i).header.div_step_c[1] == 0) {
                    step_c_on = 0;
                  }
                  if (perfect_on) {
                    if (DIV_BLOCK(i).header.div_perfect[0] > ps->dv_perfect ||
                        DIV_BLOCK(i).header.div_perfect[1] < ps->dv_perfect) {
                      match = 0;
                    }
                  }
                  if (great_on) {
                    if (DIV_BLOCK(i).header.div_great[0] > ps->dv_great ||
                        DIV_BLOCK(i).header.div_great[1] < ps->dv_great) {
                      match = 0;
                    }
                  }
                  if (good_on) {
                    if (DIV_BLOCK(i).header.div_good[0] > ps->dv_good ||
                        DIV_BLOCK(i).header.div_good[1] < ps->dv_good) {
                      match = 0;
                    }
                  }
                  if (bad_on) {
                    if (DIV_BLOCK(i).header.div_bad[0] > ps->dv_bad ||
                        DIV_BLOCK(i).header.div_bad[1] < ps->dv_bad) {
                      match = 0;
                    }
                  }
                  if (miss_on) {
                    if (DIV_BLOCK(i).header.div_miss[0] > ps->dv_miss ||
                        DIV_BLOCK(i).header.div_miss[1] < ps->dv_miss) {
                      match = 0;
                    }
                  }
                  if (step_g_on) {
                    if (DIV_BLOCK(i).header.div_step_g[0] > ps->stepg_count ||
                        DIV_BLOCK(i).header.div_step_g[1] < ps->stepg_count) {
                      match = 0;
                    }
                  }
                  if (step_w_on) {
                    if (DIV_BLOCK(i).header.div_step_w[0] > ps->stepw_count ||
                        DIV_BLOCK(i).header.div_step_w[1] < ps->stepw_count) {
                      match = 0;
                    }
                  }
                  if (step_a_on) {
                    if (DIV_BLOCK(i).header.div_step_a[0] > ps->stepa_count ||
                        DIV_BLOCK(i).header.div_step_a[1] < ps->stepa_count) {
                      match = 0;
                    }
                  }
                  if (step_b_on) {
                    if (DIV_BLOCK(i).header.div_step_b[0] > ps->stepb_count ||
                        DIV_BLOCK(i).header.div_step_b[1] < ps->stepb_count) {
                      match = 0;
                    }
                  }
                  if (step_c_on) {
                    if (DIV_BLOCK(i).header.div_step_c[0] > ps->stepc_count ||
                        DIV_BLOCK(i).header.div_step_c[1] < ps->stepc_count) {
                      match = 0;
                    }
                  }
                  if (match) {
                    ps->next_sub_index = i;
                  }
                }
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
              }
              if ((CUR_BLOCK.lines[(player + row * 2) * 5] <= 0x80 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 0 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 3 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 4)) {
                ps->pending_judgment = 2;
              }
              else {
                ps->judgment = 2;
                if (ps->pending_judgment > 2) {
                  ps->judgment = ps->pending_judgment;
                  ps->pending_judgment = 0;
                }
                if (ps->judgment == 1 || ps->judgment == 2) {
                  if (CUR_BLOCK.lines[(player + row * 2) * 5] > 0x80) {
                    g_hit_effect_frame[player * 5] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] > 0x80) {
                    g_hit_effect_frame[player * 5 + 1] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] > 0x80) {
                    g_hit_effect_frame[player * 5 + 2] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] > 0x80) {
                    g_hit_effect_frame[player * 5 + 3] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] > 0x80) {
                    g_hit_effect_frame[player * 5 + 4] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5] == 0x81) {
                    CUR_BLOCK.lines[(player + row * 2) * 5] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] == 0x81) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 1] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] == 0x81) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 2] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] == 0x81) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 3] = 0;
                  }
                  if (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] == 0x81) {
                    CUR_BLOCK.lines[(player + row * 2) * 5 + 4] = 0;
                  }
                }
              }
              break;
            }
          }
          else if (ROW_TIMER > g_judge_windows[4] && ROW_TIMER < g_judge_windows[5]) {
            if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 0) {
              debug_judge_record(3,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
              if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 3) {
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 10 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 11 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 12) {
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] += 0x80;
                }
                else {
                  g_hold_active[g_panel_column[col] + player * 5] = 1;
                  g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
                }
              }
              else {
                bool perfect_on, great_on, good_on, bad_on, miss_on, step_g_on, step_w_on, step_a_on, step_b_on, step_c_on;
                int match;
                int i;

                ps->attention_flag = 0;
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 2) {
                  ps->stepg_count++;
                }
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 3) {
                  ps->stepw_count++;
                }
                ps->next_sub_index = 0;
                g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                for (i = 0; i < 10; i++) {
                  perfect_on = 1;
                  great_on = 1;
                  good_on = 1;
                  bad_on = 1;
                  miss_on = 1;
                  step_g_on = 1;
                  step_w_on = 1;
                  step_a_on = 1;
                  step_b_on = 1;
                  step_c_on = 1;
                  match = 1;
                  if (DIV_BLOCK(i).num_lines == 0) {
                    break;
                  }
                  if (DIV_BLOCK(i).header.div_perfect[0] == 0 && DIV_BLOCK(i).header.div_perfect[1] == 0) {
                    perfect_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_great[0] == 0 && DIV_BLOCK(i).header.div_great[1] == 0) {
                    great_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_good[0] == 0 && DIV_BLOCK(i).header.div_good[1] == 0) {
                    good_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_bad[0] == 0 && DIV_BLOCK(i).header.div_bad[1] == 0) {
                    bad_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_miss[0] == 0 && DIV_BLOCK(i).header.div_miss[1] == 0) {
                    miss_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_g[0] == 0 && DIV_BLOCK(i).header.div_step_g[1] == 0) {
                    step_g_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_w[0] == 0 && DIV_BLOCK(i).header.div_step_w[1] == 0) {
                    step_w_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_a[0] == 0 && DIV_BLOCK(i).header.div_step_a[1] == 0) {
                    step_a_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_b[0] == 0 && DIV_BLOCK(i).header.div_step_b[1] == 0) {
                    step_b_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_c[0] == 0 && DIV_BLOCK(i).header.div_step_c[1] == 0) {
                    step_c_on = 0;
                  }
                  if (perfect_on) {
                    if (DIV_BLOCK(i).header.div_perfect[0] > ps->dv_perfect ||
                        DIV_BLOCK(i).header.div_perfect[1] < ps->dv_perfect) {
                      match = 0;
                    }
                  }
                  if (great_on) {
                    if (DIV_BLOCK(i).header.div_great[0] > ps->dv_great ||
                        DIV_BLOCK(i).header.div_great[1] < ps->dv_great) {
                      match = 0;
                    }
                  }
                  if (good_on) {
                    if (DIV_BLOCK(i).header.div_good[0] > ps->dv_good ||
                        DIV_BLOCK(i).header.div_good[1] < ps->dv_good) {
                      match = 0;
                    }
                  }
                  if (bad_on) {
                    if (DIV_BLOCK(i).header.div_bad[0] > ps->dv_bad ||
                        DIV_BLOCK(i).header.div_bad[1] < ps->dv_bad) {
                      match = 0;
                    }
                  }
                  if (miss_on) {
                    if (DIV_BLOCK(i).header.div_miss[0] > ps->dv_miss ||
                        DIV_BLOCK(i).header.div_miss[1] < ps->dv_miss) {
                      match = 0;
                    }
                  }
                  if (step_g_on) {
                    if (DIV_BLOCK(i).header.div_step_g[0] > ps->stepg_count ||
                        DIV_BLOCK(i).header.div_step_g[1] < ps->stepg_count) {
                      match = 0;
                    }
                  }
                  if (step_w_on) {
                    if (DIV_BLOCK(i).header.div_step_w[0] > ps->stepw_count ||
                        DIV_BLOCK(i).header.div_step_w[1] < ps->stepw_count) {
                      match = 0;
                    }
                  }
                  if (step_a_on) {
                    if (DIV_BLOCK(i).header.div_step_a[0] > ps->stepa_count ||
                        DIV_BLOCK(i).header.div_step_a[1] < ps->stepa_count) {
                      match = 0;
                    }
                  }
                  if (step_b_on) {
                    if (DIV_BLOCK(i).header.div_step_b[0] > ps->stepb_count ||
                        DIV_BLOCK(i).header.div_step_b[1] < ps->stepb_count) {
                      match = 0;
                    }
                  }
                  if (step_c_on) {
                    if (DIV_BLOCK(i).header.div_step_c[0] > ps->stepc_count ||
                        DIV_BLOCK(i).header.div_step_c[1] < ps->stepc_count) {
                      match = 0;
                    }
                  }
                  if (match) {
                    ps->next_sub_index = i;
                  }
                }
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
              }
              if ((CUR_BLOCK.lines[(player + row * 2) * 5] <= 0x80 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 0 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 3 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 4)) {
                ps->pending_judgment = 3;
              }
              else {
                ps->judgment = 3;
                if (ps->pending_judgment > 3) {
                  ps->judgment = ps->pending_judgment;
                  ps->pending_judgment = 0;
                }
              }
              break;
            }
          }
          else if (ROW_TIMER > g_judge_windows[6] && ROW_TIMER < g_judge_windows[7]) {
            if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 0) {
              debug_judge_record(4,ROW_TIMER,CUR_BLOCK.header.bpm);  /* rebuild: PIU_CALIBRATE */
              if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 3) {
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 10 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 11 &&
                    CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] != 12) {
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] += 0x80;
                }
                else {
                  g_hold_active[g_panel_column[col] + player * 5] = 1;
                  g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                  CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
                }
              }
              else {
                bool perfect_on, great_on, good_on, bad_on, miss_on, step_g_on, step_w_on, step_a_on, step_b_on, step_c_on;
                int match;
                int i;

                ps->attention_flag = 0;
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 2) {
                  ps->stepg_count++;
                }
                if (CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] == 3) {
                  ps->stepw_count++;
                }
                ps->next_sub_index = 0;
                g_hit_effect_frame[g_panel_column[col] + player * 5] = 0;
                for (i = 0; i < 10; i++) {
                  perfect_on = 1;
                  great_on = 1;
                  good_on = 1;
                  bad_on = 1;
                  miss_on = 1;
                  step_g_on = 1;
                  step_w_on = 1;
                  step_a_on = 1;
                  step_b_on = 1;
                  step_c_on = 1;
                  match = 1;
                  if (DIV_BLOCK(i).num_lines == 0) {
                    break;
                  }
                  if (DIV_BLOCK(i).header.div_perfect[0] == 0 && DIV_BLOCK(i).header.div_perfect[1] == 0) {
                    perfect_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_great[0] == 0 && DIV_BLOCK(i).header.div_great[1] == 0) {
                    great_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_good[0] == 0 && DIV_BLOCK(i).header.div_good[1] == 0) {
                    good_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_bad[0] == 0 && DIV_BLOCK(i).header.div_bad[1] == 0) {
                    bad_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_miss[0] == 0 && DIV_BLOCK(i).header.div_miss[1] == 0) {
                    miss_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_g[0] == 0 && DIV_BLOCK(i).header.div_step_g[1] == 0) {
                    step_g_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_w[0] == 0 && DIV_BLOCK(i).header.div_step_w[1] == 0) {
                    step_w_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_a[0] == 0 && DIV_BLOCK(i).header.div_step_a[1] == 0) {
                    step_a_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_b[0] == 0 && DIV_BLOCK(i).header.div_step_b[1] == 0) {
                    step_b_on = 0;
                  }
                  if (DIV_BLOCK(i).header.div_step_c[0] == 0 && DIV_BLOCK(i).header.div_step_c[1] == 0) {
                    step_c_on = 0;
                  }
                  if (perfect_on) {
                    if (DIV_BLOCK(i).header.div_perfect[0] > ps->dv_perfect ||
                        DIV_BLOCK(i).header.div_perfect[1] < ps->dv_perfect) {
                      match = 0;
                    }
                  }
                  if (great_on) {
                    if (DIV_BLOCK(i).header.div_great[0] > ps->dv_great ||
                        DIV_BLOCK(i).header.div_great[1] < ps->dv_great) {
                      match = 0;
                    }
                  }
                  if (good_on) {
                    if (DIV_BLOCK(i).header.div_good[0] > ps->dv_good ||
                        DIV_BLOCK(i).header.div_good[1] < ps->dv_good) {
                      match = 0;
                    }
                  }
                  if (bad_on) {
                    if (DIV_BLOCK(i).header.div_bad[0] > ps->dv_bad ||
                        DIV_BLOCK(i).header.div_bad[1] < ps->dv_bad) {
                      match = 0;
                    }
                  }
                  if (miss_on) {
                    if (DIV_BLOCK(i).header.div_miss[0] > ps->dv_miss ||
                        DIV_BLOCK(i).header.div_miss[1] < ps->dv_miss) {
                      match = 0;
                    }
                  }
                  if (step_g_on) {
                    if (DIV_BLOCK(i).header.div_step_g[0] > ps->stepg_count ||
                        DIV_BLOCK(i).header.div_step_g[1] < ps->stepg_count) {
                      match = 0;
                    }
                  }
                  if (step_w_on) {
                    if (DIV_BLOCK(i).header.div_step_w[0] > ps->stepw_count ||
                        DIV_BLOCK(i).header.div_step_w[1] < ps->stepw_count) {
                      match = 0;
                    }
                  }
                  if (step_a_on) {
                    if (DIV_BLOCK(i).header.div_step_a[0] > ps->stepa_count ||
                        DIV_BLOCK(i).header.div_step_a[1] < ps->stepa_count) {
                      match = 0;
                    }
                  }
                  if (step_b_on) {
                    if (DIV_BLOCK(i).header.div_step_b[0] > ps->stepb_count ||
                        DIV_BLOCK(i).header.div_step_b[1] < ps->stepb_count) {
                      match = 0;
                    }
                  }
                  if (step_c_on) {
                    if (DIV_BLOCK(i).header.div_step_c[0] > ps->stepc_count ||
                        DIV_BLOCK(i).header.div_step_c[1] < ps->stepc_count) {
                      match = 0;
                    }
                  }
                  if (match) {
                    ps->next_sub_index = i;
                  }
                }
                CUR_BLOCK.lines[(player + row * 2) * 5 + g_panel_column[col]] = 0;
              }
              if ((CUR_BLOCK.lines[(player + row * 2) * 5] <= 0x80 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 0 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 2 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 3 &&
                  CUR_BLOCK.lines[(player + row * 2) * 5] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 1] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 2] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 3] != 4) ||
                  (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] <= 0x80 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 0 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 2 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 3 &&
                      CUR_BLOCK.lines[(player + row * 2) * 5 + 4] != 4)) {
                ps->pending_judgment = 4;
              }
              else {
                ps->judgment = 4;
                if (ps->pending_judgment > 4) {
                  ps->judgment = ps->pending_judgment;
                  ps->pending_judgment = 0;
                }
              }
              break;
            }
          }
          if (row >= (uint)CUR_BLOCK.num_lines) {
            break;
          }
        }
      }
    }
    /* miss: a row past the bad window that still has an unhit note of this player */
    for (row = g_judge_row_base; row < g_judge_row_base + 9; row++) {
      if (g_scroll_row == 0) {
        break;
      }
      if (row >= (uint)CUR_BLOCK.num_lines) {
        break;
      }
      if (g_judge_windows[6] > ROW_TIMER) {
        if ((CUR_BLOCK.lines[(player + row * 2) * 5] < 0x80 &&
            CUR_BLOCK.lines[(player + row * 2) * 5] == 1) ||
            CUR_BLOCK.lines[(player + row * 2) * 5] == 10 ||
            CUR_BLOCK.lines[(player + row * 2) * 5] == 11 ||
            CUR_BLOCK.lines[(player + row * 2) * 5] == 12 ||
            (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + 1] == 1) ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 1] == 10 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 1] == 11 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 1] == 12 ||
            (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + 2] == 1) ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 2] == 10 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 2] == 11 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 2] == 12 ||
            (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + 3] == 1) ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 3] == 10 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 3] == 11 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 3] == 12 ||
            (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] < 0x80 &&
                CUR_BLOCK.lines[(player + row * 2) * 5 + 4] == 1) ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 4] == 10 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 4] == 11 ||
                CUR_BLOCK.lines[(player + row * 2) * 5 + 4] == 12) {
          if (CUR_BLOCK.lines[(player + row * 2) * 5] < 0x80) {
            CUR_BLOCK.lines[(player + row * 2) * 5] += 0x80;
          }
          if (CUR_BLOCK.lines[(player + row * 2) * 5 + 1] < 0x80) {
            CUR_BLOCK.lines[(player + row * 2) * 5 + 1] += 0x80;
          }
          if (CUR_BLOCK.lines[(player + row * 2) * 5 + 2] < 0x80) {
            CUR_BLOCK.lines[(player + row * 2) * 5 + 2] += 0x80;
          }
          if (CUR_BLOCK.lines[(player + row * 2) * 5 + 3] < 0x80) {
            CUR_BLOCK.lines[(player + row * 2) * 5 + 3] += 0x80;
          }
          if (CUR_BLOCK.lines[(player + row * 2) * 5 + 4] < 0x80) {
            CUR_BLOCK.lines[(player + row * 2) * 5 + 4] += 0x80;
          }
          ps->pending_judgment = 0;
          ps->judgment = 5;
          break;
        }
      }
    }
  }
  if (ps->prev_stepg_count != ps->stepg_count) {
    ps->judgment = 6;
  }
  if (ps->prev_stepw_count != ps->stepw_count) {
    ps->judgment = 7;
  }
  ps->prev_stepw_count = ps->stepw_count;
  ps->prev_stepg_count = ps->stepg_count;
  switch (ps->judgment) {
  case 1:
    ps->perfect++;
    ps->dv_perfect++;
    ps->combo++;
    ps->miss_combo = 0;
    if (ps->combo >= 4) {
      ps->score += 1000;
    }
    ps->score += 1000;
    ps->gauge += ps->gauge_factor * 12 / 1000;
    ps->gauge_factor += 0x14;
    break;
  case 2:
    ps->great++;
    ps->dv_great++;
    ps->combo++;
    ps->miss_combo = 0;
    if (ps->combo >= 4) {
      ps->score += 1000;
    }
    ps->score += 500;
    ps->gauge += ps->gauge_factor * 10 / 1000;
    ps->gauge_factor += 0x10;
    break;
  case 3:
    ps->good++;
    ps->dv_good++;
    ps->miss_combo = 0;
    break;
  case 4:
    ps->bad++;
    ps->combo = 0;
    ps->miss_combo = 0;
    ps->dv_bad++;
    ps->gauge -= 50;
    ps->gauge_factor += g_gauge_factor_miss_delta / 2;
    break;
  case 5:
    ps->miss++;
    ps->dv_miss++;
    ps->combo = 0;
    ps->miss_combo++;
    ps->gauge = ps->gauge - ps->gauge * 500 / 2000 - 20;
    ps->gauge_factor += g_gauge_factor_miss_delta;
    break;
  }
  if (ps->combo > ps->max_combo) {
    ps->max_combo = ps->combo;
  }
  if (ps->gauge_factor < g_gauge_factor_min) {
    ps->gauge_factor = g_gauge_factor_min;
  }
  else if (ps->gauge_factor > g_gauge_factor_max) {
    ps->gauge_factor = g_gauge_factor_max;
  }
  total = ps->miss + ps->bad + ps->good + ps->great + ps->perfect;
  if (total != 0) {
    if (g_eeprom_image.event_mode == 1) {
      ps->score_judge = (ps->good * JUDGE_F(0.6) - (ps->bad * JUDGE_F(0.5) + ps->miss) + ps->great * JUDGE_F(0.9) + ps->perfect) / total;
    }
    else {
      ps->score_judge = (ps->max_combo * JUDGE_F(0.03) - ps->miss - ps->bad * JUDGE_F(0.5) + ps->good * JUDGE_F(0.6) + ps->great * JUDGE_F(0.9) + ps->perfect) / total;
    }
  }
  return;
}

#undef CUR_BLOCK
#undef DIV_BLOCK
#undef ROW_TIMER
#undef PANEL_MASK
#undef JUDGE_F
