/* big_font.c: 24/20 px big font
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_big_font_20px_buffer[4096];
static char g_big_font_24px_buffer[4096];

/* 0x00406910 */
int big_font_char_index(int ch)
{
  int i;
  
  i = 0;
  do {
    if (ch == g_big_font_charset[i]) {
      return i;
    }
    i = i + 1;
  } while (i < 0x3a);
  return i;
}

/* 0x00406930 */
int big_font_glyph_row_px(int index)
{
  return (int)g_big_font_glyph_row[index] << 6;
}

/* 0x00406940 */
int big_font_glyph_col_px(int index)
{
  return (int)g_big_font_glyph_col[index] << 6;
}

/* 0x00406950 */
void big_font_draw_glyph(float x,float y,int ch)
{
  float u0;
  float u1;
  float v0;
  float v1;
  float row;
  float col;
  int index;

  index = big_font_char_index(ch);
  switch (index / 16) {
  case 1:
    tm_bind_texture(g_big_font_textures[1]);
    break;
  case 2:
    tm_bind_texture(g_big_font_textures[2]);
    break;
  case 3:
    tm_bind_texture(g_big_font_textures[3]);
    break;
  default:
    tm_bind_texture(g_big_font_textures[0]);
    break;
  }
  if (index == 0x3a) {
    return;
  }
  row = (float)big_font_glyph_row_px(index);
  col = (float)big_font_glyph_col_px(index);
  u1 = (row + 64.0f) * 0.00390625f;
  v1 = (col + 64.0f) * 0.00390625f;
  u0 = row * 0.00390625f;
  v0 = col * 0.00390625f;
  glBegin(7);
  glTexCoord2f(u0,v0);
  glVertex2f(x,y + 34.0f);
  glTexCoord2f(u0,v1);
  glVertex2f(x,y);
  glTexCoord2f(u1,v1);
  glVertex2f(x + 34.0f,y);
  glTexCoord2f(u1,v0);
  glVertex2f(x + 34.0f,y + 34.0f);
  glEnd();
  return;
}

/* 0x00406aa0 */
void big_font_draw_glyph_centered(float x,float y,int ch)
{
  float u0;
  float u1;
  float v0;
  float v1;
  float row;
  float col;
  int index;

  index = big_font_char_index(ch);
  switch (index / 16) {
  case 1:
    tm_bind_texture(g_big_font_textures[1]);
    break;
  case 2:
    tm_bind_texture(g_big_font_textures[2]);
    break;
  case 3:
    tm_bind_texture(g_big_font_textures[3]);
    break;
  default:
    tm_bind_texture(g_big_font_textures[0]);
    break;
  }
  if (index == 0x3a) {
    return;
  }
  row = (float)big_font_glyph_row_px(index);
  col = (float)big_font_glyph_col_px(index);
  u1 = (row + 64.0f) * 0.00390625f;
  v1 = (col + 64.0f) * 0.00390625f;
  u0 = row * 0.00390625f;
  v0 = col * 0.00390625f;
  glBegin(7);
  glTexCoord2f(u0,v0);
  glVertex2f(x - 17.0f,y + 17.0f);
  glTexCoord2f(u0,v1);
  glVertex2f(x - 17.0f,y - 17.0f);
  glTexCoord2f(u1,v1);
  glVertex2f(x + 17.0f,y - 17.0f);
  glTexCoord2f(u1,v0);
  glVertex2f(x + 17.0f,y + 17.0f);
  glEnd();
  return;
}

/* 0x00406c00 */
int big_font_printf_24px(float x,float y,char *fmt,...)
{
  int i;
  va_list args;

  i = 0;
  va_start(args,fmt);
  vsprintf(g_big_font_24px_buffer,fmt,args);
  va_end(args);
  while (g_big_font_24px_buffer[i] != '\0') {
    big_font_draw_glyph(x,y,(int)g_big_font_24px_buffer[i++]);
    x = x + 24.0f;
  }
  return i;
}

/* 0x00406c60 */
int big_font_printf_20px(float x,float y,char *fmt,...)
{
  int i;
  va_list args;

  i = 0;
  va_start(args,fmt);
  vsprintf(g_big_font_20px_buffer,fmt,args);
  va_end(args);
  while (g_big_font_20px_buffer[i] != '\0') {
    big_font_draw_glyph(x,y,(int)g_big_font_20px_buffer[i++]);
    x = x + 20.0f;
  }
  return i;
}
