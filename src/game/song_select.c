/* song_select.c: song select, step codes, demo play
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_8_9_TGA[8] = "8-9.TGA";  /* 0x004408e4 string */
static char g_str_4_7_TGA[8] = "4-7.TGA";  /* 0x004408ec string */
static char g_str_0_3_TGA[8] = "0-3.TGA";  /* 0x004408f4 string */
static char g_str_diffnigh_spr[13] = "diffnigh.spr";  /* 0x004408fc string */
static char g_str_difflcul_spr[13] = "difflcul.spr";  /* 0x0044090c string */
static char g_str_BGA_099_DAT[12] = "BGA\\099.DAT";  /* 0x0044091c string */
static char g_str_T_03d[6] = "T%03d";  /* 0x00440928 string */
static char g_str_run__d__n[10] = "run %d -n";  /* 0x00440930 string */
static char g_str_run__d__c[10] = "run %d -c";  /* 0x0044093c string */
static char g_str_run__d__h[10] = "run %d -h";  /* 0x00440948 string */
static char g_str_run__d__dv[11] = "run %d -dv";  /* 0x00440954 string */
static char g_str_run__d__hd[11] = "run %d -hd";  /* 0x00440960 string */
static char g_str_run__d__d[10] = "run %d -d";  /* 0x0044096c string */
static char g_str_run__d__nm[11] = "run %d -nm";  /* 0x00440978 string */
static char g_str_BGA_90_DAT[11] = "BGA\\90.DAT";  /* 0x00440984 string */
static char g_str_run__s__d[10] = "run %s %d";  /* 0x00440990 string */
static char g_str__d__n__demo[12] = "%d -n -demo";  /* 0x0044099c string */
static char g_str__d__h__demo[12] = "%d -h -demo";  /* 0x004409a8 string */
static Bga g_bga_song_select;
static int g_song_select_centre_pressed;
static char g_title_card_name[16];
static char g_demo_step_args[16];
static int g_song_select_frame_counter_00ed542c;
static int g_song_select_last_beep;
static int g_song_select_list_frame;
static byte g_step_code_buffer9[2][9];
static char g_song_select_run_command[64];
static int g_song_select_bg_frame;
static int g_song_select_digit_textures[3];
static int g_song_select_move_frame;
static byte g_step_code_buffer5[2][5];
static byte g_step_code_buffer6[2][6];
static Sprite g_difficulty_icon_sprite;
static int g_song_preview_playing;
static char g_demo_run_command[64];
static Sprite g_difficulty_icon_nightmare_sprite;
static int g_song_select_seconds_left;
static int g_song_select_highlight_panel;
static int g_demo_use_hard_list;
/* used by other files too: declared in piu32.h */
int g_song_list_count;  /* 0x00ed5418 */
StageSlot g_song_list[200];  /* 0x00ed5438 */
int g_song_list_cursor[7];  /* 0x00ed57bc */
SongModeList g_song_mode_lists[10];  /* 0x00ed5838 */
StageSlot g_stage_slots[450];  /* 0x00ed68a0 */
int g_select_channel;  /* 0x00edabbc */
int g_wheel_scroll_direction;  /* 0x00edabc4 */

/* 0x004135b0 */
void song_select_handle_late_join(void)
{
  if (get_credit_count() != 0) {
    if (((g_game_flags & 1) == 0) && ((g_game_input & 4) != 0)) {
      if ((g_select_channel == 4) || ((g_select_channel == 3 || (g_select_channel == 5)))) {
        g_prev_select_channel = 2;
        g_game_flags = g_game_flags & 0xfffff04f | 0x40;
        g_select_channel = 6;
        g_song_list_mode = channel6_list_for_stage();
        build_song_list_for_mode();
        g_song_select_list_frame = 0;
        g_song_list_cursor[g_song_list_mode] = 0;
      }
      if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
        g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
        g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
      }
      consume_credit();
      g_game_flags = g_game_flags | 1;
      if (g_eeprom_image.event_mode == 1) {
        g_game_flags = g_game_flags | 0x1000;
      }
    }
    if (((g_game_flags & 2) == 0) && ((g_game_input & 0x400) != 0)) {
      if ((g_select_channel == 4) || ((g_select_channel == 3 || (g_select_channel == 5)))) {
        g_prev_select_channel = 2;
        g_game_flags = g_game_flags & 0xfffff04f | 0x40;
        g_select_channel = 6;
        g_song_list_mode = channel6_list_for_stage();
        build_song_list_for_mode();
        g_song_select_list_frame = 0;
        g_song_list_cursor[g_song_list_mode] = 0;
      }
      if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
        g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
        g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
      }
      consume_credit();
      g_game_flags = g_game_flags | 2;
      if (g_eeprom_image.event_mode == 1) {
        g_game_flags = g_game_flags | 0x1000;
      }
    }
  }
  return;
}

/* 0x00413740 */
void draw_difficulty_icons(int x,int y,int count)
{
  int swing;
  
  glPushMatrix();
  glTranslatef((float)x - 4.0f,(float)y,0.0f);
  if (count % 2 != 0) {
    glTranslatef(-15.0f,0.0f,0.0f);
  }
  else {
    glTranslatef(-30.0f,0.0f,0.0f);
  }
  /* x counts the icons up, y counts down: odd icons go right, even ones left */
  x = 0;
  if (0 < count) {
    y = 0;
    do {
      glPushMatrix();
      if (x % 2 != 0) {
        glTranslatef(((float)x + 1.0f) * 15.0f,0.0f,0.0f);
      }
      else {
        glTranslatef((float)y * 15.0f,0.0f,0.0f);
      }
      if (g_select_channel == 5) {
        swing = g_song_select_move_frame % 0x1e;
        if (swing > 0xf) {
          swing = 0x1e - swing;
        }
        glTranslatef(22.0f,460.0f,0.0f);
        glRotatef((float)(swing * 2) - 30.0f,0.0f,0.0f,1.0f);
        glTranslatef(-22.0f,-460.0f,0.0f);
        sp_draw_sprite(&g_difficulty_icon_nightmare_sprite,(float)(g_song_select_move_frame / 6 % 2));
      }
      else {
        sp_draw_sprite(&g_difficulty_icon_sprite,0.0f);
      }
      glPopMatrix();
      x = x + 1;
      y = y + -1;
    } while (x < count);
  }
  glPopMatrix();
  return;
}

/* 0x004138c0 */
void clear_step_code_buffer9(int player)
{
  memset(g_step_code_buffer9[player],0,9);
}

/* 0x004138e0 */
void clear_step_code_buffer5(int player)
{
  memset(g_step_code_buffer5[player],0,5);
}

/* 0x00413900 */
void clear_step_code_buffer6(int player)
{
  memset(g_step_code_buffer6[player],0,6);
}

