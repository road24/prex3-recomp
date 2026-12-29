/* name_entry.c: high score name entry
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include <ctype.h>
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_AUDIO_085_AUD[14] = "AUDIO\\085.AUD";  /* 0x0043fdfc string */
static char g_str_AL_FRAME_SPR[13] = "AL_FRAME.SPR";  /* 0x0043fe0c string */
static char g_str_BGA_085_DAT[12] = "BGA\\085.DAT";  /* 0x0043fe4c string */
static char g_str__07d[5] = "%07d";  /* 0x0043fe58 char[5] */
static char g_str__02d[5] = "%02d";  /* 0x0043fe6c char[5] */
static int g_name_entry_write_only_0;  /* one reference: name_entry_init stores 0 (0x406dba); never read, meaning unproven */
static int g_name_entry_write_only_11;  /* one reference: name_entry_init stores 0xb (0x406dc0); never read, meaning unproven */
static int g_name_entry_p2_pending;
static int g_name_entry_p1_pending;
static int g_name_wheel_repeat;
static int g_name_entry_cursor;
static char g_name_entry_p2_name[4];
static char g_name_entry_p1_name[4];
static Sprite g_name_entry_frame_sprite;
static int g_name_wheel_index;
/* used by other files too: declared in piu32.h */
Bga g_bga_scene;  /* 0x00815bc0 */
int g_big_font_textures[4];  /* 0x00ed20bc */
int g_ranking_sub_frame;  /* 0x00ed30e8 */

/* 0x00406cc0 */
int find_highscore_rank(uint score)
{
  int rank;
  uint *entry_score;
  
  entry_score = g_eeprom_image.highscore_scores;
  rank = 0;
  do {
    if (*entry_score < score) {
      return rank;
    }
    entry_score = entry_score + 1;
    rank = rank + 1;
  } while (rank < 0x14);
  return -1;
}

/* 0x00406ce0 */
void name_entry_init(void)
{
  int rank;
  
  music_stop();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  pump_set_dir(0);
  bga_load(&g_bga_scene,g_str_BGA_085_DAT);
  pump_set_dir(0);
  g_big_font_textures[0] = tm_load_texture(g_str_FONT1_TGA);
  g_big_font_textures[1] = tm_load_texture(g_str_FONT2_TGA);
  g_big_font_textures[2] = tm_load_texture(g_str_FONT3_TGA);
  g_big_font_textures[3] = tm_load_texture(g_str_FONT4_TGA);
  sp_load_sprite(&g_name_entry_frame_sprite,g_str_AL_FRAME_SPR);
  open_music_via_temp_file(g_str_AUDIO_085_AUD);
  g_name_entry_p2_name[0] = g_name_entry_p2_name[1] = g_name_entry_p2_name[2] = g_name_entry_p2_name[3] =
  g_name_entry_p1_name[0] = g_name_entry_p1_name[1] = g_name_entry_p1_name[2] = g_name_entry_p1_name[3] = ' ';
  g_ranking_frame = 0;
  g_ranking_sub_frame = 0;
  g_name_entry_p2_pending = 1;
  g_name_entry_p1_pending = 1;
  g_name_wheel_index = 0;
  g_name_entry_write_only_0 = 0;
  g_name_entry_write_only_11 = 0xb;
  g_name_entry_cursor = 0;
  g_name_wheel_repeat = 0;
  g_wheel_scroll_direction = 0;
  rank = find_highscore_rank(g_players[0].total_score);
  if (rank != -1) {
    g_name_entry_p1_pending = 1;
  }
  rank = find_highscore_rank(g_players[1].total_score);
  if (rank != -1) {
    g_name_entry_p2_pending = 1;
  }
  if (((byte)g_game_flags & 1) == 0) {
    g_name_entry_p1_pending = 0;
  }
  if (((byte)g_game_flags & 2) == 0) {
    g_name_entry_p2_pending = 0;
  }
  music_play();
  g_scene_state = 0x1c;
  return;
}

