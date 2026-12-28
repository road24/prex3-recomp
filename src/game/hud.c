/* hud.c: mode/stage icons, combo and number drawing
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* 0x00409580 */
void __cdecl draw_icon_frame_at(int x,int y,int icon)
{
  glTranslatef((float)x,(float)y,0.0);
  draw_textured_frame_quad(g_sprite_arrow541.frames + icon);
  glTranslatef((float)-x,(float)-y,0.0);
  return;
}

/* 0x004095f0 */
void __cdecl draw_mode_and_stage_icons(void)
{
  glColor3f(1.0f,1.0f,1.0f);
  if ((g_game_flags & 1) != 0) {
    if (g_scene_state != 0x24 && g_scene_state != 0x25 && g_scene_state != 0x26 && (g_mode_flags & 0x400) == 0) {
      if (g_select_channel == 0) {
        draw_icon_frame_at(0xe,0x129,0x1f);
      }
      if (g_select_channel == 1) {
        draw_icon_frame_at(0xe,0x129,0x20);
      }
      if (g_select_channel == 2) {
        draw_icon_frame_at(0xe,0x129,0x21);
      }
    }
    if ((g_mode_flags & 0x400) == 0 || g_scene_state != 0xf) {
      draw_icon_frame_at(0xe,0x109,0x24);
      if (g_select_channel == 7) {
        glColor3f(1.0f,0.0f,0.0f);
      }
      else {
        glColor3f(1.0f,1.0f,1.0f);
      }
      draw_icon_frame_at(0xe,0xe9,0x22);
      glColor3f(1.0f,1.0f,1.0f);
      draw_icon_frame_at(0xe,0xc9,0x23);
      draw_icon_frame_at(0xe,0xa9,0x25);
      draw_icon_frame_at(0xe,0x89,0x26);
    }
  }
  if ((g_game_flags & 2) != 0) {
    if (g_scene_state != 0x24 && g_scene_state != 0x25 && g_scene_state != 0x26 && (g_p2_mode_flags & 0x400) == 0) {
      if (g_select_channel == 0) {
        draw_icon_frame_at(0x252,0x129,0x1f);
      }
      if (g_select_channel == 1) {
        draw_icon_frame_at(0x252,0x129,0x20);
      }
      if (g_select_channel == 2) {
        draw_icon_frame_at(0x252,0x129,0x21);
      }
    }
    if ((g_p2_mode_flags & 0x400) == 0 || g_scene_state != 0xf) {
      draw_icon_frame_at(0x252,0x109,0x24);
      if (g_select_channel == 7) {
        glColor3f(1.0f,0.0f,0.0f);
      }
      else {
        glColor3f(1.0f,1.0f,1.0f);
      }
      draw_icon_frame_at(0x252,0xe9,0x22);
      glColor3f(1.0f,1.0f,1.0f);
      draw_icon_frame_at(0x252,0xc9,0x23);
      draw_icon_frame_at(0x252,0xa9,0x25);
      draw_icon_frame_at(0x252,0x89,0x26);
    }
  }
  if ((((g_game_flags & 0xa80) == 0) || ((g_game_flags & 2) == 0)) &&
     (((g_mode_flags & 0x400) == 0 || (g_scene_state != 0xf)))) {
    if ((g_mode_flags & 2) != 0) {
      draw_icon_frame_at(0xe,0x109,7);
    }
    if ((g_mode_flags & 4) != 0) {
      draw_icon_frame_at(0xe,0x109,8);
    }
    if ((g_mode_flags & 8) != 0) {
      draw_icon_frame_at(0xe,0x109,9);
    }
    if ((g_mode_flags & 0x200) != 0) {
      draw_icon_frame_at(0xe,0x109,0xc);
    }
    if ((g_mode_flags & 0x40) != 0) {
      draw_icon_frame_at(0xe,0xe9,10);
    }
    if ((g_mode_flags & 0x20) != 0) {
      draw_icon_frame_at(0xe,0xc9,0xb);
    }
    if ((g_mode_flags & 0x10) != 0) {
      draw_icon_frame_at(0xe,0xa9,0xd);
    }
    if ((g_mode_flags & 0x80) != 0) {
      draw_icon_frame_at(0xe,0x89,0xe);
    }
  }
  if (((g_game_flags & 0xa80) == 0) || ((g_game_flags & 1) == 0)) {
    if (((g_p2_mode_flags & 0x400) == 0) || (g_scene_state != 0xf)) {
      if ((g_p2_mode_flags & 2) != 0) {
        draw_icon_frame_at(0x252,0x109,7);
      }
      if ((g_p2_mode_flags & 4) != 0) {
        draw_icon_frame_at(0x252,0x109,8);
      }
      if ((g_p2_mode_flags & 8) != 0) {
        draw_icon_frame_at(0x252,0x109,9);
      }
      if ((g_p2_mode_flags & 0x200) != 0) {
        draw_icon_frame_at(0x252,0x109,0xc);
      }
      if ((g_p2_mode_flags & 0x40) != 0) {
        draw_icon_frame_at(0x252,0xe9,10);
      }
      if ((g_p2_mode_flags & 0x20) != 0) {
        draw_icon_frame_at(0x252,0xc9,0xb);
      }
      if ((g_p2_mode_flags & 0x10) != 0) {
        draw_icon_frame_at(0x252,0xa9,0xd);
      }
      if ((g_p2_mode_flags & 0x80) != 0) {
        draw_icon_frame_at(0x252,0x89,0xe);
      }
    }
  }
  if (g_scene_state == 0xf) {
    switch(g_stage_number) {
    case 0:
      if (g_eeprom_image.event_mode == 1) {
      glPushMatrix();
      if ((g_game_flags & 0x80) != 0) {
        glTranslatef(-190.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_m05,0.0f);
      }
      else {
        if ((g_game_flags & 0xa80) != 0) {
          glTranslatef(-279.0f,0.0f,0.0f);
        }
        sp_draw_sprite(&g_sprite_m05,0.0f);
      }
      }
      else {
      glPushMatrix();
      if ((g_game_flags & 0x80) != 0) {
        glTranslatef(-190.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_m01,0.0f);
      }
      else {
        if ((g_game_flags & 0xa80) != 0) {
          glTranslatef(-279.0f,0.0f,0.0f);
        }
        sp_draw_sprite(&g_sprite_m01,0.0f);
      }
      }
      break;
    case 1:
      glPushMatrix();
      if ((g_game_flags & 0x80) != 0) {
        glTranslatef(-190.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_m02,0.0f);
      }
      else {
        if ((g_game_flags & 0xa80) != 0) {
          glTranslatef(-279.0f,0.0f,0.0f);
        }
        sp_draw_sprite(&g_sprite_m02,0.0f);
      }
      break;
    case 2:
      glPushMatrix();
      if ((g_game_flags & 0x80) != 0) {
        glTranslatef(-190.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_m04,0.0f);
      }
      else {
        if ((g_game_flags & 0xa80) != 0) {
          glTranslatef(-279.0f,0.0f,0.0f);
        }
        sp_draw_sprite(&g_sprite_m04,0.0f);
      }
      break;
    case 3:
      glPushMatrix();
      if ((g_game_flags & 0x80) != 0) {
        glTranslatef(-190.0f,0.0f,0.0f);
        sp_draw_sprite(&g_sprite_m05,0.0f);
      }
      else {
        if ((g_game_flags & 0xa80) != 0) {
          glTranslatef(-279.0f,0.0f,0.0f);
        }
        sp_draw_sprite(&g_sprite_m05,0.0f);
      }
      break;
    default: goto nodraw;
    }
    glPopMatrix();
nodraw:
    if ((g_game_flags & 0x100000) != 0) {
      if (((byte)g_stage_scene_frame & 1) != 0) {
        glColor3f(1.0f,1.0f,0.2f);
      }
      else {
        glColor4f(0.0f,0.0f,0.0f,0.5f);
      }
      glPushMatrix();
      glTranslatef(120.0f,20.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x15);
      glTranslatef(400.0f,0.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x15);
      glPopMatrix();
    }
  }
  return;
}

