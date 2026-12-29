/* console.c: debug console and its commands
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "debug_hooks.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_delims_space_lf[3] = " \n";  /* 0x0043a840 char[3] */
static char g_str__02d___08d__c_c_c_c__02d___08d__[80] = "%02d. %08d %c%c%c%c %02d. %08d %c%c%c%c %02d. %08d %c%c%c%c %02d. %08d %c%c%c%c";  /* 0x0043a950 string */
static char g_str___H_I_G_H_S_C_O_R_E[20] = "- H I G H S C O R E";  /* 0x0043a9a0 string */
static char g_str_add[4] = "add";  /* 0x0043a9b4 char[4] */
static char g_str_Developed_by_AM2[23] = "      Developed by AM2";  /* 0x0043a9b8 string */
static char g_str__c__1999_2003_Andamiro_Entertain[39] = "  (c) 1999-2003 Andamiro Entertainment";  /* 0x0043a9d0 string */
static char g_str___PUMP_IT_UP___THE_PREMIERE_3[30] = "- PUMP IT UP - THE PREMIERE 3";  /* 0x0043a9f8 string */
static char g_str__highscore__add__n__dv__hd__d__s[67] = " /highscore (add (n, dv, hd, d) score name) - highscore management";  /* 0x0043aa18 string */
static char g_str___mode____n___h___d___hd___dv___[52] = "           - mode = -n, -h, -d, -hd, -dv, -c -> 0~5";  /* 0x0043aa5c string */
static char g_str__testmode___toggle_testmode___tr[75] = " /testmode - toggle testmode. [track] [mode] It will test all song. (loop)";  /* 0x0043aa90 string */
static char g_str__drawfps___toggle_fps_draw___inc[54] = " /drawfps - toggle fps draw. (including uptime print)";  /* 0x0043aadc string */
static char g_str__help___to_get_help[21] = " /help - to get help";  /* 0x0043ab14 string */
static char g_str__credit___Andamiro_R_D2_Team[30] = " /credit - Andamiro R&D2 Team";  /* 0x0043ab2c string */
static char g_str__history___to_get_history[27] = " /history - to get history";  /* 0x0043ab4c string */
static char g_str__autoplay___Automatic_step_push[33] = " /autoplay - Automatic step push";  /* 0x0043ab68 string */
static char g_str__play_step_mode__n___h___d___c___[69] = " /play step mode(-n, -h, -d, -c, -hd, -dv) [mp3name] - for step test";  /* 0x0043ab90 string */
static char g_str_Command_List__[15] = "Command List -";  /* 0x0043abd8 string */
static char g_str_8___s[6] = "8: %s";  /* 0x0043abe8 string */
static char g_str_7___s[6] = "7: %s";  /* 0x0043abf0 string */
static char g_str_6___s[6] = "6: %s";  /* 0x0043abf8 string */
static char g_str_5___s[6] = "5: %s";  /* 0x0043ac00 string */
static char g_str_4___s[6] = "4: %s";  /* 0x0043ac08 string */
static char g_str_3___s[6] = "3: %s";  /* 0x0043ac10 string */
static char g_str_2___s[6] = "2: %s";  /* 0x0043ac18 string */
static char g_str_1___s[6] = "1: %s";  /* 0x0043ac20 string */
static char g_str_s2[3] = "s2";  /* 0x0043ac28 char[3] */
static char g_str_s1[3] = "s1";  /* 0x0043ac2c char[3] */
static char g_str_CurState___s1____d__s2____d[28] = "CurState : s1 = %d, s2 = %d";  /* 0x0043ac30 string */
static char g_str_s2____2p_s_HighSpeed[40] = "                   s2 -> 2p's HighSpeed";  /* 0x0043ac4c char[40] */
static char g_str_Variable___s1____1p_s_HighSpeed[40] = "        Variable - s1 -> 1p's HighSpeed";  /* 0x0043ac74 char[40] */
static char g_str_Usage____set_variable_value[28] = "Usage : /set variable value";  /* 0x0043ac9c string */
static char g_str___Setting_System_Variable[26] = "- Setting System Variable";  /* 0x0043acb8 string */
static char g_str_CMD____s[10] = "CMD : %s\n";  /* 0x0043acd4 string */
static char g_str_close_bracket[2] = "]";  /* 0x0043ace0 char[2] */
static int g_console_history_count;
static char *g_console_token;  /* strtok result, stored only: console_execute_command 0x405c5f, 0x405c9d */
static int g_console_blink_frame;
static char g_console_lines[10][78];  /* console output lines, newest first: console_printf 0x405d20 moves rows 9..1 down with strncpy(,,78) (0xed0ade down to 0xed086e, step 0x4e) and vsprintf()s row 0; console_draw_line 0x405d97 indexes it by line*78 */
static char g_console_input[80];
static char g_console_history[8][80];
static int g_console_cursor;
static int g_console_history_pos;
static byte g_console_insert_mode;
static byte g_console_open;
/* used by other files too: declared in piu32.h */
byte g_draw_fps;  /* 0x00ed07f0 */
char g_empty_string[4];  /* 0x00ed080c */
int g_console_argc;  /* 0x00ed0e04 */
char g_console_argv[8][80];  /* 0x00ed0e08 */