/* 0x00406e40 */
int wrap_name_charset_index(int index)
{
  if (index >= 0x3a) {
    return index - 0x3a;
  }
  if (index < 0) {
    index = index + 0x3a;
  }
  return index;
}

/* 0x00406e60 */
void name_entry_draw_wheel_char(float x,float y,char ch,float angle,float scale,float alpha)
{
  int ch_00;
  
  glColor4f(1.0,1.0,1.0,alpha);
  glPushMatrix();
  glTranslatef(x,y,0.0);
  glTranslatef(76.0,400.0,0.0);
  glRotatef(angle,0.0,0.0,1.0);
  glScalef(scale,scale,1.0);
  glTranslatef(-76.0,-400.0,0.0);
  sp_draw_sprite(&g_name_entry_frame_sprite,0.0);
  glPopMatrix();
  glColor4f(1.0,1.0,1.0,alpha * 0.5f);
  glPushMatrix();
  glTranslatef(x + 74.0f,y + 400.0f,0.0);
  glRotatef(angle,0.0,0.0,1.0);
  glScalef(scale * 3.5f,scale * 3.5f,1.0);
  ch_00 = toupper((int)ch);
  big_font_draw_glyph_centered(0.0,0.0,ch_00);
                    /* WARNING: Could not recover jumptable at 0x00406f80. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x00406f90 */
void name_entry_intro_frame(void)
{
  int player;
  char *name;
  uint score;
  int rank;
  
  if ((g_game_input & 0x10000) != 0) {
    name_entry_end();
    g_scene_state = 0x11;
    return;
  }
  if (g_name_entry_p1_pending != 0) {
    player = 0;
    name = g_name_entry_p1_name;
    score = g_players[0].total_score;
    bga_draw_layer_frame(&g_bga_scene,0x168,0x25);
  }
  else if (g_name_entry_p2_pending != 0) {
    player = 1;
    name = g_name_entry_p2_name;
    score = g_players[1].total_score;
    bga_draw_layer_frame(&g_bga_scene,0x20e,0x26);
  }
  if ((g_name_entry_p1_pending == 0) && (g_name_entry_p2_pending == 0)) {
    g_scene_state = 0x1e;
    return;
  }
  rank = find_highscore_rank(score);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,2);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,7);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,10);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x22);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x23);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x25);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x26);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x29);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x2a);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x2b);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame,0x2d);
  if (player == 0) {
    bga_draw_layer_frame(&g_bga_scene,0,0xc);
  }
  else if (player == 1) {
    bga_draw_layer_frame(&g_bga_scene,0,0xd);
  }
  glColor4f(1.0f,1.0f,1.0f,0.5f);
  glPushMatrix();
  if (g_ranking_frame <= 10) {
    glTranslatef(0.0f,(float)g_ranking_frame * 25.0f - 250.0f,0.0f);
  }
  glScalef(1.5f,1.5f,1.0f);
  big_font_printf_20px(44.0f,44.0f,g_str__02d,rank + 1);
  big_font_printf_24px(103.0f,44.0f,g_str__c_c_c_c,0x41,(byte)name[1],(byte)name[2],(byte)name[3]);
  big_font_printf_20px(218.0f,44.0f,g_str__07d,score);
  glPopMatrix();
  /* each wheel character slides in from the right over 100 px a frame; the original keeps g_ranking_frame in ECX
     across the wrap_name_charset_index call (the compiler hoisted the call above the branch) */
  if (g_ranking_frame < 8) {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[3] + 800.0f - (float)(g_ranking_frame * 100),g_name_wheel_y[3],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 3)],0.0f,g_name_wheel_scale[3],1.0f);
  }
  else {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[3],g_name_wheel_y[3],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 3)],0.0f,g_name_wheel_scale[3],1.0f);
  }
  if (g_ranking_frame < 0x19) {
    name_entry_draw_wheel_char(g_name_wheel_x[3] + 1045.0f - (float)((g_ranking_frame - 17) * 100),g_name_wheel_y[3],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 3)],0.0f,g_name_wheel_scale[3],1.0f);
  }
  else {
    name_entry_draw_wheel_char(g_name_wheel_x[3] + 245.0f,g_name_wheel_y[3],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 3)],0.0f,g_name_wheel_scale[3],1.0f);
  }
  if (g_ranking_frame < 0xb) {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[2] + 800.0f - (float)((g_ranking_frame - 3) * 100),g_name_wheel_y[2],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 2)],0.0f,g_name_wheel_scale[2],1.0f);
  }
  else {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[2],g_name_wheel_y[2],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 2)],0.0f,g_name_wheel_scale[2],1.0f);
  }
  if (g_ranking_frame < 0x16) {
    name_entry_draw_wheel_char(g_name_wheel_x[2] + 1045.0f - (float)((g_ranking_frame - 14) * 100),g_name_wheel_y[2],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 2)],0.0f,g_name_wheel_scale[2],1.0f);
  }
  else {
    name_entry_draw_wheel_char(g_name_wheel_x[2] + 245.0f,g_name_wheel_y[2],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 2)],0.0f,g_name_wheel_scale[2],1.0f);
  }
  if (g_ranking_frame < 0xd) {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[1] + 800.0f - (float)((g_ranking_frame - 6) * 100),g_name_wheel_y[1],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 1)],0.0f,g_name_wheel_scale[1],1.0f);
  }
  else {
    name_entry_draw_wheel_char(245.0f - g_name_wheel_x[1],g_name_wheel_y[1],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - 1)],0.0f,g_name_wheel_scale[1],1.0f);
  }
  if (g_ranking_frame < 0x13) {
    name_entry_draw_wheel_char(g_name_wheel_x[1] + 1045.0f - (float)((g_ranking_frame - 11) * 100),g_name_wheel_y[1],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 1)],0.0f,g_name_wheel_scale[1],1.0f);
  }
  else {
    name_entry_draw_wheel_char(g_name_wheel_x[1] + 245.0f,g_name_wheel_y[1],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + 1)],0.0f,g_name_wheel_scale[1],1.0f);
  }
  if (g_ranking_frame < 0x10) {
    name_entry_draw_wheel_char(1045.0f - (float)((g_ranking_frame - 8) * 100),g_name_wheel_y[0],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index)],0.0f,g_name_wheel_scale[0],1.0f);
  }
  else {
    name_entry_draw_wheel_char(245.0f,g_name_wheel_y[0],
                               g_big_font_charset[wrap_name_charset_index(g_name_wheel_index)],0.0f,g_name_wheel_scale[0],1.0f);
  }
  bga_draw_layer_frame(&g_bga_scene,0xb,0x2f);
  bga_draw_layer_frame(&g_bga_scene,0xb,0x30);
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  if (g_ranking_frame <= 10) {
    draw_two_digit_number_font4(600,(int)(250.0f - (float)g_ranking_frame * 25.0f + 424.0f),0x28);
  }
  else {
    draw_two_digit_number_font4(600,0x1a8,0x28);
  }
  if (music_poll_complete() == 1) {
    music_stop();
    music_play();
  }
  g_ranking_frame++;
  if (g_ranking_frame >= 0x3c) {
    reset_scene_timer();
    g_scene_state = 0x1d;
  }
  return;
}