/* 0x00413920 */
void check_step_codes_p1(void)
{
  int i;
  uint old_game_flags;
  int old_mode_flags;
  
  old_game_flags = g_game_flags;
  old_mode_flags = g_mode_flags;
  /* 9-step codes */
  for (i = 0; i < 5; i++) {
    if (memcmp(g_step_code_buffer9[0],g_step_codes_9 + i * 9,9) == 0) {
      switch(i) {
      case 0:
        g_mode_flags = g_mode_flags & 0xfffffff1 ^ 0x200;
        break;
      case 1:
        g_mode_flags = g_mode_flags ^ 0x20;
        break;
      case 2:
        if (g_select_channel != 7) {
          g_mode_flags = (g_mode_flags ^ 0x40) & 0xfffffeff;
        }
        break;
      case 3:
        g_mode_flags = g_mode_flags ^ 0x400;
        break;
      case 4:
        g_mode_flags = g_mode_flags & 0xfffffdf1 ^ 0x800;
        break;
      }
      clear_step_code_buffer9(0);
      clear_step_code_buffer5(0);
      clear_step_code_buffer6(0);
      break;
    }
  }
  /* 5-step codes */
  for (i = 0; i < 2; i++) {
    if (memcmp(g_step_code_buffer5[0],g_step_codes_5 + i * 5,5) == 0) {
      switch(i) {
      case 0:
        if ((g_mode_flags & 0x200) != 0) {
          g_mode_flags = g_mode_flags & 0xfffffdf1;
        }
        else if ((g_mode_flags & 8) != 0) {
          g_mode_flags = g_mode_flags & 0xfffffdf1 ^ 0x200;
        }
        else if ((g_mode_flags & 4) != 0) {
          g_mode_flags = g_mode_flags & 0xfffffdf1 ^ 8;
        }
        else if ((g_mode_flags & 2) != 0) {
          g_mode_flags = g_mode_flags & 0xfffffdf1 ^ 4;
        }
        else {
          g_mode_flags = g_mode_flags & 0xfffffdf1 ^ 2;
        }
        break;
      case 1:
        if ((g_mode_flags & 0x10) != 0) {
          g_mode_flags = (g_mode_flags ^ 0x80) & 0xfffffeef;
        }
        else {
          g_mode_flags = (g_mode_flags ^ 0x10) & 0xfffffeff;
        }
        break;
      }
      clear_step_code_buffer9(0);
      clear_step_code_buffer5(0);
      clear_step_code_buffer6(0);
    }
  }
  /* the 6-step reset code */
  for (i = 0; i < 1; i++) {
    if (memcmp(g_step_code_buffer6[0],g_step_code_reset + i * 6,6) == 0) {
      if (i == 0) {
        g_mode_flags = 0;
        g_game_flags = g_game_flags & 0xfff;
      }
      clear_step_code_buffer9(0);
      clear_step_code_buffer5(0);
      clear_step_code_buffer6(0);
    }
  }
  if (((old_game_flags != g_game_flags) || (old_mode_flags != g_mode_flags)) &&
     (g_wave_sound_buffers[2] != (IDirectSoundBuffer *)0x0)) {
    g_wave_sound_buffers[2]->lpVtbl->Stop(g_wave_sound_buffers[2]);
    g_wave_sound_buffers[2]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[2],0);
    g_wave_sound_buffers[2]->lpVtbl->Play(g_wave_sound_buffers[2],0,0,0);
  }
  return;
}

/* 0x00413b60 */
void check_step_codes_p2(void)
{
  int i;
  uint old_game_flags;
  int old_mode_flags;
  
  old_game_flags = g_game_flags;
  old_mode_flags = g_p2_mode_flags;
  /* 9-step codes */
  for (i = 0; i < 5; i++) {
    if (memcmp(g_step_code_buffer9[1],g_step_codes_9 + i * 9,9) == 0) {
      switch(i) {
      case 0:
        g_p2_mode_flags = g_p2_mode_flags & 0xfffffff1 ^ 0x200;
        break;
      case 1:
        g_p2_mode_flags = g_p2_mode_flags ^ 0x20;
        break;
      case 2:
        if (g_select_channel != 7) {
          g_p2_mode_flags = (g_p2_mode_flags ^ 0x40) & 0xfffffeff;
        }
        break;
      case 3:
        g_p2_mode_flags = g_p2_mode_flags ^ 0x400;
        break;
      case 4:
        g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1 ^ 0x800;
        break;
      }
      clear_step_code_buffer9(1);
      clear_step_code_buffer5(1);
      clear_step_code_buffer6(1);
      break;
    }
  }
  /* 5-step codes */
  for (i = 0; i < 2; i++) {
    if (memcmp(g_step_code_buffer5[1],g_step_codes_5 + i * 5,5) == 0) {
      switch(i) {
      case 0:
        if ((g_p2_mode_flags & 0x200) != 0) {
          g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1;
        }
        else if ((g_p2_mode_flags & 8) != 0) {
          g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1 ^ 0x200;
        }
        else if ((g_p2_mode_flags & 4) != 0) {
          g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1 ^ 8;
        }
        else if ((g_p2_mode_flags & 2) != 0) {
          g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1 ^ 4;
        }
        else {
          g_p2_mode_flags = g_p2_mode_flags & 0xfffffdf1 ^ 2;
        }
        break;
      case 1:
        if ((g_p2_mode_flags & 0x10) != 0) {
          g_p2_mode_flags = (g_p2_mode_flags ^ 0x80) & 0xfffffeef;
        }
        else {
          g_p2_mode_flags = (g_p2_mode_flags ^ 0x10) & 0xfffffeff;
        }
        break;
      }
      clear_step_code_buffer9(1);
      clear_step_code_buffer5(1);
      clear_step_code_buffer6(1);
    }
  }
  /* the 6-step reset code */
  for (i = 0; i < 1; i++) {
    if (memcmp(g_step_code_buffer6[1],g_step_code_reset + i * 6,6) == 0) {
      if (i == 0) {
        g_p2_mode_flags = 0;
        g_game_flags = g_game_flags & 0xfff;
      }
      clear_step_code_buffer9(1);
      clear_step_code_buffer5(1);
      clear_step_code_buffer6(1);
    }
  }
  if (((old_game_flags != g_game_flags) || (old_mode_flags != g_p2_mode_flags)) &&
     (g_wave_sound_buffers[2] != (IDirectSoundBuffer *)0x0)) {
    g_wave_sound_buffers[2]->lpVtbl->Stop(g_wave_sound_buffers[2]);
    g_wave_sound_buffers[2]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[2],0);
    g_wave_sound_buffers[2]->lpVtbl->Play(g_wave_sound_buffers[2],0,0,0);
  }
  return;
}