/* 0x00405740 */
void cmd_highscore(void)
{
  int i;
  uint score;
  char name [4];
  
  if (g_console_argc >= 4) {
    i = strcmpi(g_console_argv[1],g_str_add);
    if (i == 0) {
      score = atol(g_console_argv[3]);
      strncpy(name,g_console_argv[4],4);
      insert_highscore(score,name);
    }
  }
  console_printf(g_str___H_I_G_H_S_C_O_R_E);
  for (i = 0; i < 5; i++) {
    console_printf(g_str__02d___08d__c_c_c_c__02d___08d__,
      i + 1,
      g_eeprom_image.highscore_scores[i],
      (byte)g_eeprom_image.highscore_names[i][0],
      (byte)g_eeprom_image.highscore_names[i][1],
      (byte)g_eeprom_image.highscore_names[i][2],
      (byte)g_eeprom_image.highscore_names[i][3],
      i + 6,
      g_eeprom_image.highscore_scores[i + 5],
      (byte)g_eeprom_image.highscore_names[i + 5][0],
      (byte)g_eeprom_image.highscore_names[i + 5][1],
      (byte)g_eeprom_image.highscore_names[i + 5][2],
      (byte)g_eeprom_image.highscore_names[i + 5][3],
      i + 11,
      g_eeprom_image.highscore_scores[i + 10],
      (byte)g_eeprom_image.highscore_names[i + 10][0],
      (byte)g_eeprom_image.highscore_names[i + 10][1],
      (byte)g_eeprom_image.highscore_names[i + 10][2],
      (byte)g_eeprom_image.highscore_names[i + 10][3],
      i + 16,
      g_eeprom_image.highscore_scores[i + 15],
      (byte)g_eeprom_image.highscore_names[i + 15][0],
      (byte)g_eeprom_image.highscore_names[i + 15][1],
      (byte)g_eeprom_image.highscore_names[i + 15][2],
      (byte)g_eeprom_image.highscore_names[i + 15][3]);
  }
  save_eeprom_options();
  return;
}

/* 0x00405850 */
void cmd_testmode(void)
{
  if (1 < g_console_argc) {
    g_testmode_song_index = atoi(g_console_argv[1]);
  }
  if (g_console_argc > 2) {
    g_testmode_mode_index = atoi(g_console_argv[2]);
  }
  g_testmode = g_testmode == 0;
  if ((bool)g_testmode) {
    testmode_run_next_song();
    return;
  }
  return;
}

/* 0x004058a0 */
void cmd_drawfps(void)
{
  g_draw_fps = g_draw_fps == 0;
  return;
}

/* 0x004058b0 */
void cmd_credit(void)
{
  console_printf(g_empty_string);
  console_printf(g_str___PUMP_IT_UP___THE_PREMIERE_3);
  console_printf(g_str__c__1999_2003_Andamiro_Entertain);
  console_printf(g_str_Developed_by_AM2);
  return;
}

/* 0x004058e0 */
void cmd_help(void)
{
  console_printf(g_empty_string);
  console_printf(g_str_Command_List__);
  console_printf(g_str__play_step_mode__n___h___d___c___);
  console_printf(g_str__autoplay___Automatic_step_push);
  console_printf(g_str__history___to_get_history);
  console_printf(g_str__credit___Andamiro_R_D2_Team);
  console_printf(g_str__help___to_get_help);
  console_printf(g_str__drawfps___toggle_fps_draw___inc);
  console_printf(g_str__testmode___toggle_testmode___tr);
  console_printf(g_str___mode____n___h___d___hd___dv___);
  console_printf(g_str__highscore__add__n__dv__hd__d__s);
  return;
}

