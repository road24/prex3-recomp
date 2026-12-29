/* step_mode.c: chart modifiers: mirror, random, sync, double
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_mirror[7] = "mirror";  /* 0x00440140 string */
static char g_str_random[7] = "random";  /* 0x00440148 string */
static char g_str_sync[5] = "sync";  /* 0x00440150 char[5] */
static char g_str_nonstep[8] = "nonstep";  /* 0x00440158 string */
static char g_str_mode____nonstep__sync__random__m[45] = "      mode - [nonstep, sync, random, mirror]";  /* 0x00440160 string */
static char g_str__mode_step_mode[16] = "/mode step_mode";  /* 0x00440190 string */
/* used by other files too: declared in piu32.h */
int g_mode_flags;  /* 0x00ed53b8 */

/* 0x0040fa20 */
void cmd_mode(void)
{
  int cmp_result;
  
  if (g_console_argc < 2) {
    console_printf(g_empty_string);
    console_printf(g_str__mode_step_mode);
    console_printf(g_str_mode____nonstep__sync__random__m);
  }
  else {
    cmp_result = strcmpi(g_str_nonstep,g_console_argv[1]);
    if (cmp_result == 0) {
      g_mode_flags = g_mode_flags | 0x80;
    }
    cmp_result = strcmpi(g_str_sync,g_console_argv[1]);
    if (cmp_result == 0) {
      g_mode_flags = g_mode_flags | 0x1000;
      apply_mode_sync();
    }
    cmp_result = strcmpi(g_str_random,g_console_argv[1]);
    if (cmp_result == 0) {
      g_mode_flags = g_mode_flags | 0x40;
      apply_mode_random();
    }
    cmp_result = strcmpi(g_str_mirror,g_console_argv[1]);
    if (cmp_result == 0) {
      g_mode_flags = g_mode_flags | 0x20;
      apply_mode_mirror();
      return;
    }
  }
  return;
}

/* 0x0040faf0 */
void swap_bytes(byte *a,byte *b)
{
  byte tmp;
  
  tmp = *a;
  *a = *b;
  *b = tmp;
  return;
}

/* 0x0040fb10 */
/* 0x0040fb10 */
/* Every block, its sub-blocks while num_lines is not 0 (unbounded, as in the
   original), every 10-byte row. */
void clear_outer_columns_for_half_double(void)
{
  int block;
  int sub;
  int row;
  
  for (block = 0; block < 50; block++) {
    for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
      for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
        g_stx_blocks[block][sub].lines[row * 10] = 0;
        g_stx_blocks[block][sub].lines[row * 10 + 1] = 0;
        g_stx_blocks[block][sub].lines[row * 10 + 8] = 0;
        g_stx_blocks[block][sub].lines[row * 10 + 9] = 0;
      }
    }
  }
  return;
}

/* 0x0040fbc0 */
/* 0x0040fbc0 */
/* indexed, see clear_outer_columns_for_half_double */
void apply_mode_sync(void)
{
  int block;
  int sub;
  int row;
  
  if ((g_game_flags & 0xa80) == 0) {
    for (block = 0; block < 50; block++) {
      for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
        for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
          g_stx_blocks[block][sub].lines[row * 10 + 5] = g_stx_blocks[block][sub].lines[row * 10];
          g_stx_blocks[block][sub].lines[row * 10 + 6] = g_stx_blocks[block][sub].lines[row * 10 + 1];
          g_stx_blocks[block][sub].lines[row * 10 + 7] = g_stx_blocks[block][sub].lines[row * 10 + 2];
          g_stx_blocks[block][sub].lines[row * 10 + 8] = g_stx_blocks[block][sub].lines[row * 10 + 3];
          g_stx_blocks[block][sub].lines[row * 10 + 9] = g_stx_blocks[block][sub].lines[row * 10 + 4];
        }
      }
    }
  }
  return;
}

/* 0x0040fca0 */
/* 0x0040fca0 */
int get_long_note_code(int block,int sub_block,int row,int column)
{
  BYTE code;
  
  code = g_stx_blocks[block][sub_block].lines[column + row * 10];
  if (code == 10) {
    return 10;
  }
  if (code == 11) {
    return 0xb;
  }
  if (code == 12) {
    return 12;
  }
  return 1;
}