/* 0x00413d60 */
void push_step_code_buffer9(int player,byte code)
{
  int i;

  /* shifts the history one byte towards the front. The original is this byte loop (rep movsb) over 9 bytes: one more
     than the row needs, read from past the row and overwritten by the store below, so the port stops one earlier. */
#ifdef PIU_ORIGINAL
  for (i = 0; i < 9; i++) {
#else
  for (i = 0; i < 8; i++) {
#endif
    g_step_code_buffer9[player][i] = g_step_code_buffer9[player][i + 1];
  }
  g_step_code_buffer9[player][8] = code;
}

/* 0x00413d90 */
void push_step_code_buffer5(int player,byte code)
{
  int i;

  /* shifts the history one byte towards the front. The original is this byte loop (rep movsb) over 5 bytes: one more
     than the row needs, read from past the row and overwritten by the store below, so the port stops one earlier. */
#ifdef PIU_ORIGINAL
  for (i = 0; i < 5; i++) {
#else
  for (i = 0; i < 4; i++) {
#endif
    g_step_code_buffer5[player][i] = g_step_code_buffer5[player][i + 1];
  }
  g_step_code_buffer5[player][4] = code;
}

/* 0x00413dc0 */
void push_step_code_buffer6(int player,byte code)
{
  int i;

  /* shifts the history one byte towards the front. The original is this byte loop (rep movsb) over 6 bytes: one more
     than the row needs, read from past the row and overwritten by the store below, so the port stops one earlier. */
#ifdef PIU_ORIGINAL
  for (i = 0; i < 6; i++) {
#else
  for (i = 0; i < 5; i++) {
#endif
    g_step_code_buffer6[player][i] = g_step_code_buffer6[player][i + 1];
  }
  g_step_code_buffer6[player][5] = code;
}

/* 0x00413df0 */
void song_select_feed_step_codes(void)
{
  uint pad_bits;
  
  /* the pad bits are read once for the history pushes; the second check reads them again after the first one ran */
  pad_bits = g_game_input;
  if ((g_game_flags & 1) != 0) {
    if ((pad_bits & 1) != 0) {
      push_step_code_buffer9(0,1);
      push_step_code_buffer5(0,1);
      push_step_code_buffer6(0,1);
    }
    if ((pad_bits & 2) != 0) {
      push_step_code_buffer9(0,2);
      push_step_code_buffer5(0,2);
      push_step_code_buffer6(0,2);
    }
    if ((pad_bits & 4) != 0) {
      push_step_code_buffer9(0,4);
      push_step_code_buffer5(0,4);
      push_step_code_buffer6(0,4);
    }
    if ((pad_bits & 8) != 0) {
      push_step_code_buffer9(0,8);
      push_step_code_buffer5(0,8);
      push_step_code_buffer6(0,8);
    }
    if ((pad_bits & 0x10) != 0) {
      push_step_code_buffer9(0,0x10);
      push_step_code_buffer5(0,0x10);
      push_step_code_buffer6(0,0x10);
    }
  }
  if ((g_game_flags & 2) != 0) {
    if ((pad_bits & 0x100) != 0) {
      push_step_code_buffer9(1,1);
      push_step_code_buffer5(1,1);
      push_step_code_buffer6(1,1);
    }
    if ((pad_bits & 0x200) != 0) {
      push_step_code_buffer9(1,2);
      push_step_code_buffer5(1,2);
      push_step_code_buffer6(1,2);
    }
    if ((pad_bits & 0x400) != 0) {
      push_step_code_buffer9(1,4);
      push_step_code_buffer5(1,4);
      push_step_code_buffer6(1,4);
    }
    if ((pad_bits & 0x800) != 0) {
      push_step_code_buffer9(1,8);
      push_step_code_buffer5(1,8);
      push_step_code_buffer6(1,8);
    }
    if ((pad_bits & 0x1000) != 0) {
      push_step_code_buffer9(1,0x10);
      push_step_code_buffer5(1,0x10);
      push_step_code_buffer6(1,0x10);
    }
  }
  if ((pad_bits & 0x1f) != 0) {
    check_step_codes_p1();
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
  }
  if ((g_game_input & 0x1f00) != 0) {
    check_step_codes_p2();
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
  }
  return;
}

/* 0x00413ff0 */
void song_select_init(void)
{
  int remaining;
  int *cursor;
  
  g_song_select_highlight_panel = 0;
  g_song_select_move_frame = 0;
  g_song_select_bg_frame = 0;
  g_song_select_list_frame = 0;
  g_song_select_frame_counter_00ed542c = 0;
  g_song_select_centre_pressed = 0;
  g_song_preview_playing = 0;
  g_song_select_seconds_left = 0;
  g_song_select_last_beep = 0;
  g_wheel_scroll_direction = 0;
  if (g_stage_number == 0) {
    cursor = g_song_list_cursor;
    for (remaining = 7; remaining != 0; remaining = remaining + -1) {
      *cursor = 0;
      cursor = cursor + 1;
    }
    g_select_channel = 0;
    enable_all_song_slots();
  }
  music_stop();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  bga_load(&g_bga_song_select,g_str_BGA_099_DAT);
  sp_load_sprite(&g_difficulty_icon_sprite,g_str_difflcul_spr);
  sp_load_sprite(&g_difficulty_icon_nightmare_sprite,g_str_diffnigh_spr);
  g_song_select_digit_textures[0] = tm_load_texture(g_str_0_3_TGA);
  g_song_select_digit_textures[1] = tm_load_texture(g_str_4_7_TGA);
  g_song_select_digit_textures[2] = tm_load_texture(g_str_8_9_TGA);
  g_game_flags = g_game_flags & 0xfffff01f | 0x10;
  clear_step_code_buffer9(0);
  clear_step_code_buffer5(0);
  clear_step_code_buffer6(0);
  clear_step_code_buffer9(1);
  clear_step_code_buffer5(1);
  clear_step_code_buffer6(1);
  load_song_banner_textures();
  if (g_select_channel == 0) {
    g_song_list_mode = 0;
  }
  else if (g_select_channel == 1) {
    g_song_list_mode = g_select_channel;
  }
  else if (g_select_channel == 4) {
    g_song_list_mode = 2;
  }
  else if (g_select_channel == 3) {
    g_song_list_mode = g_select_channel;
  }
  else if (g_select_channel == 7) {
    g_song_list_mode = 4;
  }
  else if (g_select_channel == 2) {
    g_song_list_mode = 5;
  }
  else if (g_select_channel == 5) {
    g_song_list_mode = 6;
  }
  else if (g_select_channel == 6) {
    g_song_list_mode = channel6_list_for_stage();
  }
  build_song_list_for_mode();
  g_scene_state = 0x24;
  song_select_intro_frame();
  return;
}

/* 0x004141a0 */
void song_select_draw_banner_intro(int frame)
{
  int list_index;
  
  if (0x28 < frame) {
    frame = 0x28;
  }
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,0.5f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (frame > 6) {
    glTranslatef(-175.0f,10.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x280) - 175.0f,10.0f,0.0f);
  }
  glScalef(0.65f,0.65f,1.0f);
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + -2);
  draw_song_banner((int)g_song_list[list_index].song_number);
  glPopMatrix();
  if (frame > 6) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x280),0.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,0,0xb);
  glPopMatrix();
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,0.5f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (frame > 0x1e) {
    glTranslatef(175.0f,10.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0xd1f),10.0f,0.0f);
  }
  glScalef(0.65f,0.65f,1.0f);
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + 2);
  draw_song_banner((int)g_song_list[list_index].song_number);
  glPopMatrix();
  if (frame > 0x1e) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0xc70),0.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,0,0xe);
  glPopMatrix();
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (frame > 0xc) {
    glTranslatef(-110.0f,5.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x4fc) - 110.0f,5.0f,0.0f);
  }
  glScalef(0.8f,0.8f,1.0f);
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + -1);
  draw_song_banner((int)g_song_list[list_index].song_number);
  glPopMatrix();
  if (frame > 0xc) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x4fc),0.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,0,0x11);
  glPopMatrix();
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (frame > 0x18) {
    glTranslatef(110.0f,5.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x9f4) + 110.0f,5.0f,0.0f);
  }
  glScalef(0.8f,0.8f,1.0f);
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + 1);
  draw_song_banner((int)g_song_list[list_index].song_number);
  glPopMatrix();
  if (frame > 0x18) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x9f4),0.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,0,0x14);
  glPopMatrix();
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (frame > 0x12) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x778),0.0f,0.0f);
  }
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode]);
  draw_song_banner((int)g_song_list[list_index].song_number);
  glPopMatrix();
  if (frame > 0x12) {
    glTranslatef(0.0f,0.0f,0.0f);
  }
  else {
    glTranslatef((float)(frame * -0x6a + 0x778),0.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,0,0x17);
  glPopMatrix();
  return;
}