/* 0x00407610 */
void draw_two_digit_number_font4(int x,int y,int value)
{
  int digits_left;
  
  tm_bind_texture(g_big_font_textures[3]);
  glBlendFunc(0x302,1);
  digits_left = 2;
  do {
    draw_digit_font4(x,y,value % 10);
    x = x + -0x22;
    digits_left = digits_left + -1;
    value = value / 10;
  } while (digits_left != 0);
  glBlendFunc(0x302,0x303);
  return;
}

/* 0x00407680 */
void draw_digit_font4(int x,int y,int digit)
{
  float s;
  float u;

  s = (float)digit * 0.09765625f;
  u = s + 0.09765625f;
  glBegin(7);
  glTexCoord2f(s,0.75f);
  glVertex2i(x,y + 0x22);
  glTexCoord2f(s,0.84765625f);
  glVertex2i(x,y);
  glTexCoord2f(u,0.84765625f);
  glVertex2i(x + 0x22,y);
  glTexCoord2f(u,0.75f);
  glVertex2i(x + 0x22,y + 0x22);
  glEnd();
  return;
}

/* 0x00407720 */
/* The original computes (float)frame * 0.05f in every branch, reads g_name_wheel_scale[i + 1] past the 5-entry
   table when scrolling slot 4 (the zero padding at 0x0043fdf8), and keeps each character's alpha in the direction
   argument slot. direction 1 scrolls the wheel one way and 2 the other over 20 frames; slot i (4..1) is a
   character pair left and right of the center (245). */
