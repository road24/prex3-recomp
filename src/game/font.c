/* font.c: TGA font, lines, rectangles, GL extension check
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_bga_00_dat[11] = "bga\\00.dat";  /* 0x0043ace4 string */
static char g_font_printf_buffer[4096];
/* used by other files too: declared in piu32.h */
int g_font_texture;  /* 0x00ed2090 */

/* 0x00406170 */
void load_bga00_and_font(void)
{
  tm_set_load_tag(1);
  g_current_res_pack = res_load(g_str_bga_00_dat);
  g_font_texture = tm_load_texture(g_str_font_tga);
  res_unload(g_current_res_pack);
  return;
}

/* 0x004061b0 */
void font_tga_draw_glyph(int x,int y,int ch)
{
  float s;
  float t;
  int idx;

  if (ch > 0x20 && ch <= 0x7f) {
    idx = ch - 0x20;
    s = (float)(idx % 32) * 0.03125f;
    t = (float)(idx / 32) * 0.05859375f;
    glBegin(7);
    glTexCoord2f(s,t);
    glVertex2i(x,y + 0xf);
    glTexCoord2f(s,t + 0.05859375f);
    glVertex2i(x,y);
    glTexCoord2f(s + 0.03125f,t + 0.05859375f);
    glVertex2i(x + 8,y);
    glTexCoord2f(s + 0.03125f,t);
    glVertex2i(x + 8,y + 0xf);
    glEnd();
  }
  return;
}

/* 0x004062b0 */
int font_printf_8px(int x,int y,char *fmt,...)
{
  char ch;
  int length;
  va_list args;
  
  length = 0;
  va_start(args,fmt);
  vsprintf(g_font_printf_buffer,fmt,args);
  va_end(args);
  tm_bind_texture(g_font_texture);
  ch = g_font_printf_buffer[0];
  while (ch != '\0') {
    length = length + 1;
    font_tga_draw_glyph(x,y,(int)ch);
    x = x + 8;
    ch = g_font_printf_buffer[length];
  }
  return length;
}

/* 0x00406310 */
void draw_line(float x1,float y1,float x2,float y2)
{
  glPushMatrix();
  glDisable(0xde1);
  glBegin(1);
  glVertex2f(x1,y1);
  glVertex2f(x2,y2);
  glEnd();
  glEnable(0xde1);
                    /* WARNING: Could not recover jumptable at 0x0040635a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x00406360 */
void draw_solid_rect(float x1,float y1,float x2,float y2)
{
  glPushMatrix();
  glDisable(0xde1);
  glBegin(7);
  glVertex2f(x1,y1);
  glVertex2f(x2,y1);
  glVertex2f(x2,y2);
  glVertex2f(x1,y2);
  glEnd();
  glEnable(0xde1);
                    /* WARNING: Could not recover jumptable at 0x004063b8. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x004063c0 */
void draw_screen_test_grid(void)
{
  int i;

  glColor4f(1.0f,1.0f,1.0f,1.0f);
  for (i = 0; i < 0x280; i += 0x10) {
    draw_line((float)i,0.0f,(float)i,480.0f);
  }
  for (i = 0; i < 0x1e0; i += 0x10) {
    draw_line(0.0f,(float)i,640.0f,(float)i);
  }
  draw_line(0.0f,0.0f,639.0f,0.0f);
  draw_line(0.0f,1.0f,639.0f,1.0f);
  draw_line(0.0f,478.0f,640.0f,478.0f);
  draw_line(0.0f,479.0f,640.0f,479.0f);
  draw_line(0.0f,0.0f,0.0f,479.0f);
  draw_line(1.0f,0.0f,1.0f,479.0f);
  draw_line(638.0f,0.0f,638.0f,479.0f);
  draw_line(639.0f,0.0f,639.0f,479.0f);
  return;
}

/* 0x004064f0 */
int gl_has_extension(char *name)
{
  char *ext;
  byte *s;
  char delim[2] = " ";

  s = glGetString(0x1f03);
  ext = strtok((char *)s,delim);
  while (ext != (char *)0x0) {
    if (strcmpi(ext,name) == 0) {
      return 1;
    }
    ext = strtok((char *)0x0,delim);
  }
  return 0;
}