/* 0x00414620 */
/* The arithmetic is double on purpose (literals without an f suffix): the original keeps offset * 0.025,
   offset * 0.0075 and offset * 0.25 as double temporaries. Three spellings are load-bearing for the byte match
   and do not change any value: the explicit (float) cast in the direction == 2 branch keeps the compiler from
   merging it with the direction == 1 branch, (double)shift stops it from sharing (float)shift with the centre
   banner, and slide2 is a separate variable. */
void song_select_draw_banner_carousel(int direction,float progress)
{
  float offset;
  int shift;
  float slide;
  float scale;
  float slide2;
  long time_left;
  long time_right;

  slide = 0.0f;
  if (g_song_select_move_frame <= 0x14) {
    if (direction == 1) {
      slide = (float)g_song_select_move_frame;
      shift = -1;
      offset = g_song_select_move_frame * 1.2;
    }
    else if (direction == 2) {
      slide = (float)g_song_select_move_frame;
      shift = 1;
      offset = (float)(g_song_select_move_frame * 1.2);
    }
    else {
      offset = 0.0f;
      shift = 0;
    }
    if (g_song_select_centre_pressed != 0) {
      offset = 0.0f;
      shift = 0;
    }
    else if (offset > 20.0f) {
      offset = 20.0f;
    }
    if (slide > 16.0f) {
      slide = 16.0f;
    }
  }
  else {
    offset = 0.0f;
    shift = 0;
  }
  glPushMatrix();
  glLoadIdentity();
  if (direction == 2) {
    glPushMatrix();
    glPushMatrix();
    glTranslatef(321.0f,217.0f,0.0f);
    glColor4f(1.0f,1.0f,1.0f,offset * 0.025);
    glTranslatef(offset * 3.0 - 235.0,10.0f,0.0f);
    glScalef(offset * 0.0075 + 0.5,offset * 0.0075 + 0.5,1.0f);
    draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift - 3)].song_number);
    glPopMatrix();
    bga_draw_layer_frame(&g_bga_song_select,(long)(slide + 540.0f),0xb);
    glPopMatrix();
  }
  else if (direction == 1) {
    glPushMatrix();
    glPushMatrix();
    glTranslatef(321.0f,217.0f,0.0f);
    glColor4f(1.0f,1.0f,1.0f,offset * 0.025);
    glTranslatef(235.0 - offset * 3.0,10.0f,0.0f);
    glScalef(offset * 0.0075 + 0.5,offset * 0.0075 + 0.5,1.0f);
    draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift + 3)].song_number);
    glPopMatrix();
    bga_draw_layer_frame(&g_bga_song_select,(long)(636.0f - slide),0xb);
    glPopMatrix();
  }
  glPushMatrix();
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (direction == 1) {
    glColor4f(1.0f,1.0f,1.0f,0.5 - offset * 0.025);
    glTranslatef(-175.0 - offset * 3.0,10.0f,0.0f);
    glScalef(0.65f - offset * 0.0075,0.65f - offset * 0.0075,1.0f);
  }
  else {
    glColor4f(1.0f,1.0f,1.0f,offset * 0.025 + 0.5);
    glTranslatef(offset * 3.25 - 175.0,10.0 - offset * 0.25,0.0f);
    glScalef(offset * 0.0075 + 0.65f,offset * 0.0075 + 0.65f,1.0f);
  }
  draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift - 2)].song_number);
  glPopMatrix();
  slide2 = (double)shift * slide;
  bga_draw_layer_frame(&g_bga_song_select,(long)(slide2 + 556.0f),0xb);
  glPopMatrix();
  glPushMatrix();
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (direction == 1) {
    glColor4f(1.0f,1.0f,1.0f,offset * 0.025 + 0.5);
    glTranslatef(175.0 - offset * 3.25,10.0 - offset * 0.25,0.0f);
    glScalef(offset * 0.0075 + 0.65f,offset * 0.0075 + 0.65f,1.0f);
  }
  else {
    glColor4f(1.0f,1.0f,1.0f,0.5 - offset * 0.025);
    glTranslatef(offset * 3.0 + 175.0,10.0f,0.0f);
    glScalef(0.65f - offset * 0.0075,0.65f - offset * 0.0075,1.0f);
  }
  draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift + 2)].song_number);
  glPopMatrix();
  bga_draw_layer_frame(&g_bga_song_select,(long)(slide2 + 620.0f),0xb);
  glPopMatrix();
  glPushMatrix();
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (direction == 1) {
    glColor4f(1.0f,1.0f,1.0f,1.0 - offset * 0.025);
    glTranslatef(-110.0 - offset * 3.25,offset * 0.25 + 5.0,0.0f);
    glScalef(0.8f - offset * 0.0075,0.8f - offset * 0.0075,1.0f);
  }
  else {
    glColor4f(1.0f,1.0f,1.0f,1.0f);
    glTranslatef(offset * 5.5 - 110.0,5.0 - offset * 0.25,0.0f);
    glScalef(offset * 0.01 + 0.8f,offset * 0.01 + 0.8f,1.0f);
  }
  draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift - 1)].song_number);
  glPopMatrix();
  time_left = (long)(slide2 + 572.0f);
  bga_draw_layer_frame(&g_bga_song_select,time_left,0xb);
  glPopMatrix();
  glPushMatrix();
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  if (direction == 1) {
    glColor4f(1.0f,1.0f,1.0f,1.0f);
    glTranslatef(110.0 - offset * 5.5,5.0 - offset * 0.25,0.0f);
    glScalef(offset * 0.01 + 0.8f,offset * 0.01 + 0.8f,1.0f);
  }
  else {
    glColor4f(1.0f,1.0f,1.0f,1.0 - offset * 0.025);
    glTranslatef(offset * 3.25 + 110.0,offset * 0.25 + 5.0,0.0f);
    glScalef(0.8f - offset * 0.0075,0.8f - offset * 0.0075,1.0f);
  }
  draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift + 1)].song_number);
  glPopMatrix();
  time_right = (long)(slide2 + 604.0f);
  bga_draw_layer_frame(&g_bga_song_select,time_right,0xb);
  glPopMatrix();
  glPushMatrix();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  glPushMatrix();
  glTranslatef(321.0f,217.0f,0.0f);
  glTranslatef(shift * offset * 5.5,offset * 0.25,0.0f);
  if (g_song_select_centre_pressed != 0) {
    glScalef(1.1f,1.1f,1.0f);
  }
  else {
    glScalef(1.0 - offset * 0.01,1.0 - offset * 0.01,1.0f);
  }
  draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift)].song_number);
  glPopMatrix();
  if (g_song_select_centre_pressed != 0) {
    glTranslatef(320.0f,240.0f,0.0f);
    glScalef(1.1f,1.1f,1.0f);
    glTranslatef(-320.0f,-240.0f,0.0f);
  }
  bga_draw_layer_frame(&g_bga_song_select,(long)(slide2 + 588.0f),0xb);
  glPopMatrix();
  if (offset > 10.0f) {
    if (direction == 1) {
      glPushMatrix();
      glPushMatrix();
      glTranslatef(321.0f,217.0f,0.0f);
      glColor4f(1.0f,1.0f,1.0f,(offset - 10.0f) * 0.1f);
      glTranslatef(110.0 - offset * 5.5,5.0 - offset * 0.25,0.0f);
      glScalef(offset * 0.01 + 0.8f,offset * 0.01 + 0.8f,1.0f);
      draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift + 1)].song_number);
      glPopMatrix();
      bga_draw_layer_frame(&g_bga_song_select,time_right,0xb);
      glPopMatrix();
    }
    else {
      glPushMatrix();
      glPushMatrix();
      glTranslatef(321.0f,217.0f,0.0f);
      glColor4f(1.0f,1.0f,1.0f,(offset - 10.0f) * 0.1f);
      glTranslatef(offset * 5.5 - 110.0,5.0 - offset * 0.25,0.0f);
      glScalef(offset * 0.01 + 0.8f,offset * 0.01 + 0.8f,1.0f);
      draw_song_banner((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift - 1)].song_number);
      glPopMatrix();
      bga_draw_layer_frame(&g_bga_song_select,time_left,0xb);
      glPopMatrix();
    }
  }
  glPopMatrix();
  if (offset == 0.0f) {
    glPushMatrix();
    if (g_song_select_centre_pressed != 0) {
      glTranslatef(320.0f,240.0f,0.0f);
      glScalef(1.1f,1.1f,1.0f);
      glTranslatef(-320.0f,-240.0f,0.0f);
    }
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_move_frame % 0x37,0x18);
    glPopMatrix();
  }
  if (g_song_select_move_frame > 0x14) {
    glColor3f(1.0f,1.0f,1.0f);
    draw_difficulty_icons(0x140,-0x181,(int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode] + shift)].difficulty_icons);
  }
  return;
}

