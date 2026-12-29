/* stage.c: stage start/end and the per-frame play loop
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "plat.h"
#include "lockchip_emu.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str__testmode2[11] = "/testmode2";  /* 0x0043a8d4 string */
static char g_str__h[3] = "-h";  /* 0x0043a930 char[3] */
static char g_str__play[6] = "/play";  /* 0x0043a940 string */
static char g_str__s___OK[8] = "%s...OK";  /* 0x004401a0 string */
static char g_str__s___[6] = "%s...";  /* 0x004401a8 string */
static char g_str_AUDIO__s_AUD[13] = "AUDIO\\%s.AUD";  /* 0x004401b0 string */
static char g_str_BGA__s_DAT___OK[16] = "BGA\\%s.DAT...OK";  /* 0x004401c0 string */
static char g_str_main_vsl[9] = "main.vsl";  /* 0x004401d0 string */
static char g_str_BGA__s_DAT[11] = "BGA\\%s.DAT";  /* 0x004401dc string */
static char g_str_Now_Loading__s____OK[21] = "Now Loading %s... OK";  /* 0x004401e8 string */
static char g_str__demo2[7] = "-demo2";  /* 0x00440200 string */
static char g_str__demo[6] = "-demo";  /* 0x00440208 string */
static char g_str__nm[4] = "-nm";  /* 0x00440210 char[4] */
static char g_str__hd[4] = "-hd";  /* 0x00440214 char[4] */
static char g_str__d[3] = "-d";  /* 0x00440218 char[3] */
static char g_str__dv[4] = "-dv";  /* 0x0044021c char[4] */
static char g_str__c[3] = "-c";  /* 0x00440220 char[3] */
static char g_str__n[3] = "-n";  /* 0x00440224 char[3] */
static char g_str_T_s[4] = "T%s";  /* 0x00440228 char[4] */
static char g_str__s_step_mode__n___h___d___c___hd[55] = "%s step mode(-n, -h, -d, -c, -hd, -dv, -nm) [mp3name]\n";  /* 0x0044022c string */
static char g_str__d___d__in__d_mode__Loop____d[30] = "%d [%d] in %d mode, Loop : %d";  /* 0x00440264 string */
static char g_str__testmode2__d__s[17] = "/testmode2 %d %s";  /* 0x00440284 string */
static int g_stage_media_tick;
static char g_stage_audio_name_override[64];
static CHAR g_stage_path_buffer[128];
static int g_testmode_loop_count;
static int g_media_tick_prev;
static byte g_stage_from_play_command;
static int g_stage_bg_is_vsl;
static int g_p1_target_speed;
static int g_p2_target_speed;
/* used by other files too: declared in piu32.h */
byte g_autoplay;  /* 0x00ed5094 */
PlayerState g_players[2];  /* 0x00ed50a0 */
byte g_testmode;  /* 0x00ed52a8 */
float g_stage_score_judge[8];  /* 0x00ed52ac */
int g_testmode_song_index;  /* 0x00ed52d0 */
byte g_panel_flash_frame[10];  /* 0x00ed52f0 */
int g_gauge_factor_miss_delta;  /* 0x00ed5318 */
int g_gauge_factor_max;  /* 0x00ed5344 */
int g_p2_mode_flags;  /* 0x00ed53bc */
int g_gauge_factor_min;  /* 0x00ed53c0 */
int g_testmode_mode_index;  /* 0x00ed53c4 */
int g_media_tick_delta;  /* 0x00ed53c8 */