/* 0x00409c10 */
void __cdecl draw_textured_quad_44x45(int cell)
{
  float s;
  float t;
  float s2;
  float t2;

  s = (float)(cell % 5) * 0.171875f;
  t = (float)(cell / 5) * 0.17578125f + 0.65625f;
  s2 = s + 0.171875f;
  t2 = t + 0.17578125f;
  glBegin(7);
  glTexCoord2f(s,t);
  glVertex2i(0,0x2d);
  glTexCoord2f(s,t2);
  glVertex2i(0,0);
  glTexCoord2f(s2,t2);
  glVertex2i(0x2c,0);
  glTexCoord2f(s2,t);
  glVertex2i(0x2c,0x2d);
  glEnd();
  return;
}

/* 0x00409cd0 */
void __cdecl combo_draw(int combo)
{
  int i;
  int n;
  tm_bind_texture(g_dec00_texture);
  glTranslatef(24.0f,0.0f,0.0f);
  glScalef(1.1f,1.1f,1.0f);
  n = combo;
  for (i = 0; i < 3; i++) {
    draw_textured_quad_44x45(n % 10);
    n /= 10;
    glTranslatef(-40.0f,0.0f,0.0f);
  }
  return;
}

/* 0x00409d40 */
void __cdecl draw_number_digits(int x,int y,int value,int digits)
{
  tm_bind_texture(g_font_texture);
  if (0 < digits) {
    do {
      draw_digit_font_tga(x,y,value % 10);
      x = x + -0x18;
      digits = digits + -1;
      value = value / 10;
    } while (digits != 0);
  }
  return;
}