/* 0x00415110 */
void song_select_intro_frame(void)
{
  if ((g_game_input & 0x10000) != 0) {
    song_select_confirm();
    g_scene_state = 0x11;
    return;
  }
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame % 0x3c,0);
  bga_draw_layer_frame(&g_bga_song_select,0,0x1a);
  bga_draw_layer_frame(&g_bga_song_select,0,0x24);
  if ((g_song_select_bg_frame <= 0) && (g_stage_number != 0)) goto update_list_frame;
  glBlendFunc(0x302,0x303);
  bga_set_color_alpha_scale(1.0f,1.0f);
  glColor3f(1.0f,1.0f,1.0f);
  switch(g_select_channel) {
  case 0:
    if ((g_game_flags & 3) == 3) {
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1d);
    }
    else {
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],8);
    }
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1f);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x20);
    break;
  case 1:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1f);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x20);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1e);
    break;
  case 3:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1e);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1b);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1c);
    break;
  case 4:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1b);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1c);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],8);
    break;
  case 5:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1c);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],8);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1f);
    break;
  case 2:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x20);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1e);
    if ((g_game_flags & 3) == 3) {
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1d);
    }
    else {
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1b);
    }
    break;
  case 6:
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1e);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1d);
    bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1f);
    break;
  }
  song_select_draw_banner_intro(g_song_select_list_frame);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x25);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x29);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2d);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x26);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2a);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2e);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x27);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2b);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2f);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x28);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x2c);
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame,0x30);
  draw_mode_and_stage_icons();
  glColor3f(1.0f,1.0f,1.0f);
  draw_credit_display();
  song_select_handle_late_join();
  song_select_feed_step_codes();
  if (g_song_select_bg_frame > 0x14) {
    draw_number_digits(0x159,0x1bd,0x3c,2);
  }
  else {
    draw_number_digits(0x159,0x1bd,rand() % 0x3c,2);
  }
update_list_frame:
  if (g_song_select_bg_frame >= 0x50) {
    g_song_select_list_frame = 0x50;
    reset_scene_timer();
    g_song_select_move_frame = 0x50;
    g_scene_state = 0x25;
    return;
  }
  g_song_select_bg_frame = g_song_select_bg_frame + 1;
  g_song_select_list_frame = g_song_select_list_frame + 1;
  g_song_select_frame_counter_00ed542c = g_song_select_frame_counter_00ed542c + 1;
  return;
}