/* 0x00405960 */
void cmd_autoplay(void)
{
  g_autoplay = g_autoplay == 0;
  return;
}

/* 0x00405970 */
void cmd_history(void)
{
  console_printf(g_empty_string);
  console_printf(g_str_1___s,g_console_history[0]);
  console_printf(g_str_2___s,g_console_history[1]);
  console_printf(g_str_3___s,g_console_history[2]);
  console_printf(g_str_4___s,g_console_history[3]);
  console_printf(g_str_5___s,g_console_history[4]);
  console_printf(g_str_6___s,g_console_history[5]);
  console_printf(g_str_7___s,g_console_history[6]);
  console_printf(g_str_8___s,g_console_history[7]);
  return;
}

/* 0x00405a00 */
void cmd_set(void)
{
  int result;
  
  if (g_console_argc < 2) {
    console_printf(g_empty_string);
    console_printf(g_str___Setting_System_Variable);
    console_printf(g_str_Usage____set_variable_value);
    console_printf(g_str_Variable___s1____1p_s_HighSpeed);
    console_printf(g_str_s2____2p_s_HighSpeed);
    console_printf(g_str_CurState___s1____d__s2____d,g_p1_high_speed,g_p2_high_speed);
  }
  result = strcmpi(g_str_s1,g_console_argv[1]);
  if ((result == 0) && (g_console_argc >= 3)) {
    result = atoi(g_console_argv[2]);
    if (0 < result) {
      g_p1_high_speed = atoi(g_console_argv[2]);
    }
  }
  result = strcmpi(g_str_s2,g_console_argv[1]);
  if ((result == 0) && (g_console_argc >= 3)) {
    result = atoi(g_console_argv[2]);
    if (0 < result) {
      g_p2_high_speed = atoi(g_console_argv[2]);
    }
  }
  return;
}

/* 0x00405ae0 */
void console_add_history(char *line)
{
  int i;

  for (i = 7; i >= 1; i--) {
    strncpy(g_console_history[i],g_console_history[i - 1],0x4e);
  }
  g_console_history_pos = -1;
  g_console_history_count = g_console_history_count + 1;
  if (8 < g_console_history_count) {
    g_console_history_count = 8;
  }
  strncpy(g_console_history[0],line,0x4e);
  return;
}

/* 0x00405c00 */
void console_execute_command(char *line)
{
  int i;
  
  if (*line != '\0') {
    g_console_argc = 0;
    log_printf_noop(&g_log_object,g_str_CMD____s,line);
    memset(g_console_argv,0,0x280);
    strncpy(g_console_input,line,0x4e);
    console_add_history(g_console_input);
    g_console_token = strtok(g_console_input,g_str_delims_space_lf);
    strncpy(g_console_argv[g_console_argc],g_console_token,0x4e);
    g_console_argc = g_console_argc + 1;
    for (i = 1; i < 8; i++) {
      g_console_token = strtok(NULL,g_str_delims_space_lf);
      if (g_console_token == NULL) break;
      strncpy(g_console_argv[i],g_console_token,0x4e);
      g_console_argc = g_console_argc + 1;
    }
    for (i = 0; g_console_commands[i].name != NULL; i++) {
      if (strcmpi(g_console_argv[0],g_console_commands[i].name) == 0) {
        (*g_console_commands[i].handler)();
        break;
      }
    }
    memset(g_console_input,0,0x50);
    g_console_cursor = 0;
  }
  return;
}

/* 0x00405d20 */
void console_printf(char *fmt,...)
{
  int i;
  va_list args;
  
  for (i = 9; i >= 1; i--) {
    strncpy(g_console_lines[i],g_console_lines[i - 1],0x4e);
  }
  va_start(args,fmt);
  vsprintf(g_console_lines[0],fmt,args);
  va_end(args);
  return;
}

/* 0x00405d60 */
void console_draw_line(int line)
{
  if (line >= 10) {
    line = 9;
  }
  else if (line < 0) {
    line = 0;
  }
  glColor3f(0.0,0.0,0.0);
  font_printf_8px(1,line * 0x10 + 0x13f,g_console_lines[line]);
  glColor3f(1.0,1.0,1.0);
  font_printf_8px(0,(line + 0x14) * 0x10,g_console_lines[line]);
  return;
}