/* 0x00410340 */
void start_stage(void)
{
  int mode;
  uint flags;
  uint total0;
  uint total1;
  int i;
#ifdef PIU_ORIGINAL
  float bpm_scale;
#else
  float10 bpm_scale;   /* the original keeps bpm / 120 on the x87 stack at full precision */
#endif
  char title_card_name [16];
  
  memset(g_stage_audio_name_override,0,0x40);
  if (g_stage_number == 0) {
    g_stage_score_judge[0] = 0.0;
    g_stage_score_judge[2] = 0.0;
    g_stage_score_judge[4] = 0.0;
    g_stage_score_judge[1] = 0.0;
    g_stage_score_judge[3] = 0.0;
    g_stage_score_judge[5] = 0.0;
  }
  light_all(0);
  music_stop();
  lockchip_stage_check();
  mode = 3;
  g_stage_from_play_command = 0;
  g_testmode = 0;
  if (g_console_argc < 3) {
    console_printf(g_empty_string);
    console_printf(g_str__s_step_mode__n___h___d___c___hd,g_console_argv);
    g_scene_state = 0;
    return;
  }
  if (strcmpi(g_console_argv[0],g_str__testmode2) == 0) {
    sprintf(title_card_name,g_str_T_s,g_console_argv[1]);
    show_title_card(title_card_name);
    g_testmode = 1;
    g_stage_number = 0;
    g_game_flags = 3;
    g_autoplay = 1;
  }
  if (strcmpi(g_console_argv[0],g_str__play) == 0) {
    sprintf(title_card_name,g_str_T_s,g_console_argv[1]);
    show_title_card(title_card_name);
    g_stage_from_play_command = 1;
    g_stage_number = 0;
    g_game_flags = 3;
  }
  if (g_console_argc >= 3) {
    if (strcmpi(g_console_argv[2],g_str__n) == 0) {
      mode = 1;
      g_game_flags |= 0x10;
    }
    else if (strcmpi(g_console_argv[2],g_str__h) == 0) {
      mode = 2;
      g_game_flags |= 0x20;
    }
    else if (strcmpi(g_console_argv[2],g_str__c) == 0) {
      mode = 4;
      g_game_flags |= 0x400;
    }
    else if (strcmpi(g_console_argv[2],g_str__dv) == 0) {
      mode = 7;
      g_game_flags |= 0x100;
    }
    else if (strcmpi(g_console_argv[2],g_str__d) == 0) {
      mode = 5;
      g_game_flags |= 0x200;
      if (((g_game_flags & 1) != 0) && ((g_game_flags & 2) != 0)) {
        g_game_flags ^= 2;
      }
    }
    else if (strcmpi(g_console_argv[2],g_str__hd) == 0) {
      mode = 6;
      g_game_flags |= 0x80;
      if (((g_game_flags & 1) != 0) && ((g_game_flags & 2) != 0)) {
        g_game_flags ^= 2;
      }
    }
    else if (strcmpi(g_console_argv[2],g_str__nm) == 0) {
      g_game_flags |= 0x800;
      if (((g_game_flags & 1) != 0) && ((g_game_flags & 2) != 0)) {
        g_game_flags ^= 2;
      }
    }
    else {
      mode = 0;
    }
  }
  else {
    mode = 0;
  }
  if (g_console_argc >= 4) {
    if (strcmpi(g_console_argv[3],g_str__demo) == 0) {
      g_game_flags = 0x100533;
    }
    if (strcmpi(g_console_argv[3],g_str__demo2) == 0) {
      g_game_flags = 0x100a81;
    }
    if ((g_console_argv[3][0] != '-') && (g_console_argv[3][0] != '\0')) {
      strncpy(g_stage_audio_name_override,g_console_argv[3],0x3c);
    }
    if ((g_game_flags & 0x100) != 0) {
      g_game_flags ^= 0x100;
    }
  }
  light_all(1);
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  draw_debug_status_line(g_str_Now_Loading__s___,g_console_argv[1]);
  if (load_step_by_name(g_console_argv[1],mode) == 0) {
    g_scene_state = 0;
    return;
  }
  draw_debug_status_line(g_str_Now_Loading__s____OK,g_console_argv[1]);
  /* bpm / 120 stays on the x87 stack while __ftol pops each product */
  bpm_scale = g_stx_blocks[0][0].header.bpm * 0.008333334f;
  if (g_eeprom_image.game_level == 0) {
    g_judge_windows[0] = (long)(-12.0f * bpm_scale);
    g_judge_windows[1] = (long)(7.0f * bpm_scale);
    g_judge_windows[2] = (long)(-17.0f * bpm_scale);
    g_judge_windows[3] = (long)(12.0f * bpm_scale);
    g_judge_windows[4] = (long)(-22.0f * bpm_scale);
    g_judge_windows[5] = (long)(17.0f * bpm_scale);
    g_judge_windows[6] = (long)(-27.0f * bpm_scale);
    g_judge_windows[7] = (long)(bpm_scale * 22.0f);
  }
  else if (g_eeprom_image.game_level == 1) {
    g_judge_windows[0] = (long)(-10.0f * bpm_scale);
    g_judge_windows[1] = (long)(5.0f * bpm_scale);
    g_judge_windows[2] = (long)(-15.0f * bpm_scale);
    g_judge_windows[3] = (long)(10.0f * bpm_scale);
    g_judge_windows[4] = (long)(-20.0f * bpm_scale);
    g_judge_windows[5] = (long)(15.0f * bpm_scale);
    g_judge_windows[6] = (long)(-25.0f * bpm_scale);
    g_judge_windows[7] = (long)(bpm_scale * 20.0f);
  }
  else {
    g_judge_windows[0] = (long)(-8.0f * bpm_scale);
    g_judge_windows[1] = (long)(3.0f * bpm_scale);
    g_judge_windows[2] = (long)(-13.0f * bpm_scale);
    g_judge_windows[3] = (long)(8.0f * bpm_scale);
    g_judge_windows[4] = (long)(-18.0f * bpm_scale);
    g_judge_windows[5] = (long)(13.0f * bpm_scale);
    g_judge_windows[6] = (long)(-23.0f * bpm_scale);
    g_judge_windows[7] = (long)(bpm_scale * 18.0f);
  }
  if ((g_game_flags & 0x80) != 0) {
    clear_outer_columns_for_half_double();
  }
  sprintf(g_stage_path_buffer,g_str_BGA__s_DAT,g_console_argv[1]);
  g_stage_bg_is_vsl = 0;
  draw_debug_status_line(g_stage_path_buffer);
  if (ex_file_open(g_stage_path_buffer) != 0) {
    g_stage_bg_is_vsl = 1;
    unload_vsl_scene();
    load_vsl_scene(g_str_main_vsl);
    ex_file_close();
  }
  else {
    g_stage_bg_is_vsl = 0;
    bga_load(&g_bga_scene,g_stage_path_buffer);
  }
  sprintf(g_stage_path_buffer,g_str_BGA__s_DAT___OK,g_console_argv[1]);
  draw_debug_status_line(g_stage_path_buffer);
  flags = g_game_flags;
  memset(g_panel_flash_frame,0,10);
  memset(g_hit_effect_frame,0,10);
  memset(g_hold_active,0,10);
  if ((flags & 0x80) != 0) {
    g_hit_effect_frame[0] = 0x18;
    g_hit_effect_frame[1] = 0x18;
    g_hit_effect_frame[8] = 0x18;
    g_hit_effect_frame[9] = 0x18;
    g_panel_flash_frame[0] = 0x18;
    g_panel_flash_frame[1] = 0x18;
    g_panel_flash_frame[8] = 0x18;
    g_panel_flash_frame[9] = 0x18;
  }
  for (i = 0; i < 0x14; i++) {
    g_row_timers[i] = g_row_timer_base_00ed5340 + 200;
  }
  /* the total score survives from one stage to the next */
  if (g_stage_number != 0) {
    total0 = g_players[0].total_score;
    total1 = g_players[1].total_score;
    memset(g_players,0,sizeof(g_players));
    g_players[0].total_score = total0;
    g_players[1].total_score = total1;
  }
  else {
    memset(g_players,0,sizeof(g_players));
  }
  if (g_select_channel == 6) {
    memset(g_players,0,sizeof(g_players));
  }
  g_players[0].mode_flags_ptr = &g_mode_flags;
  g_players[1].mode_flags_ptr = &g_p2_mode_flags;
  if ((flags & 1) != 0) {
    g_players[0].gauge = 500;
  }
  if ((flags & 2) != 0) {
    g_players[1].gauge = 500;
  }
  g_gauge_factor_miss_delta = -700;
  switch (g_eeprom_image.game_level) {
  case 0:
    g_gauge_factor_min = 200;
    g_gauge_factor_max = 1000;
    g_players[1].gauge_factor = 500;
    g_players[0].gauge_factor = 500;
    break;
  case 2:
    g_gauge_factor_min = 0;
    g_gauge_factor_max = 800;
    g_players[1].gauge_factor = 100;
    g_players[0].gauge_factor = 100;
    break;
  default:
    g_gauge_factor_min = 100;
    g_gauge_factor_max = 900;
    g_players[1].gauge_factor = 300;
    g_players[0].gauge_factor = 300;
    break;
  }
  g_stage_scene_frame = 0;
  g_scroll_row = 0;
  g_judge_row_base = 0;
  g_scroll_row_prev = 0;
  g_media_tick_delta = 0;
  g_draw_row = 0;
  g_draw_block = 0;
  g_media_tick_prev = 0;
  g_stage_media_tick = 0;
  g_lightmap_scroll_row = 0;
  g_lightmap_row_base = 0;
  g_lightmap_scroll_row_prev = 0;
  g_lightmap_row = 0;
  g_lightmap_block = 0;
  g_lightmap_prev_block = 0;
  g_block_start_offset[1] = 0.0;
  g_block_start_offset[0] = 0.0;
  g_lightmap_block_elapsed = 0.0;
  g_draw_row_position = 0.0f;
  g_lightmap_row_position = 0.0f;
  g_p2_scroll_speed = 500;
  g_p1_scroll_speed = 500;
  if ((flags & 0xa80) != 0) {
    if ((flags & 1) != 0) {
      if ((g_mode_flags & 8) != 0) {
        g_p2_high_speed = 4000;
        g_p1_high_speed = 4000;
      }
      else if ((g_mode_flags & 4) != 0) {
        g_p2_high_speed = 3000;
        g_p1_high_speed = 3000;
      }
      else if ((g_mode_flags & 2) != 0) {
        g_p2_high_speed = 2000;
        g_p1_high_speed = 2000;
      }
      else {
        g_p2_high_speed = 1000;
        g_p1_high_speed = 1000;
      }
    }
    if ((flags & 2) != 0) {
      if ((g_p2_mode_flags & 8) != 0) {
        g_p2_high_speed = 4000;
        g_p1_high_speed = 4000;
      }
      else if ((g_p2_mode_flags & 4) != 0) {
        g_p2_high_speed = 3000;
        g_p1_high_speed = 3000;
      }
      else if ((g_p2_mode_flags & 2) != 0) {
        g_p2_high_speed = 2000;
        g_p1_high_speed = 2000;
      }
      else {
        g_p1_high_speed = 1000;
        g_p2_high_speed = 1000;
      }
    }
  }
  else {
    if ((g_mode_flags & 8) != 0) {
      g_p1_high_speed = 4000;
    }
    else if ((g_mode_flags & 4) != 0) {
      g_p1_high_speed = 3000;
    }
    else {
      if ((g_mode_flags & 2) != 0) {
        g_p1_high_speed = 2000;
      }
      else {
        g_p1_high_speed = 1000;
      }
    }
    if ((g_p2_mode_flags & 8) != 0) {
      g_p2_high_speed = 4000;
    }
    else if ((g_p2_mode_flags & 4) != 0) {
      g_p2_high_speed = 3000;
    }
    else {
      if ((g_p2_mode_flags & 2) != 0) {
        g_p2_high_speed = 2000;
      }
      else {
        g_p2_high_speed = 1000;
      }
    }
  }
  if (((g_mode_flags & 0x1000) != 0) || ((g_p2_mode_flags & 0x1000) != 0)) {
    apply_mode_sync();
  }
  if (((g_mode_flags & 0x20) != 0) || ((g_p2_mode_flags & 0x20) != 0)) {
    apply_mode_mirror();
  }
  if (((g_mode_flags & 0x40) != 0) || ((g_p2_mode_flags & 0x40) != 0)) {
    apply_mode_random();
  }
  g_scene_state = 0xf;
  bga_set_color_alpha_scale(1.0,1.0);
  if (((g_game_flags & 0x100000) == 0) || (g_eeprom_image.demo_sound != 0)) {
    if (g_stage_audio_name_override[0] != '\0') {
      sprintf(g_stage_path_buffer,g_str_AUDIO__s_AUD,g_stage_audio_name_override);
    }
    else {
      sprintf(g_stage_path_buffer,g_str_AUDIO__s_AUD,g_console_argv[1]);
    }
    draw_debug_status_line(g_str__s___,g_stage_path_buffer);
    open_music_via_temp_file(g_stage_path_buffer);
    draw_debug_status_line(g_str__s___OK,g_stage_path_buffer);
  }
  if ((g_game_flags & 0x100000) == 0) {
    while ((uint)get_scene_timer_ticks() < 0x3c0) {
    }
  }
  light_all(0);
  if (((g_game_flags & 0x100000) == 0) || (g_eeprom_image.demo_sound != 0)) {
    music_play();
  }
  set_media_tick(0);
  reset_scene_timer();
  return;
}