#ifdef PIU_ORIGINAL
#define NAME_WHEEL_SCALE(n) g_name_wheel_scale[n]
#else
static float name_wheel_scale(int slot)
{
  return (slot < 5) ? g_name_wheel_scale[slot] : 0.0f;
}
#define NAME_WHEEL_SCALE(n) name_wheel_scale(n)
#endif
#define NAME_WHEEL_T ((float)frame * 0.05f)

void name_entry_draw_wheel(int direction,int frame)
{
  int delta;   /* character offset of the scroll: -1, +1 or 0 */
  int i = 0;   /* dead initialiser: it makes the compiler add delta before i in index + delta + i */
  int x;
  int y;
  float scale;
  float alpha;

  if (frame <= 0x14) {
    delta = (direction == 1) ? -1 : (direction == 2);
  }
  else {
    delta = 0;
    direction = 0;
  }
  for (i = 4; i > 0; i--) {
    /* left character of slot i */
    if (direction == 1) {
      x = (int)lerp(245.0f - g_name_wheel_x[i],245.0f - g_name_wheel_x[i + 1],NAME_WHEEL_T);
      y = (int)g_name_wheel_y[i];
      scale = lerp(g_name_wheel_scale[i],NAME_WHEEL_SCALE(i + 1),NAME_WHEEL_T);
      if (i == 3) {
        alpha = lerp(1.0f,0.0f,NAME_WHEEL_T);
      }
      else if (i == 4) {
        alpha = 0.0f;
      }
      else {
        alpha = 1.0f;
      }
    }
    else if (direction == 2) {
      x = (int)lerp(245.0f - g_name_wheel_x[i],245.0f - g_name_wheel_x[i - 1],NAME_WHEEL_T);
      y = (int)g_name_wheel_y[i];
      scale = lerp(g_name_wheel_scale[i],g_name_wheel_scale[i - 1],NAME_WHEEL_T);
      if (i == 4) {
        alpha = lerp(0.0f,1.0f,NAME_WHEEL_T);
      }
      else {
        alpha = 1.0f;
      }
    }
    else {
      x = (int)(245.0f - g_name_wheel_x[i]);
      y = (int)g_name_wheel_y[i];
      scale = g_name_wheel_scale[i];
      if (i == 4) {
        alpha = 0.0f;
      }
      else {
        alpha = 1.0f;
      }
    }
    name_entry_draw_wheel_char((float)x,(float)y,g_big_font_charset[wrap_name_charset_index(g_name_wheel_index - i + delta)],
                               0.0f,scale,alpha);

    /* right character of slot i */
    if (direction == 1) {
      x = (int)lerp(g_name_wheel_x[i] + 245.0f,g_name_wheel_x[i - 1] + 245.0f,NAME_WHEEL_T);
      y = (int)g_name_wheel_y[i];
      scale = lerp(g_name_wheel_scale[i],g_name_wheel_scale[i - 1],NAME_WHEEL_T);
      if (i == 4) {
        alpha = lerp(0.0f,1.0f,NAME_WHEEL_T);
      }
      else {
        alpha = 1.0f;
      }
    }
    else if (direction == 2) {
      x = (int)lerp(g_name_wheel_x[i] + 245.0f,g_name_wheel_x[i + 1] + 245.0f,NAME_WHEEL_T);
      y = (int)g_name_wheel_y[i];
      scale = lerp(g_name_wheel_scale[i],NAME_WHEEL_SCALE(i + 1),NAME_WHEEL_T);
      if (i == 3) {
        alpha = lerp(1.0f,0.0f,NAME_WHEEL_T);
      }
      else if (i == 4) {
        alpha = 0.0f;
      }
      else {
        alpha = 1.0f;
      }
    }
    else {
      x = (int)(g_name_wheel_x[i] + 245.0f);
      y = (int)g_name_wheel_y[i];
      scale = g_name_wheel_scale[i];
      if (i == 4) {
        alpha = 0.0f;
      }
      else {
        alpha = 1.0f;
      }
    }
    name_entry_draw_wheel_char((float)x,(float)y,g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + delta + i)],
                               0.0f,scale,alpha);
  }

  /* center character (i is 0 here) */
  if (direction == 1) {
    x = (int)lerp(245.0f,245.0f - g_name_wheel_x[1],NAME_WHEEL_T);
    y = (int)g_name_wheel_y[i];
    scale = lerp(g_name_wheel_scale[0],g_name_wheel_scale[1],NAME_WHEEL_T);
  }
  else if (direction == 2) {
    x = (int)lerp(245.0f,g_name_wheel_x[1] + 245.0f,NAME_WHEEL_T);
    y = (int)g_name_wheel_y[i];
    scale = lerp(g_name_wheel_scale[0],g_name_wheel_scale[1],NAME_WHEEL_T);
  }
  else {
    x = 0xf5;
    y = (int)g_name_wheel_y[0];
    scale = g_name_wheel_scale[0];
  }
  name_entry_draw_wheel_char((float)x,(float)y,g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + delta)],
                             0.0f,scale,1.0f);

  /* the character moving into the center while scrolling */
  if (direction == 1) {
    x = (int)lerp(g_name_wheel_x[1] + 245.0f,245.0f,NAME_WHEEL_T);
    y = (int)g_name_wheel_y[i];
    scale = lerp(g_name_wheel_scale[1],g_name_wheel_scale[0],NAME_WHEEL_T);
    alpha = lerp(0.0f,1.0f,NAME_WHEEL_T);
    name_entry_draw_wheel_char((float)x,(float)y,g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + delta + 1)],
                               0.0f,scale,alpha);
  }
  else if (direction == 2) {
    x = (int)lerp(245.0f - g_name_wheel_x[1],245.0f,NAME_WHEEL_T);
    y = (int)g_name_wheel_y[i];
    scale = lerp(g_name_wheel_scale[1],g_name_wheel_scale[0],NAME_WHEEL_T);
    alpha = lerp(0.0f,1.0f,NAME_WHEEL_T);
    name_entry_draw_wheel_char((float)x,(float)y,g_big_font_charset[wrap_name_charset_index(g_name_wheel_index + delta - 1)],
                               0.0f,scale,alpha);
  }
  return;
}

