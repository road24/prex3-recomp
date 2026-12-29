/* highscore.c: high score table and screens
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_BGA_084_DAT[12] = "BGA\\084.DAT";  /* 0x0043fe74 string */
static char g_str__08d[5] = "%08d";  /* 0x0043fe80 char[5] */
static char g_str__2d[5] = " %2d";  /* 0x0043fe88 char[5] */
static uint *g_highscore_view_scores;
static char *g_highscore_view_names[20];
/* used by other files too: declared in piu32.h */
int g_ranking_frame;  /* 0x00ed30dc */

/* 0x00405650 */
void insert_highscore(uint score,char *name)
{
  int i;
  int rank;
  char *names [20];
  
  for (i = 0; i < 4; i++) {
    if (name[i] == '\0') {
      name[i] = ' ';
    }
  }
  /* rebuild: pointers to the 20 four-byte names (the original stored the
     addresses through an int view, i + &g_eeprom_image + 0x798) */
  for (i = 0; i < 20; i++) {
    names[i] = g_eeprom_image.highscore_names[i];
  }
  for (i = 0; i < 0x14; i++) {
    if (g_eeprom_image.highscore_scores[i] < score) {
      /* the original reuses the search counter for the shift loop below: that is what keeps
         the rank in its own register */
      rank = i;
      if ((rank >= 0) && (rank < 0x14)) {
        for (i = 0x13; i >= rank; i--) {
          if (i + 1 < 0x14) {
            g_eeprom_image.highscore_scores[i + 1] = g_eeprom_image.highscore_scores[i];
            strncpy(names[i + 1],names[i],4);
          }
        }
        g_eeprom_image.highscore_scores[rank] = score;
        strncpy(names[rank],name,4);
      }
      return;
    }
  }
  return;
}

/* 0x00405700 */
void set_highscore_entry(int rank,uint score,char *name)
{
  int i;
  char *name_ptrs [20];
  
  /* rebuild: pointers to the 20 four-byte names (see insert_highscore) */
  for (i = 0; i < 20; i++) {
    name_ptrs[i] = g_eeprom_image.highscore_names[i];
  }
  g_eeprom_image.highscore_scores[rank] = score;
  strncpy((char *)name_ptrs[rank],name,4);
  return;
}

/* 0x00408580 */
void highscore_screen_init(void)
{
  int coin_units;
  int off;
  
  music_stop();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  coin_units = get_coin_units_or_free();
  if (coin_units != 0) {
    g_scene_state = 10;
    return;
  }
  pump_set_dir(0);
  bga_load(&g_bga_scene,g_str_BGA_084_DAT);
  pump_set_dir(0);
  g_big_font_textures[0] = tm_load_texture(g_str_FONT1_TGA);
  g_big_font_textures[1] = tm_load_texture(g_str_FONT2_TGA);
  g_big_font_textures[2] = tm_load_texture(g_str_FONT3_TGA);
  g_big_font_textures[3] = tm_load_texture(g_str_FONT4_TGA);
  g_highscore_view_scores = g_eeprom_image.highscore_scores;
  /* rebuild: pointers to the 20 four-byte names (see insert_highscore) */
#ifdef PIU_ORIGINAL
  for (off = 0; off < 0x50; off += 4) {
    *(char **)((char *)g_highscore_view_names + off) = (char *)g_eeprom_image.highscore_names + off;
  }
#else
  /* port: the original steps 4 bytes per pointer, which overlaps them where a pointer is 8 bytes */
  for (off = 0; off < 20; off++) {
    g_highscore_view_names[off] = (char *)g_eeprom_image.highscore_names[off];
  }
#endif
  g_ranking_sub_frame = 0;
  g_ranking_frame = 0;
  bga_set_color_alpha_scale(1.0,1.0);
  g_scene_state = 0x20;
  return;
}