/* 0x00410d60 */
/* WARNING: Removing unreachable block (ram,0x00410d69) */
/* WARNING: Removing unreachable block (ram,0x00410de1) */

/* Restored from the original binary (0x00410d60): the PC-hack binary this
   project analyzes replaces the self-test call with MOV EAX,1 (file offset
   0x10d60 in PIU32.dif), which left an empty function. */
#ifdef PIU_ORIGINAL
#ifdef PIU_NULLPACK
/* PIU_NULLPACK: the behaviour of the patched bin/PIU32.EXE (self-test result replaced by 1: the check never fails). */
void lockchip_stage_check(void)
{
  return;
}
#else
void lockchip_stage_check(void)
{
  if (lockchip_self_test() == 0) {
    Sleep(200);
    glClear(0x4000);
    glColor3f(1.0f,1.0f,1.0f);
    draw_screen_test_grid();
    glColor3f(1.0f,0.0f,0.0f);
    draw_text_printf(g_han,280.0f,240.0f,"Lock Error!!!");
    SwapBuffers(g_main_hdc);
    ValidateRect(g_main_hwnd,(RECT *)0x0);
    for (;;) {
    }
  }
  return;
}
#endif
#else
void lockchip_stage_check(void)
{
  if (lockchip_self_test() == 0) {
    plat_sleep_ms(200);   /* rebuild: the original: Sleep */
    lockchip_show_error_and_hang();
  }
  return;
}
#endif