/* 0x00409d90 */
void __cdecl draw_digit_font_tga(int x,int y,int digit)
{
  float s;
  float t;
  float u;
  float v;

  s = (float)(digit % 8) * 0.125f;
  t = (float)(digit / 8) * 0.12109375f + 0.28515625f;
  u = s + 0.125f;
  v = t + 0.12109375f;
  glBegin(7);
  glTexCoord2f(s,t);
  glVertex2i(x,y + 0x27);
  glTexCoord2f(s,v);
  glVertex2i(x,y);
  glTexCoord2f(u,v);
  glVertex2i(x + 0x24,y);
  glTexCoord2f(u,t);
  glVertex2i(x + 0x24,y + 0x27);
  glEnd();
  return;
}

/* 0x00409e80 */
/* Rewritten from the assembly (0x00409e80-0x00409f5b), when Ghidra still had a
   wrong stack purge for draw_digit_font_tga (fixed 2026-10-05). The original
   reuses the y argument slot for roll. */
void __cdecl draw_number_rolling(int x,int y,int value,int digits,int frame)
{
  int i;
  int settled;    /* digits from the right that show their final value */
  int threshold;  /* frame at which digit i stops rolling: 10 * (i + 1) */
  int roll;       /* rolling digit: frame - 10 * i */

  settled = 0;
  threshold = 0;
  tm_bind_texture(g_font_texture);
  if (0 < digits) {
    roll = frame + 10;
    for (i = 0; i < digits; i++) {
      threshold = threshold + 10;
      roll = roll - 10;
      if (i < settled) {
        draw_digit_font_tga(x,y,value % 10);
      }
      else {
        if (i != settled) {
          return;
        }
        if (frame < threshold) {
          draw_digit_font_tga(x,y,roll % 10);
        }
        else {
          draw_digit_font_tga(x,y,value % 10);
          settled = settled + 1;
        }
      }
      x = x + -0x16;
      value = value / 10;
    }
  }
  return;
}