/* 0x00405de0 */
void console_draw(void)
{
  int line;
  
  glColor4f(0.0,0.0,0.0,0.4);
  draw_solid_rect(0.0,304.0,640.0,480.0);
  line = 0;
  do {
    console_draw_line(line);
    line = line + 1;
  } while (line < 10);
  glColor3f(0.0,0.0,0.0);
  font_printf_8px(1,0x12f,g_str_close_bracket);
  glColor3f(1.0,1.0,1.0);
  font_printf_8px(0,0x130,g_str_close_bracket);
  font_printf_8px(0x10,0x130,g_console_input);
  if (g_console_blink_frame++ % 0x1e / 0xf != 0) {
    if (g_console_insert_mode != 0) {
      font_tga_draw_glyph(g_console_cursor * 8 + 0x10,0x130,0x5f);
      font_tga_draw_glyph(g_console_cursor * 8 + 0x10,0x131,0x5f);
      return;
    }
    font_tga_draw_glyph(g_console_cursor * 8 + 0x10,0x130,0x7f);
  }
  return;
}

/* 0x00405f10 */
void console_toggle(void)
{
  g_console_open = g_console_open == 0;
  return;
}

/* 0x00405f20 */
byte console_is_open(void)
{
  return g_console_open;
}

/* 0x00405b40 */
void console_history_newer(void)
{
  int pos;

  pos = g_console_history_pos + -1;
  g_console_cursor = 0;
  g_console_history_pos = pos;
  if (g_console_history_count < 8) {
    if (g_console_history_pos < -1) {
      g_console_history_pos = g_console_history_count + -1;
    }
  }
  else if (g_console_history_pos < -1) {
    g_console_history_pos = 7;
    goto copy;
  }
  if (g_console_history_pos == -1) {
    memset(g_console_input,0,0x50);
    return;
  }
copy:
  strncpy(g_console_input,g_console_history[g_console_history_pos],0x4e);
  return;
}

/* 0x00405bb0 */
/* older entry: the history is 8 lines of 80 bytes with the newest at index 0 (console_add_history) */
void console_history_older(void)
{
  g_console_history_pos = g_console_history_pos + 1;
  g_console_cursor = 0;
  if ((g_console_history_count < g_console_history_pos) || (8 < g_console_history_pos)) {
    g_console_history_pos = 0;
  }
  strncpy(g_console_input,g_console_history[g_console_history_pos],0x4e);
  return;
}

/* 0x00405f30 */
void console_handle_key(int ch,int scancode)
{
  int len;
  int i;
  
  len = strlen(g_console_input);
  if ((((ch >= 0x20) && (ch <= 0x7e)) && (scancode != 0x29)) && (len < 0x4f)) {
    if (g_console_insert_mode != 0) {
      for (i = len + 1; i > g_console_cursor; i--) {
        g_console_input[i] = g_console_input[i - 1];
      }
    }
    g_console_input[g_console_cursor] = (char)ch;
    g_console_cursor = g_console_cursor + 1;
    return;
  }
  switch(scancode) {
  case 0x1c:
  case 0x60:
    console_execute_command(g_console_input);
    break;
  case 0xe:
    if (g_console_cursor > 0) {
      g_console_cursor = g_console_cursor - 1;
      for (i = g_console_cursor; i < len; i++) {
        g_console_input[i] = g_console_input[i + 1];
      }
    }
    break;
  case 0x6f:
    for (i = g_console_cursor; i < len; i++) {
      g_console_input[i] = g_console_input[i + 1];
    }
    break;
  case 0x69:
    if (g_console_cursor > 0) {
      g_console_cursor = g_console_cursor - 1;
    }
    break;
  case 0x6a:
    if ((g_console_cursor < 0x50) && (g_console_cursor < len)) {
      g_console_cursor = g_console_cursor + 1;
    }
    break;
  case 0x66:
    g_console_cursor = 0;
    break;
  case 0x6b:
    g_console_cursor = len;
    break;
  case 0x67:
    console_history_older();
    break;
  case 0x6c:
    console_history_newer();
    break;
  case 0x6e:
    g_console_insert_mode = g_console_insert_mode == 0;
    break;
  }
  return;
}

/* 0x00406110 */
void console_init_insert_mode(void)
{
  g_console_insert_mode = 1;
  return;
}