/* 0x00410df0 */
void testmode_run_next_song(void)
{
  int i;
  char cmd [60];
  
  for (;;) {
    if (g_testmode_song_index > g_song_count) {
      g_testmode_song_index = 0;
      g_testmode_mode_index++;
    }
    if (g_testmode_mode_index > 5) {
      g_testmode_mode_index = 0;
      g_testmode_loop_count++;
    }
    for (i = g_song_mode_lists[g_testmode_mode_index].first_slot; i < g_song_mode_lists[g_testmode_mode_index].slot_count; i++) {
      if (g_stage_slots[i].song_number == g_song_table[g_testmode_song_index].number) goto found;
    }
    g_testmode_song_index++;
  }
found:
  switch (g_testmode_mode_index) {
  case 0:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__n);
    break;
  case 1:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__h);
    break;
  case 2:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__d);
    break;
  case 3:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__hd);
    break;
  case 4:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__dv);
    break;
  case 5:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__c);
    break;
  default:
    sprintf(cmd,g_str__testmode2__d__s,g_song_table[g_testmode_song_index].number,g_str__n);
    break;
  }
  console_printf(g_str__d___d__in__d_mode__Loop____d,g_testmode_song_index,
                 g_song_table[g_testmode_song_index].number,g_testmode_mode_index,
                 g_testmode_loop_count);
  g_testmode_song_index++;
  console_execute_command(cmd);
  return;
}

/* 0x00410f40 */
void end_stage(void)
{
  free_step_data();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  light_all(0);
  g_scene_state = 0;
  if (g_testmode != 0) {
    testmode_run_next_song();
    return;
  }
  return;
}

/* 0x00410f80 */
void update_p1_block_speed(void)
{
  int block;
  int sub;
  uint block_high_speed;
  long target_speed;
  double speed_factor;

  block = g_players[0].block_index;
  sub = g_players[0].block_sub_index;
  g_players[0].block_tempo = (double)(g_stx_blocks[block][sub].header.bpm * 60.0f * (1.0 / 14400.0));
  block_high_speed = g_stx_blocks[block][sub].header.high_speed;
  if (block_high_speed == 0) {
    target_speed = g_p1_high_speed;
  }
  else {
    speed_factor = (double)block_high_speed * 0.001;
    target_speed = (long)(speed_factor * g_p1_high_speed);
  }
  g_p1_target_speed = target_speed;
  if ((g_game_flags & 0xa80) != 0) {
    g_p2_target_speed = target_speed;
  }
  return;
}

/* 0x00411010 */
void update_p2_block_speed(void)
{
  int block;
  int sub;
  uint block_high_speed;
  long target_speed;
  double speed_factor;
  
  block = g_players[1].block_index;
  sub = g_players[1].block_sub_index;
  g_players[1].block_tempo = (double)(g_stx_blocks[block][sub].header.bpm * 60.0f * 6.944444444444444e-05);
  block_high_speed = g_stx_blocks[block][sub].header.high_speed;
  if (block_high_speed == 0) {
    target_speed = g_p2_high_speed;
  }
  else {
    speed_factor = (double)block_high_speed * 0.001;
    target_speed = (long)(speed_factor * g_p2_high_speed);
  }
  g_p2_target_speed = target_speed;
  if ((g_game_flags & 0xa80) != 0) {
    g_p1_target_speed = target_speed;
  }
  return;
}

/* 0x004110a0 */
void draw_combo_digit_quad(int digit)
{
  float s;
  float t;
  float s2;
  float t2;

  s = (float)(digit % 6) * 0.15625f;
  t = (float)(digit / 6) * 0.1875f + 0.63671875f;
  s2 = s + 0.15625f;
  t2 = t + 0.1875f;
  glBegin(7);
  glTexCoord2f(s,t);
  glVertex2i(0,0x30);
  glTexCoord2f(s,t2);
  glVertex2i(0,0);
  glTexCoord2f(s2,t2);
  glVertex2i(0x28,0);
  glTexCoord2f(s2,t);
  glVertex2i(0x28,0x30);
  glEnd();
  return;
}