/* 0x00415550 */
void song_select_frame(void)
{
  int cursor;
  int pressed_frame;
  int idle_frame;
  
  idle_frame = g_song_select_bg_frame % 0x37 + 0x3c;
  pressed_frame = g_song_select_move_frame % 0x11 + 0x1ef;
  if ((g_game_input & 0x10000) != 0) {
    song_select_confirm();
    g_scene_state = 0x11;
    return;
  }
  g_song_select_seconds_left = 0x3c - (uint)get_scene_timer_ticks() / 0xf0;
  if ((g_song_select_seconds_left != g_song_select_last_beep) && (g_song_select_seconds_left <= 10)) {
    if (g_wave_sound_buffers[0xf] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[0xf]->lpVtbl->Stop(g_wave_sound_buffers[0xf]);
      g_wave_sound_buffers[0xf]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0xf],0);
      g_wave_sound_buffers[0xf]->lpVtbl->Play(g_wave_sound_buffers[0xf],0,0,0);
    }
    g_song_select_last_beep = g_song_select_seconds_left;
  }
  bga_draw_layer_frame(&g_bga_song_select,g_song_select_bg_frame % 0x3c,0);
  bga_draw_layer_frame(&g_bga_song_select,0,0x1a);
  bga_draw_layer_frame(&g_bga_song_select,0,0x24);
  if (g_song_select_list_frame >= 0x3c) {
    switch(g_select_channel) {
    case 0:
      if ((g_game_flags & 3) == 3) {
          bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1d);
      }
      else {
          bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],8);
      }
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1f);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x20);
      break;
    case 1:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1f);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x20);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1e);
      break;
    case 5:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1c);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],8);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1f);
      break;
    case 3:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1e);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1b);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1c);
      break;
    case 4:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1b);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1c);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],8);
      break;
    case 2:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x20);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1e);
      if ((g_game_flags & 3) == 3) {
          bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1d);
      }
      else {
          bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1b);
      }
      break;
    case 6:
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1],0x1e);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2],0x1d);
      bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3],0x1f);
      break;
    }
    song_select_draw_banner_carousel(g_wheel_scroll_direction,1.0f);
  }
  else {
    song_select_draw_banner_intro(g_song_select_list_frame);
    switch(g_select_channel) {
    case 0:
      if (g_prev_select_channel == 1) {
        if ((g_game_flags & 3) == 3) {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1d);
        }
        else {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,8);
        }
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x1e);
      }
      else if (g_prev_select_channel == 6) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1d);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x20);
      }
      else if (g_prev_select_channel == 5) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,8);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x20);
      }
      break;
    case 1:
      if (g_prev_select_channel == 0) {
        if ((g_game_flags & 3) == 3) {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1d);
        }
        else {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,8);
        }
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1e);
      }
      if (g_prev_select_channel == 2) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1e);
        if ((g_game_flags & 3) == 3) {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x1d);
        }
        else {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x1b);
        }
      }
      break;
    case 3:
      if (g_prev_select_channel == 2) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1c);
      }
      else if (g_prev_select_channel == 4) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,8);
      }
      break;
    case 4:
      if (g_prev_select_channel == 3) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,8);
      }
      else if (g_prev_select_channel == 5) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,8);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x1f);
      }
      break;
    case 2:
      if (g_prev_select_channel == 1) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1e);
        if ((g_game_flags & 3) == 3) {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1d);
        }
        else {
            bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1b);
        }
      }
      else if (g_prev_select_channel == 6) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1d);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x1f);
      }
      else if (g_prev_select_channel == 3) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,8);
      }
      break;
    case 5:
      if (g_prev_select_channel == 4) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x1b);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,8);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1f);
      }
      else if (g_prev_select_channel == 0) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1c);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,8);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x20);
      }
      break;
    case 6:
      if (g_prev_select_channel == 2) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[7] + g_song_select_list_frame,0x20);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[6] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[5] + g_song_select_list_frame,0x1d);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[4] + g_song_select_list_frame,0x1f);
      }
      else if (g_prev_select_channel == 0) {
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[0] + g_song_select_list_frame,0x1e);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[1] + g_song_select_list_frame,0x1d);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[2] + g_song_select_list_frame,0x1f);
        bga_draw_layer_frame(&g_bga_song_select,g_song_select_layer_frame_base[3] + g_song_select_list_frame,0x20);
      }
      break;
    }
  }
  if (g_song_select_move_frame >= 0x12) {
    g_song_select_highlight_panel = 0;
  }
  if (g_song_select_move_frame > 0x15) {
    g_wheel_scroll_direction = 0;
  }
  if (g_song_select_highlight_panel == 7) {
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x25);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x29);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2d);
  }
  else {
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x25);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x29);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2d);
  }
  if (g_song_select_highlight_panel == 9) {
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x26);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2a);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2e);
  }
  else {
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x26);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2a);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2e);
  }
  if (g_song_select_highlight_panel == 1) {
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x27);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2b);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2f);
  }
  else {
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x27);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2b);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2f);
  }
  if (g_song_select_highlight_panel == 3) {
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x28);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x2c);
    bga_draw_layer_frame(&g_bga_song_select,pressed_frame,0x30);
  }
  else {
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x28);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x2c);
    bga_draw_layer_frame(&g_bga_song_select,idle_frame,0x30);
  }
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  if ((((g_game_flags & 2) != 0) &&
      (((g_game_input & 0x1000) != 0) ||
       (((g_game_input_stat & 0x1000) != 0) && (g_song_select_move_frame > 0x28)))) ||
     (((g_game_flags & 1) != 0) &&
      (((g_game_input & 0x10) != 0) ||
       (((g_game_input_stat & 0x10) != 0) && (g_song_select_move_frame > 0x28))))) {
    if (g_song_preview_playing != 0) {
      music_stop();
    }
    g_song_select_centre_pressed = 0;
    g_song_preview_playing = 0;
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
    g_prev_select_channel = g_select_channel;
    switch(g_select_channel) {
    case 0:
      g_select_channel = 1;
      g_game_flags = g_game_flags & 0xfffff02f | 0x20;
      g_song_list_mode = 1;
      break;
    case 1:
      g_select_channel = 2;
      g_game_flags = g_game_flags & 0xfffff40f | 0x400;
      g_song_list_mode = 5;
      break;
    case 2:
      if ((g_game_flags & 3) == 3) {
        g_game_flags = g_game_flags & 0xfffff04f | 0x40;
        g_select_channel = 6;
        g_song_list_mode = channel6_list_for_stage();
      }
      else {
        g_select_channel = 3;
        g_game_flags = g_game_flags & 0xfffff08f | 0x80;
        g_song_list_mode = 3;
      }
      break;
    case 3:
      g_select_channel = 4;
      g_game_flags = g_game_flags & 0xfffff20f | 0x200;
      g_song_list_mode = 2;
      break;
    case 4:
      g_select_channel = 5;
      g_game_flags = g_game_flags & 0xfffff80f | 0x800;
      g_song_list_mode = 6;
      break;
    case 5:
    case 6:
      g_select_channel = 0;
      g_game_flags = g_game_flags & 0xfffff01f | 0x10;
      g_song_list_mode = 0;
      break;
    }
    g_song_select_highlight_panel = 9;
    g_song_select_list_frame = 0;
    g_song_select_move_frame = 0;
    g_wheel_scroll_direction = 0;
    build_song_list_for_mode();
  }
  if ((((g_game_flags & 2) != 0) &&
      (((g_game_input & 0x800) != 0) ||
       (((g_game_input_stat & 0x800) != 0) && (g_song_select_move_frame > 0x28)))) ||
     (((g_game_flags & 1) != 0) &&
      (((g_game_input & 8) != 0) ||
       (((g_game_input_stat & 8) != 0) && (g_song_select_move_frame > 0x28))))) {
    if (g_song_preview_playing != 0) {
      music_stop();
    }
    g_song_select_centre_pressed = 0;
    g_song_preview_playing = 0;
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
    g_prev_select_channel = g_select_channel;
    switch(g_select_channel) {
    case 0:
      if ((g_game_flags & 3) == 3) {
        g_game_flags = g_game_flags & 0xfffff04f | 0x40;
        g_select_channel = 6;
        g_song_list_mode = channel6_list_for_stage();
      }
      else {
        g_select_channel = 5;
        g_game_flags = g_game_flags & 0xfffff80f | 0x800;
        g_song_list_mode = 6;
      }
      break;
    case 1:
      g_select_channel = 0;
      g_game_flags = g_game_flags & 0xfffff01f | 0x10;
      g_song_list_mode = 0;
      break;
    case 2:
      g_select_channel = 1;
      g_game_flags = g_game_flags & 0xfffff02f | 0x20;
      g_song_list_mode = 1;
      break;
    case 5:
      g_select_channel = 4;
      g_game_flags = g_game_flags & 0xfffff20f | 0x200;
      g_song_list_mode = 2;
      break;
    case 4:
      g_select_channel = 3;
      g_game_flags = g_game_flags & 0xfffff08f | 0x80;
      g_song_list_mode = 3;
      break;
    case 3:
    case 6:
      g_select_channel = 2;
      g_game_flags = g_game_flags & 0xfffff40f | 0x400;
      g_song_list_mode = 5;
      break;
    }
    g_song_select_highlight_panel = 7;
    g_song_select_list_frame = 0;
    g_song_select_move_frame = 0;
    g_wheel_scroll_direction = 0;
    build_song_list_for_mode();
  }
  if ((g_song_preview_playing == 0) &&
     (((((g_game_flags & 2) != 0) && ((g_game_input & 0x400) != 0)) ||
       (((g_game_flags & 1) != 0) && ((g_game_input & 4) != 0))) ||
      ((g_song_select_move_frame > 0x28) && (g_song_select_list_frame > 0x50)))) {
    g_song_preview_playing = 1;
    music_stop();
    open_audio_d_aud((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode])].song_number);
    music_play();
  }
  if ((((g_game_flags & 2) != 0) && ((g_game_input & 0x400) != 0)) ||
     (((g_game_flags & 1) != 0) && ((g_game_input & 4) != 0))) {
    if (g_song_select_centre_pressed != 0) {
      g_song_select_seconds_left = 0;
    }
    else {
      if (g_song_preview_playing == 0) {
        music_stop();
        open_audio_d_aud((int)g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode])].song_number);
        music_play();
      }
      g_song_select_centre_pressed = 1;
      if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
        g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
        g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
      }
    }
  }
  if ((((g_game_flags & 2) != 0) &&
      (((g_game_input & 0x100) != 0) || ((g_game_input_stat & 0x100) != 0))) ||
     (((g_game_flags & 1) != 0) && (((g_game_input & 1) != 0) || ((g_game_input_stat & 1) != 0)))) {
    if (g_song_select_list_frame < 0x3c) {
      g_song_select_list_frame = 0x3c;
    }
    if ((g_song_select_move_frame > 0x14) ||
       ((g_song_select_list_frame > 0x50) && (g_song_select_move_frame > 0x10))) {
      if (g_wheel_scroll_direction == 0) {
        g_song_select_list_frame = 0x3c;
      }
      g_song_select_highlight_panel = 1;
      g_song_select_move_frame = 0;
      g_wheel_scroll_direction = 2;
      if (g_song_preview_playing != 0) {
        music_stop();
      }
      g_song_select_centre_pressed = 0;
      g_song_preview_playing = 0;
      cursor = g_song_list_cursor[g_song_list_mode];
      if (cursor == 0) {
        cursor = g_song_list_count;
      }
      g_song_list_cursor[g_song_list_mode] = cursor - 1;
      if (((g_game_input & 0x100) == 0) && ((g_game_input & 1) == 0)) {
        if (g_wave_sound_buffers[0x10] != (IDirectSoundBuffer *)0x0) {
          g_wave_sound_buffers[0x10]->lpVtbl->Stop(g_wave_sound_buffers[0x10]);
          g_wave_sound_buffers[0x10]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x10],0);
          g_wave_sound_buffers[0x10]->lpVtbl->Play(g_wave_sound_buffers[0x10],0,0,0);
        }
      }
      else {
        if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
          g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
          g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
          g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
        }
      }
    }
  }
  if ((((g_game_flags & 2) != 0) &&
      (((g_game_input & 0x200) != 0) || ((g_game_input_stat & 0x200) != 0))) ||
     (((g_game_flags & 1) != 0) && (((g_game_input & 2) != 0) || ((g_game_input_stat & 2) != 0)))) {
    if (g_song_select_list_frame < 0x3c) {
      g_song_select_list_frame = 0x3c;
    }
    if ((g_song_select_move_frame > 0x14) ||
       ((g_song_select_list_frame > 0x50) && (g_song_select_move_frame > 0x10))) {
      if (g_wheel_scroll_direction == 0) {
        g_song_select_list_frame = 0x3c;
      }
      g_song_select_highlight_panel = 3;
      g_song_select_move_frame = 0;
      g_wheel_scroll_direction = 1;
      if (g_song_preview_playing != 0) {
        music_stop();
      }
      g_song_select_centre_pressed = 0;
      g_song_preview_playing = 0;
      g_song_list_cursor[g_song_list_mode] = g_song_list_cursor[g_song_list_mode] + 1;
      if (g_song_list_cursor[g_song_list_mode] >= g_song_list_count) {
        g_song_list_cursor[g_song_list_mode] = 0;
      }
      if (((g_game_input & 0x200) == 0) && ((g_game_input & 2) == 0)) {
        if (g_wave_sound_buffers[0x10] != (IDirectSoundBuffer *)0x0) {
          g_wave_sound_buffers[0x10]->lpVtbl->Stop(g_wave_sound_buffers[0x10]);
          g_wave_sound_buffers[0x10]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x10],0);
          g_wave_sound_buffers[0x10]->lpVtbl->Play(g_wave_sound_buffers[0x10],0,0,0);
        }
      }
      else {
        if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
          g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
          g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
          g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
        }
      }
    }
  }
  draw_mode_and_stage_icons();
  glColor3f(1.0f,1.0f,1.0f);
  draw_credit_display();
  song_select_handle_late_join();
  song_select_feed_step_codes();
  draw_number_digits(0x159,0x1bd,g_song_select_seconds_left,2);
  if (g_song_select_seconds_left <= 0) {
    reset_scene_timer();
    g_song_select_bg_frame = 0;
    g_song_select_move_frame = 0;
    music_stop();
    if (g_wave_sound_buffers[4] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[4]->lpVtbl->Stop(g_wave_sound_buffers[4]);
      g_wave_sound_buffers[4]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[4],0);
      g_wave_sound_buffers[4]->lpVtbl->Play(g_wave_sound_buffers[4],0,0,0);
    }
    g_scene_state = 0x26;
    return;
  }
  if ((g_song_select_list_frame >= 0xb4) && (g_song_select_highlight_panel != 0)) {
    g_song_select_move_frame = g_song_select_move_frame + 2;
  }
  else {
    g_song_select_move_frame = g_song_select_move_frame + 1;
  }
  g_song_select_bg_frame = g_song_select_bg_frame + 1;
  g_song_select_list_frame = g_song_select_list_frame + 1;
  return;
}