/* 0x0040fcf0 */
int count_long_notes_in_range(int block,int sub_block,int row,int first_column,int last_column)
{
  int code;
  int count;
  
  count = 0;
  for (; first_column <= last_column; first_column = first_column + 1) {
    code = get_long_note_code(block,sub_block,row,first_column);
    if (((code == 10) ||
        (code = get_long_note_code(block,sub_block,row,first_column), code == 0xb)) ||
       (code = get_long_note_code(block,sub_block,row,first_column), code == 0xc)) {
      count = count + 1;
    }
  }
  return count;
}

/* 0x0040fd60 */
/* 0x0040fd60 */
/* indexed, see clear_outer_columns_for_half_double. The original has the five
   random swaps written out. The two arguments are the same expression and the
   swap is symmetric, so their evaluation order does not change the result. */
void shuffle_columns_range(int first_column,int last_column)
{
  int block;
  int sub;
  int row;
  int column;
  int row2;
  int target;
  
  for (block = 0; block < 50; block++) {
    for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
      for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
        if (count_long_notes_in_range(block,sub,row,first_column,last_column) == 0) {
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column],
                     &g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column],
                     &g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column],
                     &g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column],
                     &g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column],
                     &g_stx_blocks[block][sub].lines[row * 10 + rand() % (last_column - first_column + 1) + first_column]);
        }
        else {
          for (column = first_column; column <= last_column; column++) {
            if ((g_stx_blocks[block][sub].lines[row * 10 + column] == 10) &&
                (count_long_notes_in_range(block,sub,row,first_column,last_column) == 1)) {
              target = rand() % (last_column - first_column + 1) + first_column;
              for (row2 = row; row2 < g_stx_blocks[block][sub].num_lines; row2++) {
                if (count_long_notes_in_range(block,sub,row2,first_column,last_column) == 0) break;
                swap_bytes(&g_stx_blocks[block][sub].lines[row2 * 10 + column],&g_stx_blocks[block][sub].lines[row2 * 10 + target]);
              }
            }
          }
        }
      }
    }
  }
  return;
}

/* 0x00410030 */
void apply_mode_random(void)
{
  if (g_select_channel != 7) {
    if (((g_game_flags & 0xa80) != 0) &&
       ((((byte)g_mode_flags & 0x40) != 0 || (((byte)g_p2_mode_flags & 0x40) != 0)))) {
      if ((g_game_flags & 0xa00) == 0) {
        shuffle_columns_range(2,7);
        return;
      }
      shuffle_columns_range(0,9);
      return;
    }
    if (((byte)g_mode_flags & 0x40) != 0) {
      shuffle_columns_range(0,4);
    }
    if (((byte)g_p2_mode_flags & 0x40) != 0) {
      shuffle_columns_range(5,9);
    }
  }
  return;
}

/* 0x004100a0 */
/* indexed, see clear_outer_columns_for_half_double */
void apply_mode_mirror(void)
{
  int block;
  int sub;
  int row;
  
  if (((g_game_flags & 0xa80) != 0) &&
     ((((byte)g_mode_flags & 0x20) != 0 || (((byte)g_p2_mode_flags & 0x20) != 0)))) {
    for (block = 0; block < 50; block++) {
      for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
        for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10],&g_stx_blocks[block][sub].lines[row * 10 + 8]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 1],&g_stx_blocks[block][sub].lines[row * 10 + 9]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 2],&g_stx_blocks[block][sub].lines[row * 10 + 7]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 3],&g_stx_blocks[block][sub].lines[row * 10 + 5]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 4],&g_stx_blocks[block][sub].lines[row * 10 + 6]);
        }
      }
    }
    return;
  }
  if (((byte)g_mode_flags & 0x20) != 0) {
    for (block = 0; block < 50; block++) {
      for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
        for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10],&g_stx_blocks[block][sub].lines[row * 10 + 3]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 1],&g_stx_blocks[block][sub].lines[row * 10 + 4]);
        }
      }
    }
  }
  if (((byte)g_p2_mode_flags & 0x20) != 0) {
    for (block = 0; block < 50; block++) {
      for (sub = 0; g_stx_blocks[block][sub].num_lines != 0; sub++) {
        for (row = 0; row < g_stx_blocks[block][sub].num_lines; row++) {
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 5],&g_stx_blocks[block][sub].lines[row * 10 + 8]);
          swap_bytes(&g_stx_blocks[block][sub].lines[row * 10 + 6],&g_stx_blocks[block][sub].lines[row * 10 + 9]);
        }
      }
    }
  }
  return;
}