/* 0x00411160 */
void draw_combo_compare_quad(int kind)
{
  float s1;
  float s2;
  
#ifndef PIU_ORIGINAL
  s1 = 0.0f;   /* the original leaves both uninitialised for a kind outside 0..2 (never passed) */
  s2 = 0.0f;
#endif
  if (kind == 0) {
    s1 = 0.625f;
    s2 = 0.78125f;
  }
  else if (kind == 1) {
    s1 = 0.78125f;
    s2 = 0.9375f;
  }
  else if (kind == 2) {
#ifdef PIU_ORIGINAL
    *(int *)&s1 = 0x3f480000;   /* the original stores the bits of 0.78125f as an int: the subtraction is not folded */
#else
    s1 = 0.78125f;
#endif
    s2 = s1 - 0.15625f;
  }
  glBegin(7);
  glTexCoord2f(s1,0.82421875f);
  glVertex2i(0,0x30);
  glTexCoord2f(s1,1.0117188f);
  glVertex2i(0,0);
  glTexCoord2f(s2,1.0117188f);
  glVertex2i(0x28,0);
  glTexCoord2f(s2,0.82421875f);
  glVertex2i(0x28,0x30);
  glEnd();
  return;
}

/* 0x00411210 */
void max_combo_draw(int combo)
{
  int i;
  
  tm_bind_texture(g_sprite_bt_mc01.frames[0].texture);
  if (combo == 1000) {
    glTranslatef(-34.0,0.0,0.0);
    draw_combo_compare_quad(0);
    return;
  }
  if (combo == 2000) {
    glTranslatef(-34.0,0.0,0.0);
    draw_combo_compare_quad(1);
    return;
  }
  if (combo == 3000) {
    glTranslatef(-34.0,0.0,0.0);
    draw_combo_compare_quad(2);
    return;
  }
  for (i = 0; i < 3; i++) {
    draw_combo_digit_quad(combo % 10);
    combo /= 10;
    glTranslatef(-34.0,0.0,0.0);
  }
  return;
}