/* 0x00407d70 */
float lerp(float a,float b,float t)
{
  return (b - a) * t + a;
}

/* 0x00407d90 */
void name_entry_input_frame(void)
{
  int value;
  int player;
  char *name;
  uint score;
  int rank;
  char c;
  
  if ((g_game_input & 0x10000) != 0) {
    name_entry_end();
    g_scene_state = 0x11;
    return;
  }
  value = 0x28 - (uint)get_scene_timer_ticks() / 0xf0;
  if (g_name_entry_p1_pending != 0) {
    player = 0;
    score = g_players[0].total_score;
    name = g_name_entry_p1_name;
    bga_draw_layer_frame(&g_bga_scene,0x168,0x25);
  }
  else if (g_name_entry_p2_pending != 0) {
    player = 1;
    score = g_players[1].total_score;
    name = g_name_entry_p2_name;
    bga_draw_layer_frame(&g_bga_scene,0x20e,0x26);
  }
#ifndef PIU_ORIGINAL
  else {
    /* never reached (the intro frame leaves the scene when nobody is pending): the original reads player and
       name uninitialised, and its compiler happens to load both from the slot of value */
    player = value;
    name = (char *)(intptr_t)value;
    score = 0;
  }
#endif
  rank = find_highscore_rank(score);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,2);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,7);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,10);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x22);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x23);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x25);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x26);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x29);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0xe3,0x2a);
  bga_draw_layer_frame(&g_bga_scene,0x3c,0x2b);
  bga_draw_layer_frame(&g_bga_scene,0x3c,0x2d);
  if (player == 0) {
    bga_draw_layer_frame(&g_bga_scene,0,0xc);
  }
  else if (player == 1) {
    bga_draw_layer_frame(&g_bga_scene,0,0xd);
  }
  if (g_name_wheel_scroll_enabled != 0) {
    name_entry_draw_wheel(g_wheel_scroll_direction,g_ranking_sub_frame);
  }
  else {
    name_entry_draw_wheel(0,g_ranking_sub_frame);
  }
  if (g_wheel_scroll_direction == 1) {
    bga_draw_layer_frame(&g_bga_scene,(int)(g_ranking_sub_frame * 1.5 + 11.0),0x2f);
  }
  else {
    bga_draw_layer_frame(&g_bga_scene,0xb,0x2f);
  }
  if (g_wheel_scroll_direction == 2) {
    bga_draw_layer_frame(&g_bga_scene,(int)(g_ranking_sub_frame * 1.5 + 11.0),0x30);
  }
  else {
    bga_draw_layer_frame(&g_bga_scene,0xb,0x30);
  }
  name[g_name_entry_cursor] = g_big_font_charset[g_name_wheel_index];
  glColor4f(1.0f,1.0f,1.0f,0.5f);
  glPushMatrix();
  glScalef(1.5f,1.5f,1.0f);
  big_font_printf_20px(44.0f,44.0f,g_str__02d,rank + 1);
  big_font_printf_24px(103.0f,44.0f,g_str__c_c_c_c,(byte)name[0],(byte)name[1],(byte)name[2],(byte)name[3]);
  if (g_ranking_frame % 0x3c > 0x1e) {
    big_font_printf_24px(103.0f,42.0f,g_str__c_c_c_c,
                         (char)((g_name_entry_cursor == 0) ? '_' : ' '),
                         (char)((g_name_entry_cursor == 1) ? '_' : ' '),
                         (char)((g_name_entry_cursor == 2) ? '_' : ' '),
                         (char)((g_name_entry_cursor == 3) ? '_' : ' '));
  }
  big_font_printf_20px(218.0f,44.0f,g_str__07d,score);
  glPopMatrix();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  draw_two_digit_number_font4(600,0x1a8,value);
  if ((g_wheel_scroll_direction != 0) && (g_ranking_sub_frame >= 0x14)) {
    g_wheel_scroll_direction = 0;
  }
  if (((player == 0) && ((g_game_input & 1) != 0)) || ((player == 1) && ((g_game_input & 0x100) != 0))) {
    g_wheel_scroll_direction = 2;
    g_ranking_sub_frame = 0;
    g_name_wheel_repeat = 0;
    g_name_wheel_index--;
    if (g_name_wheel_index < 0) {
      g_name_wheel_index += 0x3a;
    }
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
  }
  if (((player == 0) && ((g_game_input & 2) != 0)) || ((player == 1) && ((g_game_input & 0x200) != 0))) {
    g_wheel_scroll_direction = 1;
    g_ranking_sub_frame = 0;
    g_name_wheel_repeat = 0;
    g_name_wheel_index++;
    if (g_name_wheel_index > 0x3a) {
      g_name_wheel_index -= 0x3a;
    }
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
  }
  if (((player == 0) && ((g_game_input_stat & 1) != 0)) || ((player == 1) && ((g_game_input_stat & 0x100) != 0))) {
    if ((g_ranking_sub_frame > 0x1e) || ((g_name_wheel_repeat != 0) && (g_ranking_sub_frame > 0x14))) {
      g_wheel_scroll_direction = 2;
      g_ranking_sub_frame = 0;
      g_name_wheel_repeat = 1;
      g_name_wheel_index--;
      if (g_name_wheel_index < 0) {
        g_name_wheel_index += 0x3a;
      }
      if (g_wave_sound_buffers[0x10] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[0x10]->lpVtbl->Stop(g_wave_sound_buffers[0x10]);
        g_wave_sound_buffers[0x10]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x10],0);
        g_wave_sound_buffers[0x10]->lpVtbl->Play(g_wave_sound_buffers[0x10],0,0,0);
      }
    }
  }
  if (((player == 0) && ((g_game_input_stat & 2) != 0)) || ((player == 1) && ((g_game_input_stat & 0x200) != 0))) {
    if ((g_ranking_sub_frame > 0x1e) || ((g_name_wheel_repeat != 0) && (g_ranking_sub_frame > 0x14))) {
      g_ranking_sub_frame = 0;
      g_wheel_scroll_direction = 1;
      g_name_wheel_repeat = 1;
      g_name_wheel_index++;
      if (g_name_wheel_index >= 0x3a) {
        g_name_wheel_index -= 0x3a;
      }
      if (g_wave_sound_buffers[0x10] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[0x10]->lpVtbl->Stop(g_wave_sound_buffers[0x10]);
        g_wave_sound_buffers[0x10]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x10],0);
        g_wave_sound_buffers[0x10]->lpVtbl->Play(g_wave_sound_buffers[0x10],0,0,0);
      }
    }
  }
  if (((player == 0) && ((g_game_input & 4) != 0)) || ((player == 1) && ((g_game_input & 0x400) != 0))) {
    c = g_big_font_charset[g_name_wheel_index];
    if (c == '\x01') {
      if (g_name_entry_cursor > 0) {
        name[g_name_entry_cursor] = ' ';
        g_name_entry_cursor--;
      }
    }
    else if (c == '\0') {
      value = 0;
    }
    else {
      g_name_entry_cursor++;
    }
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
  }
  if (value <= 0) {
    if (g_name_entry_cursor < 4) {
      name[g_name_entry_cursor] = ' ';
    }
    if ((name[0] == ' ') && (name[1] == ' ') && (name[2] == ' ') && (name[3] == ' ')) {
      name[0] = 'P';
      name[1] = 'U';
      name[2] = 'M';
      name[3] = 'P';
    }
    insert_highscore(score,name);
    if (g_name_entry_p1_pending != 0) {
      g_ranking_frame = 0;
      g_ranking_sub_frame = 0;
      g_name_entry_cursor = 0;
      g_name_wheel_index = 0;
      g_name_entry_p1_pending = 0;
      reset_scene_timer();
      g_scene_state = 0x1c;
    }
    else if (g_name_entry_p2_pending != 0) {
      g_name_entry_p2_pending = 0;
      g_scene_state = 0x1e;
    }
    if (g_wave_sound_buffers[2] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[2]->lpVtbl->Stop(g_wave_sound_buffers[2]);
      g_wave_sound_buffers[2]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[2],0);
      g_wave_sound_buffers[2]->lpVtbl->Play(g_wave_sound_buffers[2],0,0,0);
    }
  }
  if (g_name_entry_cursor >= 4) {
    g_name_wheel_index = 0x39;
    g_name_wheel_scroll_enabled = 0;
  }
  else {
    g_name_wheel_scroll_enabled = 1;
  }
  if (music_poll_complete() == 1) {
    music_stop();
    music_play();
  }
  g_ranking_frame++;
  if (g_name_wheel_repeat != 0) {
    g_ranking_sub_frame += 2;
  }
  else {
    g_ranking_sub_frame++;
  }
  return;
}

/* 0x00408550 */
void name_entry_end(void)
{
  music_stop();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  g_scene_state = 0x17;
  return;
}