/* 0x004169a0 */
void song_select_confirm(void)
{
  int list_index;
  int song_index;
  SongEntry *song;
  int song_number;
  
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  if ((g_game_input & 0x10000) != 0) {
    g_scene_state = 0x10000;
    return;
  }
  list_index = wrap_song_list_index(g_song_list_cursor[g_song_list_mode]);
  song_number = (int)g_song_list[list_index].song_number;
  song_index = 0;
  if (g_song_count > 0) {
    song = g_song_table;
    do {
      if (song->number == song_number) break;
      song_index = song_index + 1;
      song = song + 1;
    } while (song_index < g_song_count);
  }
  g_eeprom_image.song_play_counts[song_index] = g_eeprom_image.song_play_counts[song_index] + 1;
  switch(g_select_channel) {
  case 5:
    sprintf(g_song_select_run_command,g_str_run__d__nm,song_number);
    break;
  case 4:
    sprintf(g_song_select_run_command,g_str_run__d__d,song_number);
    break;
  case 3:
    sprintf(g_song_select_run_command,g_str_run__d__hd,song_number);
    break;
  case 7:
    sprintf(g_song_select_run_command,g_str_run__d__dv,song_number);
    break;
  case 6:
    switch(g_stage_number) {
    case 0:
    case 1:
      sprintf(g_song_select_run_command,g_str_run__d__h,song_number);
      break;
    case 2:
    case 3:
      sprintf(g_song_select_run_command,g_str_run__d__c,song_number);
      break;
    default:
      break;
    }
    break;
  case 1:
    sprintf(g_song_select_run_command,g_str_run__d__h,song_number);
    break;
  case 2:
    sprintf(g_song_select_run_command,g_str_run__d__c,song_number);
    break;
  default:
    sprintf(g_song_select_run_command,g_str_run__d__n,song_number);
    break;
  }
  sprintf(g_title_card_name,g_str_T_03d,song_number);
  show_title_card(g_title_card_name);
  console_execute_command(g_song_select_run_command);
  reset_scene_timer();
  return;
}