/* 0x00408660 */
void highscore_screen_fadein_frame(void)
{
  int i;
  float y;
  
  if (get_coin_units_or_free() != 0) {
    g_scene_state = 10;
    return;
  }
  if ((g_game_input & 0x10000) != 0) {
    highscore_screen_end();
    g_scene_state = 0x11;
    return;
  }
  bga_draw_frame(&g_bga_scene,g_ranking_frame);
  glColor3f(1.0,1.0,1.0);
  if (g_ranking_frame > 0x4e) {
    for (i = 0; i < 8; i++) {
      if (g_ranking_frame - 0x4e > i * 5) {
        glColor4f(1.0,1.0,1.0,(float)(g_ranking_frame - i * 5 - 0x4e) * 0.06667f);
        y = 480.0f - (float)(i * 0x30) - 132.0f;
        big_font_printf_24px(25.0,y,g_str__2d,i + 1);
        big_font_printf_24px(135.0,y,g_str__c_c_c_c,(byte)g_highscore_view_names[i][0],(byte)g_highscore_view_names[i][1],(byte)g_highscore_view_names[i][2],(byte)g_highscore_view_names[i][3]);
        big_font_printf_24px(385.0,y,g_str__08d,g_highscore_view_scores[i]);
      }
    }
  }
  g_ranking_sub_frame = g_ranking_sub_frame + 1;
  g_ranking_frame = g_ranking_frame + 1;
  if (g_ranking_sub_frame >= 0x85) {
    g_scene_state = 0x21;
    g_ranking_sub_frame = 0;
    g_ranking_frame = 0;
  }
  return;
}

/* 0x004087e0 */
void highscore_screen_scroll_frame(void)
{
  int i;
  int start;
  int j;
  float y;
  float a;
  
  if (get_coin_units_or_free() != 0) {
    g_scene_state = 10;
    return;
  }
  if ((g_game_input & 0x10000) != 0) {
    highscore_screen_end();
    g_scene_state = 0x11;
    return;
  }
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x3b + 0x85,2);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x78 + 0x85,3);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x78 + 0x85,4);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x78 + 0x85,5);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x78 + 0x85,6);
  bga_draw_layer_frame(&g_bga_scene,g_ranking_frame % 0x78 + 0x85,7);
  if (g_ranking_frame >= 900) {
    if (g_ranking_frame == 900) {
      g_ranking_sub_frame = 0;
    }
    a = 1.0f - (float)g_ranking_sub_frame * 0.033333335f;
    bga_set_color_alpha_scale(a,a);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_ranking_sub_frame * 0.033333335f);
    if (g_ranking_sub_frame > 0x1e) {
      g_ranking_sub_frame = 0;
      g_ranking_frame = 0;
      g_scene_state = 0x22;
      return;
    }
  }
  else {
    glColor3f(1.0,1.0,1.0);
  }
  if (g_ranking_frame > 0x78) {
    start = (g_ranking_frame - 0x78) / 0x30;
    if (start >= 0xc) {
      start = 0xc;
    }
  }
  else {
    start = 0;
  }
  j = 0;
  for (i = start; i < start + 10; i++) {
    if (i == 0x14) break;
    glPushMatrix();
    if (g_ranking_frame < 0x78) {
      y = (float)(j * -0x30);
    }
    else if (start == 0xc) {
      y = (float)((0xc - i) * 0x30);
    }
    else {
      y = (float)((g_ranking_frame - 0x78) % 0x30 + (start - i) * 0x30);
    }
    glTranslatef(0.0,y,0.0);
    if (g_ranking_frame < 900) {
      if (48.0f >= y && y > 0.0f) {
        y = (48.0f - y) * 0.020833334f;
        glColor4f(y,y,y,y);
        bga_set_color_alpha_scale(y,y);
      }
      else {
        glColor3f(1.0,1.0,1.0);
        bga_set_color_alpha_scale(1.0,1.0);
      }
    }
    bga_draw_layer_frame(&g_bga_scene,0x85,0x12);
    big_font_printf_24px(25.0,348.0,g_str__2d,i + 1);
    big_font_printf_24px(135.0,348.0,g_str__c_c_c_c,(byte)g_highscore_view_names[i][0],(byte)g_highscore_view_names[i][1],(byte)g_highscore_view_names[i][2],(byte)g_highscore_view_names[i][3]);
    big_font_printf_24px(385.0,348.0,g_str__08d,g_highscore_view_scores[i]);
    glPopMatrix();
    j++;
  }
  g_ranking_sub_frame = g_ranking_sub_frame + 1;
  g_ranking_frame = g_ranking_frame + 1;
  return;
}

/* 0x00408b90 */
void highscore_screen_end(void)
{
  music_stop();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  g_scene_state = 0;
  return;
}