/* 0x004112d0 */
void play_stage_frame(void)
{
  int tick;
  uint flags;   /* copy of g_game_flags, refreshed after the calls that the original reloads it after; the original
                   keeps it in EBX across autoplay_press_due_notes */
  
  if ((g_game_input & 0x10000) != 0) {
    end_stage();
    g_scene_state = 0x11;
    return;
  }
  if ((g_game_flags & 1) != 0) {
    update_p1_block_speed();
  }
  if ((g_game_flags & 2) != 0) {
    update_p2_block_speed();
  }
  g_stage_media_tick = get_media_tick();
  g_media_tick_delta = g_stage_media_tick - g_media_tick_prev;
  g_media_tick_prev = g_stage_media_tick;
  tick = g_stage_media_tick / 4;
  if (g_p1_scroll_speed != g_p1_target_speed) {
    if (g_p1_scroll_speed > g_p1_target_speed) {
      if (g_p1_scroll_speed - g_p1_target_speed < 0x32) {
        g_p1_speed_step = g_p1_target_speed - g_p1_scroll_speed;
      }
      else {
        g_p1_speed_step = -0x32;
      }
    }
    else {
      if (g_p1_target_speed - g_p1_scroll_speed < 0x32) {
        g_p1_speed_step = g_p1_target_speed - g_p1_scroll_speed;
      }
      else {
        g_p1_speed_step = 0x32;
      }
    }
    g_p1_scroll_speed += g_p1_speed_step;
  }
  if (g_p2_scroll_speed != g_p2_target_speed) {
    if (g_p2_scroll_speed > g_p2_target_speed) {
      if (g_p2_scroll_speed - g_p2_target_speed < 0x32) {
        g_p2_speed_step = g_p2_target_speed - g_p2_scroll_speed;
      }
      else {
        g_p2_speed_step = -0x32;
      }
    }
    else {
      if (g_p2_target_speed - g_p2_scroll_speed < 0x32) {
        g_p2_speed_step = g_p2_target_speed - g_p2_scroll_speed;
      }
      else {
        g_p2_speed_step = 0x32;
      }
    }
    g_p2_scroll_speed += g_p2_speed_step;
  }
  if ((((uint)g_stx_blocks[g_players[0].block_index][0].num_lines <= g_scroll_row) &&
       (g_stx_blocks[g_players[0].block_index + 1][0].num_lines == 0) && ((g_game_flags & 1) != 0)) ||
      (((uint)g_stx_blocks[g_players[1].block_index][0].num_lines <= g_scroll_row) &&
       (g_stx_blocks[g_players[1].block_index + 1][0].num_lines == 0) && ((g_game_flags & 2) != 0)) ||
      (((g_game_flags & 0x100000) == 0) && (music_poll_complete() == 1))) {
    g_stage_scene_frame = 0;
    end_stage();
    if (g_testmode != 0) {
      return;
    }
    if (((g_game_flags & 0x100000) == 0) && (g_stage_from_play_command == 0)) {
      g_scene_state = 0x18;
      return;
    }
    g_stage_from_play_command = 0;
    return;
  }
  if (((g_game_flags & 0x100000) != 0) && ((get_coin_units_or_free() != 0) || ((uint)get_media_tick() >= 0x20d0))) {
    end_stage();
    return;
  }
  if (((int)(g_eeprom_image.stage_break - 1) <= g_stage_number) && (g_eeprom_image.stage_break != 0) &&
      ((g_select_channel != 0) || (g_stage_number != 0))) {
    if ((g_game_flags & 0xa80) != 0) {
      if ((g_game_flags & 1) != 0) {
        if (g_players[0].gauge < 1) {
          music_stop();
          g_stage_scene_frame = 0;
          g_scene_state = 0x16;
          reset_scene_timer();
          return;
        }
      }
      else if (g_players[1].gauge < 1) {
        music_stop();
        g_stage_scene_frame = 0;
        g_scene_state = 0x16;
        reset_scene_timer();
        return;
      }
    }
    else if ((g_players[0].gauge < 1) && (g_players[1].gauge < 1)) {
      music_stop();
      g_stage_scene_frame = 0;
      g_scene_state = 0x16;
      reset_scene_timer();
      return;
    }
  }
  if (((g_game_flags & 1) != 0) && ((g_game_flags & 2) != 0)) {
    if ((g_players[0].miss_combo > 0x32) && (g_players[1].miss_combo > 0x32)) {
      music_stop();
      g_stage_scene_frame = 0;
      g_scene_state = 0x16;
      reset_scene_timer();
      return;
    }
  }
  else if (((g_game_flags & 1) != 0 ? g_players[0].miss_combo : g_players[1].miss_combo) > 0x32) {
    music_stop();
    g_stage_scene_frame = 0;
    g_scene_state = 0x16;
    reset_scene_timer();
    return;
  }
  if (g_stage_bg_is_vsl == 1) {
    glMatrixMode(0x1700);
    draw_vsl_scene(tick);
    glMatrixMode(0x1700);
  }
  else {
    bga_draw_frame(&g_bga_scene,tick);
  }
  flags = g_game_flags;
  if ((flags & 0xa80) != 0) {
    glPushMatrix();
    if ((g_game_flags & 1) != 0) {
      draw_gauge_bar(0);
    }
    else {
      draw_gauge_bar(1);
    }
    glPopMatrix();
    if ((g_game_flags & 0xa00) == 0) {
      sp_draw_sprite(&g_sprite_hd03,0.0f);
    }
    else {
      sp_draw_sprite(&g_sprite_w03,0.0f);
    }
    draw_zone_double();
    draw_step_rows_double();
    flags = g_game_flags;
    if (((flags & 0x100000) != 0) || (g_autoplay != 0)) {
      autoplay_press_due_notes(0);
    }
    if ((flags & 1) != 0) {
      judge_player_steps(0);
    }
    else if ((flags & 2) != 0) {
      judge_player_steps(1);
    }
  }
  else {
    if (g_select_channel == 6) {
      glPushMatrix();
      glTranslatef(320.0f - (float)(((int)g_sprite_bt_mc01.frames[0].x2 -
                                    (int)g_sprite_bt_mc01.frames[0].x1) / 2),-340.0f,0.0f);
      glTranslatef((float)(((int)g_sprite_bt_mc01.frames[0].x2 -
                           (int)g_sprite_bt_mc01.frames[0].x1) / 2),
                   (float)(((int)g_sprite_bt_mc01.frames[0].y2 -
                           (int)g_sprite_bt_mc01.frames[0].y1) / 2),0.0f);
      glColor4f(1.0f,1.0f,1.0f,0.5f);
      glScalef(1.0f,1.2f,1.0f);
      glTranslatef((float)-(((int)g_sprite_bt_mc01.frames[0].x2 -
                            (int)g_sprite_bt_mc01.frames[0].x1) / 2),
                   (float)-(((int)g_sprite_bt_mc01.frames[0].y2 -
                            (int)g_sprite_bt_mc01.frames[0].y1) / 2),0.0f);
      glColor4f(1.0f,1.0f,1.0f,1.0f);
      sp_draw_sprite(&g_sprite_bt_mc01,0.0f);
      glPopMatrix();
      glPushMatrix();
      glTranslatef(256.0f,(float)((g_beat_phase % 0x3c) / 10) + 70.0f,0.0f);
      max_combo_draw(g_players[0].max_combo);
      glPopMatrix();
      glPushMatrix();
      glTranslatef(337.0f,(float)(((0x3c - g_beat_phase) % 0x3c) / 10) + 70.0f,0.0f);
      if (g_players[0].max_combo < g_players[1].max_combo) {
        max_combo_draw(1000);
      }
      if (g_players[0].max_combo == g_players[1].max_combo) {
        max_combo_draw(2000);
      }
      if (g_players[0].max_combo > g_players[1].max_combo) {
        max_combo_draw(3000);
      }
      glPopMatrix();
      glPushMatrix();
      glTranslatef(408.0f,(float)((g_beat_phase % 0x3c) / 10) + 70.0f,0.0f);
      max_combo_draw(g_players[1].max_combo);
      glPopMatrix();
      flags = g_game_flags;
    }
    if ((flags & 1) != 0) {
      draw_gauge_bar(0);
      glPushMatrix();
      sp_draw_sprite(&g_sprite_03,0.0f);
      glPopMatrix();
      draw_zone_p1();
      draw_step_rows_p1();
      flags = g_game_flags;
    }
    if ((flags & 2) != 0) {
      draw_gauge_bar(1);
      glPushMatrix();
      glTranslatef(320.0f,0.0f,0.0f);
      sp_draw_sprite(&g_sprite_03,0.0f);
      glPopMatrix();
      draw_zone_p2();
      draw_step_rows_p2();
      flags = g_game_flags;
    }
    if (((flags & 0x100000) != 0) || (g_autoplay != 0)) {
      if ((flags & 1) != 0) {
        autoplay_press_due_notes(0);
      }
      if ((flags & 2) != 0) {
        autoplay_press_due_notes(1);
      }
    }
    if ((flags & 1) != 0) {
      judge_player_steps(0);
      flags = g_game_flags;
    }
    if ((flags & 2) != 0) {
      judge_player_steps(1);
    }
  }
  play_lightmap();
  draw_judgments_all_players();
  draw_mode_and_stage_icons();
  glColor3f(1.0f,1.0f,1.0f);
  draw_credit_display();
  if ((g_game_flags & 0xa80) != 0) {
    glPushMatrix();
    glTranslatef(160.0f,0.0f,0.0f);
    glScalef(2.0f,1.0f,1.0f);
    glTranslatef(-80.0f,0.0f,0.0f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(65.0f,376.0f,0.0f);
    draw_panel_press_flash(0);
    draw_hit_effects(0);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(312.0f,376.0f,0.0f);
    draw_panel_press_flash(5);
    draw_hit_effects(5);
    glPopMatrix();
  }
  else {
    if ((g_game_flags & 1) != 0) {
      glPushMatrix();
      glTranslatef(28.0f,376.0f,0.0f);
      draw_panel_press_flash(0);
      draw_hit_effects(0);
      glPopMatrix();
    }
    if ((g_game_flags & 2) != 0) {
      glPopMatrix();
      glPushMatrix();
      glTranslatef(348.0f,376.0f,0.0f);
      draw_panel_press_flash(5);
      draw_hit_effects(5);
      glPopMatrix();
    }
  }
  if (((g_game_input & 1) != 0) && ((g_game_flags & 0x80) == 0)) {
    g_panel_flash_frame[0] = 0;
  }
  if (((g_game_input & 8) != 0) && ((g_game_flags & 0x80) == 0)) {
    g_panel_flash_frame[1] = 0;
  }
  if ((g_game_input & 4) != 0) {
    g_panel_flash_frame[2] = 0;
  }
  if ((g_game_input & 0x10) != 0) {
    g_panel_flash_frame[3] = 0;
  }
  if ((g_game_input & 2) != 0) {
    g_panel_flash_frame[4] = 0;
  }
  if ((g_game_input & 0x100) != 0) {
    g_panel_flash_frame[5] = 0;
  }
  if ((g_game_input & 0x800) != 0) {
    g_panel_flash_frame[6] = 0;
  }
  if ((g_game_input & 0x400) != 0) {
    g_panel_flash_frame[7] = 0;
  }
  if (((g_game_input & 0x1000) != 0) && ((g_game_flags & 0x80) == 0)) {
    g_panel_flash_frame[8] = 0;
  }
  if (((g_game_input & 0x200) != 0) && ((g_game_flags & 0x80) == 0)) {
    g_panel_flash_frame[9] = 0;
  }
  if (g_key_scancode == 0x58) {
    g_players[0].perfect = 500;
    g_players[0].great = 400;
    g_players[0].good = 300;
    g_players[0].bad = 200;
    g_players[0].miss = 100;
    g_players[0].max_combo = 900;
    g_players[0].score = 0x1e240;
    g_players[0].score_judge = 1.0f;
    g_players[1].perfect = 500;
    g_players[1].great = 400;
    g_players[1].good = 300;
    g_players[1].bad = 200;
    g_players[1].miss = 100;
    g_players[1].max_combo = 900;
    g_players[1].score = 0x1e240;
    g_players[1].score_judge = 1.0f;
    g_stage_scene_frame = 0;
    g_scene_state = 0x18;
  }
  g_stage_scene_frame++;
  return;
}

/* 0x00411b90 */
/* the smaller of two values, in the compare form of the original (a >= b first) */
#define GAUGE_MIN(a,b) (((a) >= (b)) ? (b) : (a))
void draw_gauge_bar(int player)
{
  int phase;
  PlayerState *p;
#ifdef PIU_ORIGINAL
  float v;     /* the original keeps it on the x87 stack: it is never rounded to a float */
#else
  float10 v;
#endif
  int n;
  int w;
  int x;
  float u;     /* the original keeps it in the slot of the player argument */
  
#ifndef PIU_ORIGINAL
  p = &g_players[0];   /* the original leaves p uninitialised when a double mode has neither player flag set */
#endif
  phase = 0x3c - g_beat_phase;
  if ((g_game_flags & 0xa80) != 0) {
    if ((g_game_flags & 1) != 0) {
      p = &g_players[0];
    }
    if ((g_game_flags & 2) != 0) {
      p = &g_players[1];
    }
  }
  else {
    if (player == 0) {
      p = &g_players[0];
    }
    else {
      p = &g_players[1];
    }
  }
  glColor3f(1.0f,1.0f,1.0f);
  glPushMatrix();
  if ((g_game_flags & 0xa80) != 0) {
    v = (float)p->gauge * 0.001f - (1.0f - g_gauge_beat_pulse[phase]) * 0.05f;
  }
  else {
    v = (float)p->gauge * 0.001f - (1.0f - g_gauge_beat_pulse[phase]) * 0.1f;
  }
  if (v < 0.0f) {
    v = 0.0f;
  }
  else if (v > 1.0f) {
    v = 1.0f;
  }
  if ((g_game_flags & 0xa80) != 0) {
    if ((g_game_flags & 0xa00) == 0) {
      v *= 0.59f;
      n = (int)(v * 256.0f);
      u = (1.0 - (float)(0xfd - n / 6 * 6) * 0.00390625f) * 2;
      w = n / 6 * 12 + 4;
      glPushMatrix();
      glTranslatef(171.3f,441.0f,0.0f);
      glColor3f(1.0f,1.0f,1.0f);
      tm_bind_texture(g_sprite_hd03.frames[0].texture);
      glBegin(7);
      glTexCoord2f(0.0f,0.5625f);
      glVertex2i(-1,0x16);
      glTexCoord2f(0.0f,0.625f);
      glVertex2i(-1,6);
      glTexCoord2f(GAUGE_MIN(u,0.613f),0.625f);
      glVertex2i(GAUGE_MIN(w,0x9b),6);
      glTexCoord2f(GAUGE_MIN(u,0.613f),0.5625f);
      glVertex2i(GAUGE_MIN(w,0x9b),0x16);
      glEnd();
      if (w >= 0x9b) {
        glTranslatef(152.0f,0.0f,0.0f);
        glBegin(7);
        glTexCoord2f(0.0f,0.62890625f);
        glVertex2i(-1,0x16);
        glTexCoord2f(0.0f,0.6875f);
        glVertex2i(-1,6);
        glTexCoord2f(u - 0.613f,0.6875f);
        glVertex2i(w - 0x9b,6);
        glTexCoord2f(u - 0.613f,0.62890625f);
        glVertex2i(w - 0x9b,0x16);
        glEnd();
      }
      glPopMatrix();
      if ((w > 300) && ((uint)g_stage_scene_frame % 3 == 0)) {
        sp_draw_sprite(&g_sprite_hd05,0.0f);
      }
      if ((p->gauge < 0xb4) && ((g_stage_scene_frame & 1) == 0)) {
        glColor3f(1.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_hd05,0.0f);
      }
      glColor3f(1.0f,1.0f,1.0f);
    }
    else {
      n = (int)(v * 256.0f);
      u = (1.0 - (float)(0xfd - n / 6 * 6) * 0.00390625f) * 2;
      w = n / 6 * 12 + 4;
      glPushMatrix();
      glTranslatef(67.0f,438.0f,0.0f);
      glColor3f(1.0f,1.0f,1.0f);
      tm_bind_texture(g_sprite_w03.frames[0].texture);
      glBegin(7);
      glTexCoord2f(0.0f,0.71484375f);
      glVertex2i(-1,0x16);
      glTexCoord2f(0.0f,0.7734375f);
      glVertex2i(-1,6);
      glTexCoord2f(GAUGE_MIN(u,1.0f),0.7734375f);
      glVertex2i(GAUGE_MIN(w,0xff),6);
      glTexCoord2f(GAUGE_MIN(u,1.0f),0.71484375f);
      glVertex2i(GAUGE_MIN(w,0xff),0x16);
      glEnd();
      if (w >= 0xff) {
        glTranslatef(244.0f,0.0f,0.0f);
        glBegin(7);
        glTexCoord2f(0.0f,0.78125f);
        glVertex2i(-2,0x16);
        glTexCoord2f(0.0f,0.83984375f);
        glVertex2i(-2,6);
        glTexCoord2f(u - 1.0f,0.83984375f);
        glVertex2i(w - 0x100,6);
        glTexCoord2f(u - 1.0f,0.78125f);
        glVertex2i(w - 0x100,0x16);
        glEnd();
      }
      glPopMatrix();
      if ((w > 0x1fb) && ((uint)g_stage_scene_frame % 3 == 0)) {
        sp_draw_sprite(&g_sprite_w05,0.0f);
      }
      if ((p->gauge < 0xb4) && ((g_stage_scene_frame & 1) == 0)) {
        glColor3f(1.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_w05,0.0f);
      }
      glColor3f(1.0f,1.0f,1.0f);
    }
  }
  else if (player == 0) {
    n = (int)(v * -256.0f);
    x = 0xfd - n / -6 * 6;
    u = (float)x * 0.00390625f;
    glPushMatrix();
    glTranslatef(22.0f,443.0f,0.0f);
    glColor3f(1.0f,1.0f,1.0f);
    tm_bind_texture(g_sprite_04.frames[0].texture);
    glBegin(7);
    glTexCoord2f(u,0.56640625f);
    glVertex2i(x,0x16);
    glTexCoord2f(u,0.625f);
    glVertex2i(x,6);
    glTexCoord2f(1.0f,0.625f);
    glVertex2i(0x100,6);
    glTexCoord2f(1.0f,0.56640625f);
    glVertex2i(0x100,0x16);
    glEnd();
    glPopMatrix();
    if ((x < 2) && ((uint)g_stage_scene_frame % 3 == 0)) {
      sp_draw_sprite(&g_sprite_05,0.0f);
    }
    if ((p->gauge < 0xb4) && ((g_stage_scene_frame & 1) == 0)) {
      glColor3f(1.0f,0.0f,0.0f);
      sp_draw_sprite(&g_sprite_05,0.0f);
    }
    glColor3f(1.0f,1.0f,1.0f);
  }
  else if (player == 1) {
    u = (float)((int)(v * -256.0f) / 6 * 6 + 0xfd) * 0.00390625f;
    x = 2 - (int)(v * -256.0f) / 6 * 6;
    glPushMatrix();
    glTranslatef(365.0f,443.0f,0.0f);
    glColor3f(1.0f,1.0f,1.0f);
    tm_bind_texture(g_sprite_04.frames[0].texture);
    glBegin(7);
    glTexCoord2f(u,0.56640625f);
    glVertex2i(x,0x16);
    glTexCoord2f(u,0.625f);
    glVertex2i(x,6);
    glTexCoord2f(1.0f,0.625f);
    glVertex2i(-1,6);
    glTexCoord2f(1.0f,0.56640625f);
    glVertex2i(-1,0x16);
    glEnd();
    glPopMatrix();
    glPushMatrix();
    glTranslatef(320.0f,0.0f,0.0f);
    if ((x > 0xfd) && ((uint)g_stage_scene_frame % 3 == 0)) {
      sp_draw_sprite(&g_sprite_05,0.0f);
    }
    if ((p->gauge < 0xb4) && ((g_stage_scene_frame & 1) == 0)) {
      glColor3f(1.0f,0.0f,0.0f);
      sp_draw_sprite(&g_sprite_05,0.0f);
    }
    glColor3f(1.0f,1.0f,1.0f);
    glPopMatrix();
  }
  glPopMatrix();
  return;
}