/* 0x00416ad0 */
void enable_all_song_slots(void)
{
  int slot_count;
  int i;
  
  slot_count = g_stage_slot_count;
  i = 0;
  if (0 < g_stage_slot_count) {
    do {
      g_stage_slots[i].enabled = 1;
      i = i + 1;
    } while (i < slot_count);
  }
  return;
}

/* 0x00416af0 */
void build_song_list_for_mode(void)
{
  StageSlot *slot;
  int remaining;
  int count;

  count = 0;
  remaining = (int)g_song_mode_lists[g_song_list_mode].slot_count;
  if (0 < remaining) {
    slot = g_stage_slots + g_song_mode_lists[g_song_list_mode].first_slot;
    do {
      if (slot->enabled != 0) {
        g_song_list[count] = *slot;
        count = count + 1;
      }
      slot = slot + 1;
      remaining = remaining + -1;
    } while (remaining != 0);
  }
  g_song_list_count = count;
  return;
}

/* 0x00416b30 */
void load_song_banner_textures(void)
{
  int i;
  
  pump_set_dir(0);
  g_current_res_pack = res_load(g_str_BGA_90_DAT);
  /* rebuild: indexed; the original walked &texture by 16 bytes (the 32-bit
     size; SongBanner holds a pointer) up to a 32-bit byte bound */
  for (i = 0; i < 45; i++) {
    g_song_banners[i].texture = tm_load_texture(g_song_banners[i].tga_name);
  }
  res_unload(g_current_res_pack);
  return;
}

/* 0x00416b80 */
int wrap_song_list_index(int index)
{
  if (index < 0) {
    index = index + g_song_list_count;
  }
  if (index >= g_song_list_count) {
    index = index - g_song_list_count;
  }
  return index;
}

/* 0x00416ba0 */
void draw_banner_half(int half)
{
  float t;
  
  t = (float)(half << 7) * 0.00390625f;
  glBegin(7);
  glTexCoord2f(0.0,t + 0.5f);
  glVertex2i(-0x82,-0x60);
  glTexCoord2f(1.0,t + 0.5f);
  glVertex2i(0x82,-0x60);
  glTexCoord2f(1.0,t);
  glVertex2i(0x82,0x60);
  glTexCoord2f(0.0,t);
  glVertex2i(-0x82,0x60);
                    /* WARNING: Could not recover jumptable at 0x00416c2b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glEnd();
  return;
}

/* 0x00416c40 */
void draw_song_banner(int song_id)
{
  int i;
  int half;
  
  for (i = 0; i < 45; i++) {
    for (half = 0; half < 2; half++) {
      if (g_song_banners[i].song_ids[half] == song_id) {
        tm_bind_texture(g_song_banners[i].texture);
        draw_banner_half(half);
        break;
      }
    }
  }
  return;
}

/* 0x00416c80 */
void start_demo_play(int index)
{
  int slot_index;
  
  switch (g_demo_use_hard_list) {
  case 0:
    slot_index = index % (int)g_song_mode_lists[0].slot_count;
    g_select_channel = 0;
    sprintf(g_demo_step_args,g_str__d__n__demo,(int)g_stage_slots[slot_index].song_number);
    g_demo_use_hard_list = 1;
    break;
  case 1:
    slot_index = index % (int)g_song_mode_lists[1].slot_count;
    g_select_channel = 1;
    sprintf(g_demo_step_args,g_str__d__h__demo,(int)g_stage_slots[slot_index].song_number);
    g_demo_use_hard_list = 0;
    break;
  default:
    g_demo_use_hard_list = 0;
    slot_index = index % (int)g_song_mode_lists[0].slot_count;
    g_select_channel = 0;
    sprintf(g_demo_step_args,g_str__d__n__demo,(int)g_stage_slots[slot_index].song_number);
    g_demo_use_hard_list = 1;
    break;
  }
  sprintf(g_demo_run_command,g_str_run__s__d,g_demo_step_args,
          (int)g_stage_slots[slot_index].song_number);
  console_execute_command(g_demo_run_command);
  return;
}
