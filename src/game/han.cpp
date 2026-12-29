/* han.c: Hangul/ASCII bitmap text printer (CHAN)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static BYTE g_hangul_glyph_buffer[32];
static byte g_han_char_bytes[2];  /* draw_text_string: lead byte to [1] (0x406836), trail byte to [0] (0x406845); never read back */

/* 0x00406550 (constructor), 0x00406560 (scalar deleting destructor: made by the compiler), 0x00406580 (destructor) */
Han::Han()
{
}

Han::~Han()
{
}

/* 0x00406590 */
ushort Han::hangul_ks_to_johab(ushort ks_code)
{
  int hi = ks_code >> 8;
  return g_ks_to_johab[(short)((ks_code & 0xff) + 0xbebf + (hi * 0x30 - hi) * 2)];
}

/* 0x004065c0 */
void Han::bitmap_font_draw_ascii(float x,float y,char ch)
{
  int col;
  byte bits;
  byte *glyph;
  int row;
  
  glyph = g_ascii_font_8x16 + ch * 0x10;
  glBegin(0);
  row = 0;
  do {
    bits = *glyph;
    glyph = glyph + 1;
    col = 0;
    do {
      if ((bits & 0x80) != 0) {
        glVertex2f((float)col + x,y + 16.0f - (float)row);
      }
      bits = bits * '\x02';
      col = col + 1;
    } while (col < 8);
    row = row + 1;
  } while (row < 0x10);
  glEnd();
  return;
}

/* 0x00406640 */
/* 0x00406640 */
void Han::bitmap_font_draw_hangul_johab(float x,float y,ushort ks_code)
{
  ushort johab;
  byte initial_idx;
  byte vowel_idx;
  byte final_idx;
  byte initial_set;
  byte vowel_set;
  byte final_set;
  int i;
  int row;
  int col;
  int bit;
  byte *glyph;
  byte bits;
  int a;

  johab = this->hangul_ks_to_johab(ks_code);
  initial_idx = (johab >> 10) & 0x1f;
  vowel_idx = (johab >> 5) & 0x1f;
  final_idx = johab & 0x1f;
  initial_idx = g_johab_initial_index[initial_idx];
  vowel_idx = g_johab_vowel_index[vowel_idx];
  final_idx = g_johab_final_index[final_idx];
  if (final_idx != 0) {
    initial_set = g_hangul_initial_set_with_final[vowel_idx];
  }
  else {
    initial_set = g_hangul_initial_set_no_final[vowel_idx];
  }
  if (initial_idx == 0 || initial_idx == 1 || initial_idx == 0x10) {
    a = 0;
  }
  else {
    a = 1;
  }
  vowel_set = (final_idx ? 2 : 0) + a;
  final_set = g_hangul_final_set[vowel_idx];
  if (initial_idx != 0) {
    memcpy(g_hangul_glyph_buffer,g_hangul_initial_glyphs + (initial_idx + initial_set * 0x14) * 0x20,0x20);
  }
  else {
    memset(g_hangul_glyph_buffer,0,0x20);
  }
  if (vowel_idx != 0) {
    for (i = 0; i < 0x20; i++) {
      g_hangul_glyph_buffer[i] |= g_hangul_vowel_glyphs[(vowel_idx + vowel_set * 0x16) * 0x20 + i];
    }
  }
  if (final_idx != 0) {
    for (i = 0; i < 0x20; i++) {
      g_hangul_glyph_buffer[i] = g_hangul_glyph_buffer[i] | g_hangul_final_glyphs[(final_idx + final_set * 0x1c) * 0x20 + i];
    }
  }
  glyph = g_hangul_glyph_buffer;
  glBegin(0);
  for (row = 0; row < 0x10; row++) {
    for (col = 0; col < 2; col++) {
      bits = *glyph++;
      for (bit = 0; bit < 8; bit++) {
        if (bits & 0x80) {
          glVertex2f((float)(col * 8) + bit + x,y + 16.0f - row);
        }
        bits <<= 1;
      }
    }
  }
  glEnd();
  return;
}

/* 0x00406820 */
/* 0x00406820 */
void Han::draw_text_string(float x,float y,char *text)
{
  while (*text != 0) {
    if (*text & 0x80) {
      g_han_char_bytes[1] = *text++;
 g_han_char_bytes[0] = *text++;
 (this)->bitmap_font_draw_hangul_johab(x,y,(g_han_char_bytes[1] << 8) + g_han_char_bytes[0]);
      x = x + 16.0f;
    }
    else {
      (this)->bitmap_font_draw_ascii(x,y,*text);
      x = x + 8.0f;
      text++;
    }
  }
  return;
}

/* 0x004068a0 */
void draw_text_printf(Han *han,float x,float y,char *fmt,...)
{
  char text [128];
  va_list args;
  
  glDisable(0xde1);
  va_start(args,fmt);
  vsprintf(text,fmt,args);
  va_end(args);
  (han)->draw_text_string(x,y,text);
  glEnable(0xde1);
  return;
}
