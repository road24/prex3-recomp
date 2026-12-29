/* play_draw.c: gameplay drawing: zones, step rows, judgments
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static int g_lightmap_flash_frames[3];
static int g_arrow_anim_frame;
/* used by other files too: declared in piu32.h */
int g_lightmap_block;  /* 0x00ed5098 */
uint g_draw_row;  /* 0x00ed509c */
int g_beat_phase;  /* 0x00ed52cc */
int g_lightmap_prev_block;  /* 0x00ed5300 */
double g_lightmap_block_elapsed;  /* 0x00ed5308 */
int g_judge_windows[8];  /* 0x00ed531c */
int g_row_timer_base_00ed5340;  /* 0x00ed5340 */
uint g_lightmap_row;  /* 0x00ed5348 */
int g_row_timers[20];  /* 0x00ed5350 */
int g_draw_block;  /* 0x00ed53a0 */
double g_block_start_offset[2];  /* 0x00ed53a8 */
byte g_hold_active[10];  /* 0x00ed53cc */
uint g_lightmap_scroll_row;  /* 0x00ed53d8 */
uint g_lightmap_row_base;  /* 0x00ed53dc */
uint g_lightmap_scroll_row_prev;  /* 0x00ed53e0 */
float g_lightmap_row_position;  /* 0x00ed53e4 */
uint g_scroll_row;  /* 0x00ed53e8 */
uint g_judge_row_base;  /* 0x00ed53ec */
uint g_scroll_row_prev;  /* 0x00ed53f0 */
float g_draw_row_position;  /* 0x00ed53f4 */

/* 0x00409fa0 */
void draw_hit_effects(int column_base)
{
  float effect_scale;
  
  if ((g_hold_active[column_base] != 0) && (g_hit_effect_frame[column_base] == 0xc)) {
    g_hit_effect_frame[column_base] = 0;
    g_hold_active[column_base] = 0;
  }
  if ((g_hold_active[column_base + 2] != 0) && (g_hit_effect_frame[column_base + 2] == 0xc)) {
    g_hit_effect_frame[column_base + 2] = 0;
    g_hold_active[column_base + 2] = 0;
  }
  if ((g_hold_active[column_base + 4] != 0) && (g_hit_effect_frame[column_base + 4] == 0xc)) {
    g_hit_effect_frame[column_base + 4] = 0;
    g_hold_active[column_base + 4] = 0;
  }
  if ((g_hold_active[column_base + 3] != 0) && (g_hit_effect_frame[column_base + 3] == 0xc)) {
    g_hit_effect_frame[column_base + 3] = 0;
    g_hold_active[column_base + 3] = 0;
  }
  if ((g_hold_active[column_base + 1] != 0) && (g_hit_effect_frame[column_base + 1] == 0xc)) {
    g_hit_effect_frame[column_base + 1] = 0;
    g_hold_active[column_base + 1] = 0;
  }
  if (g_hit_effect_frame[column_base] < 0x18) {
    g_hit_effect_frame[column_base] = g_hit_effect_frame[column_base] + 1;
  }
  if (g_hit_effect_frame[column_base + 2] < 0x18) {
    g_hit_effect_frame[column_base + 2] = g_hit_effect_frame[column_base + 2] + 1;
  }
  if (g_hit_effect_frame[column_base + 4] < 0x18) {
    g_hit_effect_frame[column_base + 4] = g_hit_effect_frame[column_base + 4] + 1;
  }
  if (g_hit_effect_frame[column_base + 3] < 0x18) {
    g_hit_effect_frame[column_base + 3] = g_hit_effect_frame[column_base + 3] + 1;
  }
  if (g_hit_effect_frame[column_base + 1] < 0x18) {
    g_hit_effect_frame[column_base + 1] = g_hit_effect_frame[column_base + 1] + 1;
  }
  glColor3f(1.0,1.0,1.0);
  glPushMatrix();
  glTranslatef(2.0,5.0,0.0);
  if (g_hit_effect_frame[column_base] < 0x18) {
    if (g_hold_active[column_base] != 0) {
      glBlendFunc(0x302,0x303);
      glTranslatef(-1.0,-1.0,0.0);
      draw_textured_frame_quad(g_sprite_arrow542.frames + g_arrow_anim_frame);
      glTranslatef(1.0,1.0,0.0);
    }
    glBlendFunc(0x302,1);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_hit_effect_frame[column_base] * 0.041666668f);
    glPushMatrix();
    glTranslatef(32.0,32.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-32.0,-32.0,0.0);
    draw_textured_frame_quad(g_sprite_arrowf.frames);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-1.0,-1.0,0.0);
    glTranslatef(27.0,27.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-27.0,-27.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow542.frames + g_arrow_anim_frame);
    glPopMatrix();
    glColor4f(1.0,1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glTranslatef(98.0,0.0,0.0);
  if (g_hit_effect_frame[column_base + 2] < 0x18) {
    if (g_hold_active[column_base + 2] != 0) {
      glBlendFunc(0x302,0x303);
      glTranslatef(-2.0,-3.0,0.0);
      draw_textured_frame_quad(g_sprite_arrow545.frames + g_arrow_anim_frame);
      glTranslatef(2.0,3.0,0.0);
    }
    glBlendFunc(0x302,1);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_hit_effect_frame[column_base + 2] * 0.041666668f);
    glPushMatrix();
    glTranslatef(32.0,32.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 2] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-32.0,-32.0,0.0);
    draw_textured_frame_quad(g_sprite_arrowf.frames + 2);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-2.0,-3.0,0.0);
    glTranslatef(27.0,27.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 2] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-27.0,-27.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow545.frames + g_arrow_anim_frame);
    glPopMatrix();
    glColor4f(1.0,1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glTranslatef(98.0,0.0,0.0);
  if (g_hit_effect_frame[column_base + 4] < 0x18) {
    if (g_hold_active[column_base + 4] != 0) {
      glBlendFunc(0x302,0x303);
      glTranslatef(-2.0,-2.0,0.0);
      draw_textured_frame_quad(g_sprite_arrow544.frames + g_arrow_anim_frame);
      glTranslatef(2.0,2.0,0.0);
    }
    glBlendFunc(0x302,1);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_hit_effect_frame[column_base + 4] * 0.041666668f);
    glPushMatrix();
    glTranslatef(32.0,32.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 4] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-32.0,-32.0,0.0);
    draw_textured_frame_quad(g_sprite_arrowf.frames + 4);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-2.0,-2.0,0.0);
    glTranslatef(27.0,27.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 4] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-27.0,-27.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow544.frames + g_arrow_anim_frame);
    glPopMatrix();
    glColor4f(1.0,1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glTranslatef(-49.0,0.0,0.0);
  if (g_hit_effect_frame[column_base + 3] < 0x18) {
    if (g_hold_active[column_base + 3] != 0) {
      glBlendFunc(0x302,0x303);
      glTranslatef(-4.0,-4.0,0.0);
      draw_textured_frame_quad(g_sprite_arrow543.frames + g_arrow_anim_frame);
      glTranslatef(4.0,4.0,0.0);
    }
    glBlendFunc(0x302,1);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_hit_effect_frame[column_base + 3] * 0.041666668f);
    glPushMatrix();
    glTranslatef(32.0,32.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 3] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-32.0,-32.0,0.0);
    draw_textured_frame_quad(g_sprite_arrowf.frames + 3);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-4.0,-4.0,0.0);
    glTranslatef(27.0,27.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 3] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-27.0,-27.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow543.frames + g_arrow_anim_frame);
    glPopMatrix();
    glColor4f(1.0,1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glTranslatef(-98.0,0.0,0.0);
  if (g_hit_effect_frame[column_base + 1] < 0x18) {
    if (g_hold_active[column_base + 1] != 0) {
      glBlendFunc(0x302,0x303);
      glTranslatef(-2.0,-3.0,0.0);
      draw_textured_frame_quad(g_sprite_arrow541.frames + g_arrow_anim_frame);
      glTranslatef(2.0,3.0,0.0);
    }
    glBlendFunc(0x302,1);
    glColor4f(1.0,1.0,1.0,1.0f - (float)g_hit_effect_frame[column_base + 1] * 0.041666668f);
    glPushMatrix();
    glTranslatef(32.0,32.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 1] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-32.0,-32.0,0.0);
    draw_textured_frame_quad(g_sprite_arrowf.frames + 1);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-2.0,-3.0,0.0);
    glTranslatef(27.0,27.0,0.0);
    effect_scale = (float)g_hit_effect_frame[column_base + 1] * 0.01f + 1.0f;
    glScalef(effect_scale,effect_scale,0.0);
    glTranslatef(-27.0,-27.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow541.frames + g_arrow_anim_frame);
    glPopMatrix();
    glColor4f(1.0,1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glColor3f(1.0,1.0,1.0);
  glBlendFunc(0x302,0x303);
                    /* WARNING: Could not recover jumptable at 0x0040a925. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x0040a930 */
/* The tail of play_lightmap: its own function in the binary (reached by a jmp). */
void lightmap_step_lamps(void)
{
  if (g_lightmap_flash_frames[0] < 0xe) {
    g_lightmap_flash_frames[0]++;
  }
  if (g_lightmap_flash_frames[1] < 0xe) {
    g_lightmap_flash_frames[1]++;
  }
  if (g_lightmap_flash_frames[2] < 0xe) {
    g_lightmap_flash_frames[2]++;
  }
  if (g_lightmap_flash_frames[0] < 0xe) {
    light_halogen(1,0x600);
  }
  else {
    light_halogen(0,0x600);
  }
  if (g_lightmap_flash_frames[1] < 0xe) {
    light_halogen(1,0x180);
  }
  else {
    light_halogen(0,0x180);
  }
  if (g_lightmap_flash_frames[2] < 0xe) {
    light_neon(1);
    return;
  }
  light_neon(0);
  return;
}

/* 0x0040a9c0 */
void draw_panel_press_flash(int column_base)
{
  double flash_scale;
  
  glPushMatrix();
  if (g_panel_flash_frame[column_base] < 0x10) {
    g_panel_flash_frame[column_base]++;
    glColor4f(1.0,1.0,1.0,g_panel_flash_alpha[g_panel_flash_frame[column_base] >> 1]);
    glPushMatrix();
    glTranslatef(3.0,3.0,0.0);
    glTranslatef(25.0,25.0,0.0);
    flash_scale = (double)g_panel_flash_frame[column_base] * 0.01875 + 0.800000011920929;
    glScaled(flash_scale,flash_scale,1.0);
    glTranslatef(-25.0,-25.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow542.frames + 6);
    glPopMatrix();
  }
  glTranslatef(98.0,0.0,0.0);
  if (g_panel_flash_frame[column_base + 2] < 0x10) {
    g_panel_flash_frame[column_base + 2]++;
    glColor4f(1.0,1.0,1.0,g_panel_flash_alpha[g_panel_flash_frame[column_base + 2] >> 1]);
    glPushMatrix();
    glTranslatef(3.0,2.0,0.0);
    glTranslatef(25.0,25.0,0.0);
    flash_scale = (double)g_panel_flash_frame[column_base + 2] * 0.01875 + 0.800000011920929;
    glScaled(flash_scale,flash_scale,1.0);
    glTranslatef(-25.0,-25.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow545.frames + 6);
    glPopMatrix();
  }
  glTranslatef(98.0,0.0,0.0);
  if (g_panel_flash_frame[column_base + 4] < 0x10) {
    g_panel_flash_frame[column_base + 4]++;
    glColor4f(1.0,1.0,1.0,g_panel_flash_alpha[g_panel_flash_frame[column_base + 4] >> 1]);
    glPushMatrix();
    glTranslatef(-2.0,3.0,0.0);
    glTranslatef(25.0,30.0,0.0);
    flash_scale = (double)g_panel_flash_frame[column_base + 4] * 0.01875 + 0.800000011920929;
    glScaled(flash_scale,flash_scale,1.0);
    glTranslatef(-25.0,-30.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow544.frames + 6);
    glPopMatrix();
  }
  glTranslatef(-49.0,0.0,0.0);
  if (g_panel_flash_frame[column_base + 3] < 0x10) {
    g_panel_flash_frame[column_base + 3]++;
    glColor4f(1.0,1.0,1.0,g_panel_flash_alpha[g_panel_flash_frame[column_base + 3] >> 1]);
    glPushMatrix();
    glTranslatef(-2.0,3.0,0.0);
    glTranslatef(25.0,25.0,0.0);
    flash_scale = (double)g_panel_flash_frame[column_base + 3] * 0.01875 + 0.800000011920929;
    glScaled(flash_scale,flash_scale,1.0);
    glTranslatef(-25.0,-25.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow543.frames + 6);
    glPopMatrix();
  }
  glTranslatef(-98.0,0.0,0.0);
  if (g_panel_flash_frame[column_base + 1] < 0x10) {
    g_panel_flash_frame[column_base + 1]++;
    glColor4f(1.0,1.0,1.0,g_panel_flash_alpha[g_panel_flash_frame[column_base + 1] >> 1]);
    glPushMatrix();
    glTranslatef(2.0,3.0,0.0);
    glTranslatef(22.0,25.0,0.0);
    flash_scale = (double)g_panel_flash_frame[column_base + 1] * 0.01875 + 0.800000011920929;
    glScaled(flash_scale,flash_scale,1.0);
    glTranslatef(-22.0,-25.0,0.0);
    draw_textured_frame_quad(g_sprite_arrow541.frames + 6);
    glPopMatrix();
  }
  glPopMatrix();
  glColor3f(1.0,1.0,1.0);
  return;
}

/* 0x0040adb0 */
void draw_zone_sprites_with_beat_glow(int column_base,int beat_phase,int is_double)
{
  glColor4f(1.0,1.0,1.0,1.0);
  glPushMatrix();
  if (is_double != 0) {
  if ((g_game_flags & 0xa00) == 0) {
      sp_draw_sprite(&g_sprite_hd01,0.0);
      glBlendFunc(0x302,1);
      if (beat_phase > 0x28) {
        sp_draw_sprite(&g_sprite_hd02,0.0);
      }
  }
  else {
      sp_draw_sprite(&g_sprite_w01,0.0);
      glBlendFunc(0x302,1);
      if (beat_phase > 0x28) {
        sp_draw_sprite(&g_sprite_w02,0.0);
      }
  }
  } else {
    if (column_base >= 5) {
      glTranslatef(320.0,0.0,0.0);
    sp_draw_sprite(&g_sprite_01,0.0);
    glBlendFunc(0x302,1);
    if (beat_phase > 0x28) {
      sp_draw_sprite(&g_sprite_02,0.0);
    }
    } else {
    sp_draw_sprite(&g_sprite_01,0.0);
    glBlendFunc(0x302,1);
    if (beat_phase > 0x28) {
      sp_draw_sprite(&g_sprite_02,0.0);
    }
    }
  }
  glBlendFunc(0x302,0x303);
  glPopMatrix();
  return;
}

/* 0x0040aea0 */
void draw_zone_p1(void)
{
  if ((g_mode_flags & 0x400) == 0) {
    draw_zone_sprites_with_beat_glow(0,g_beat_phase,0);
  }
  return;
}

/* 0x0040aec0 */
void draw_zone_p2(void)
{
  if ((g_p2_mode_flags & 0x400) == 0) {
    draw_zone_sprites_with_beat_glow(5,g_beat_phase,0);
  }
  return;
}

/* 0x0040aee0 */
void draw_zone_double(void)
{
  if (((((byte)g_game_flags & 1) != 0) && ((g_mode_flags & 0x400) == 0)) ||
     ((((byte)g_game_flags & 2) != 0 && ((g_p2_mode_flags & 0x400) == 0)))) {
    draw_zone_sprites_with_beat_glow(0,g_beat_phase,1);
    draw_zone_sprites_with_beat_glow(5,g_beat_phase,1);
  }
  return;
}

/* 0x0040af30 */
void play_lightmap(void)
{
  int block;
  float overshoot;
  double beat_rate;
  int i;
  
  block = g_lightmap_block;
  overshoot = 0.0;
  beat_rate = g_stx_light_blocks[g_lightmap_block][0].header.bpm * 60.0f * 6.944444444444444e-05;
  glColor4f(1.0,1.0,1.0,1.0);
  g_lightmap_row = g_lightmap_row_base;
  g_lightmap_block_elapsed = g_media_tick_delta * beat_rate + g_lightmap_block_elapsed;
  g_lightmap_row_position = g_lightmap_row * 60.0f / g_stx_light_blocks[g_lightmap_block][0].header.beat_split +
                   g_stx_light_blocks[g_lightmap_block][0].header.start_pos * beat_rate * 2.4 - g_lightmap_block_elapsed;
  for (i = 0; i < 0x32; i++) {
    if ((g_lightmap_row_position > -5.0f) && (g_lightmap_row_position < 5.0f)) {
      overshoot = g_lightmap_row_position - 4.0f;
      g_lightmap_scroll_row_prev = g_lightmap_scroll_row;
      g_lightmap_scroll_row = g_lightmap_row;
      g_lightmap_block = block;
    }
    if (g_stx_light_blocks[g_lightmap_block][0].num_lines == 0) {
      break;
    }
    if ((g_stx_light_blocks[g_lightmap_block + 1][0].num_lines == 0) &&
        (g_stx_light_blocks[g_lightmap_block][0].num_lines <= (int)g_lightmap_row)) {
      break;
    }
    if (g_lightmap_scroll_row > 10) {
      g_lightmap_row_base = g_lightmap_scroll_row - 10;
    }
    else {
      g_lightmap_row_base = 0;
    }
    if (g_lightmap_row == g_lightmap_scroll_row) {
      if (g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3] != 0) {
        g_lightmap_flash_frames[0] = 0;
        g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3] = 0;
      }
      if (g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3 + 1] != 0) {
        g_lightmap_flash_frames[1] = 0;
        g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3 + 1] = 0;
      }
      if (g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3 + 2] != 0) {
        g_lightmap_flash_frames[2] = 0;
        g_stx_light_blocks[g_lightmap_block][0].lines[g_lightmap_row * 3 + 2] = 0;
      }
    }
    g_lightmap_row++;
    if ((g_stx_light_blocks[g_lightmap_block][0].num_lines <= (int)g_lightmap_row) &&
        (g_stx_light_blocks[g_lightmap_block + 1][0].num_lines != 0)) {
      g_lightmap_row = 0;
      block++;
      g_lightmap_row_position += g_stx_light_blocks[g_lightmap_block + 1][0].header.start_pos * 2.4;
    }
    else {
      g_lightmap_row_position += 60.0f / g_stx_light_blocks[g_lightmap_block][0].header.beat_split;
    }
  }
  if ((g_lightmap_scroll_row == 0) && (g_lightmap_block != g_lightmap_prev_block)) {
    g_lightmap_row_base = 0;
    g_lightmap_scroll_row = 0;
    g_lightmap_block_elapsed = -3.0f - overshoot;
  }
  g_lightmap_prev_block = g_lightmap_block;
  lightmap_step_lamps();
  return;
}

/* 0x0040b1e0 */
/* Rewritten from the assembly (0x0040b1e0-0x0040d163). Ghidra had wrong stack
   purges for draw_frame_quad_stretched and draw_textured_frame_quad (fixed
   2026-10-05), and __ftol leaves the x87 stack one deeper than the decompiler
   assumes (extraout_ST0). The binary repeats the per-column code five times
   inline; here it is draw_step_column(), with the differences between the
   copies in g_step_columns. Cell codes (STX rows are 10 bytes, 5 per player):
   1/0x81 tap, 2/0x82 and 3/0x83 other note kinds, 4 attention marker,
   0x0a/0x0b and 0x8a/0x8b hold start, 0x0c/0x8c hold end, 0x80 empty. */

#ifdef PIU_ORIGINAL
/* Matching build: the per-column code inline, five times (STEP_COLUMN). Identical to the original (8068 bytes).
   Two things in the locals decide it: `diff` is a float, and the row position is computed into a double
   local (`row_position`) and then stored to the float global. Neither changes an instruction by itself (the
   values stay on the FPU stack), but they set the order of the arrow-frame / row-position code before the
   loop and the order in which each cell address is summed inside it. */
#define STEP_CELL(K) g_stx_blocks[block_index][sub_index].lines[column_base + g_draw_row * 10 + K]
#define STEP_PREV(K) g_stx_blocks[block_index][sub_index].lines[column_base + g_draw_row * 10 + K - 10]
#define STEP_DY ((float)speed * g_draw_row_position * 0.001f)
#define STEP_NEG_DY ((float)speed * g_draw_row_position * -0.001f)
#define STEP_COLUMN(K,ARROW,IN1,IN2,HOLD,PRE,POST,FREE,END_PRE,END_POST,END_OFF,PREV_8B,DY_DECL,DY_SET,DY,NEG_DY) \
    if (STEP_CELL(K) != 0) { \
      if ((STEP_CELL(K) == 1) || (STEP_CELL(K) == 0x81)) { \
        draw_textured_frame_quad(ARROW.frames + g_arrow_anim_frame); \
      } \
      if ((STEP_CELL(K) == 2) || (STEP_CELL(K) == 0x82)) { \
        draw_textured_frame_quad(g_sprite_arrowetc.frames + g_arrow_anim_frame + 6); \
      } \
      if ((STEP_CELL(K) == 3) || (STEP_CELL(K) == 0x83)) { \
        draw_textured_frame_quad(g_sprite_arrowetc.frames + g_arrow_anim_frame); \
      } \
      if (STEP_CELL(K) == 4) { \
        player->attention_flag = 1; \
        STEP_CELL(K) = 0; \
      } \
      if ((STEP_CELL(K) == 0xa) || \
          ((STEP_CELL(K) == 0xb) && ((STEP_PREV(K) == 0) || (STEP_PREV(K) == 0x80) || (y > 520.0f))) || \
          (STEP_CELL(K) == 0x8a) || \
          ((STEP_CELL(K) == 0x8b) && ((STEP_PREV(K) == 0) || (STEP_PREV(K) == 0x80) || (y > 520.0f)))) { \
        uint pressed; \
        int n; \
        int i; \
        float tail_y; \
        DY_DECL \
        if (column_base == 0) { \
          pressed = g_game_input_stat & IN1; \
        } \
        else { \
          pressed = g_game_input_stat & IN2; \
        } \
        n = 1; \
        if (!(y - (row_h = 60.0f / g_stx_blocks[block_index][sub_index].header.beat_split) <= -60.0f)) do { \
          if ((g_stx_blocks[block_index][sub_index].lines[column_base + (g_draw_row + n) * 10 + K] == 0) || \
              (g_stx_blocks[block_index][sub_index].lines[column_base + (g_draw_row + n) * 10 + K] == 0x80)) { \
            for (i = 0; i <= n; i++) { \
              g_stx_blocks[block_index][sub_index].lines[column_base + (g_draw_row + i) * 10 + K] = 0; \
            } \
            n = 0; \
            break; \
          } \
          if ((g_stx_blocks[block_index][sub_index].lines[column_base + (g_draw_row + n) * 10 + K] == 0xc) || \
              (g_stx_blocks[block_index][sub_index].lines[column_base + (g_draw_row + n) * 10 + K] == 0x8c)) break; \
          n++; \
        } while (!(y - n * row_h <= -60.0f)); \
        if (n != 0) { \
          tail_y = 56.0 - n * row_h * (speed * 0.001); \
          DY_SET \
          if ((g_draw_row_position > 0.0f) && (pressed != 0) && \
              (((STEP_CELL(K) == 0xb) && (STEP_PREV(K) == 0)) || \
               ((STEP_CELL(K) == 0x8b) && (STEP_PREV(K) PREV_8B 0)))) { \
            PRE \
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD, \
                                      DY + 30.0f,tail_y - 5.0f); \
            POST \
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD + 1,tail_y - 52.0f,tail_y); \
            glTranslatef(0.0,DY,0.0); \
            draw_textured_frame_quad(ARROW.frames + g_arrow_anim_frame); \
            glTranslatef(0.0,NEG_DY,0.0); \
          } \
          else { \
            PRE \
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD,FREE,tail_y - 5.0f); \
            POST \
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD + 1,tail_y - 52.0f,tail_y); \
            draw_textured_frame_quad(ARROW.frames + g_arrow_anim_frame); \
          } \
        } \
      } \
      if ((STEP_CELL(K) == 0xc) && ((STEP_PREV(K) == 0) || (STEP_PREV(K) == 0x80)) && \
          (g_draw_row_position > 0.0f)) { \
        END_PRE \
        draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD, \
                                  (float)speed * g_draw_row_position * 0.001f + END_OFF,0x37); \
        END_POST \
        draw_frame_quad_stretched(g_sprite_arrowetc.frames + HOLD + 1,4,0x38); \
      } \
    }

void draw_and_advance_step_rows(int column_base)
{
  PlayerState *player;
  int speed;
  int sub_index;
  int block_index;
  int start_pos;
  float pos_minus_4;
  double offset;
  double start;
  float diff;
  double row_position;
  float y;
  int i;
  int tick;
  float row_h;
  float base;

  pos_minus_4 = 0.0f;
  start_pos = 0;
  if ((g_game_flags & 0xa80) != 0) {
    if ((g_game_flags & 1) != 0) {
      player = g_players;
    }
    else if ((g_game_flags & 2) != 0) {
      player = g_players + 1;
    }
    else {
      player = g_players;
    }
  }
  else {
    player = g_players + column_base / 5;
  }
  if (column_base == 0) {
    speed = g_p1_scroll_speed;
  }
  else {
    speed = g_p2_scroll_speed;
  }
  sub_index = player->block_sub_index;
  block_index = player->block_index;
  glColor4f(1.0,1.0,1.0,1.0);
  offset = g_media_tick_delta * player->block_tempo + g_block_start_offset[column_base / 5];
  g_block_start_offset[column_base / 5] = offset;
  start = g_stx_blocks[block_index][sub_index].header.start_pos * player->block_tempo * 2.4;
  diff = offset - start;
  g_beat_phase = diff;
  while (g_beat_phase < 0) {
    g_beat_phase = g_beat_phase + 60.0f;
  }
  g_beat_phase = g_beat_phase % 0x3c;
  g_beat_phase = (diff != 0.0) ? 60.0f - g_beat_phase : 0.0f;
  g_arrow_anim_frame = ((long)offset % 0x3c) / 10;
  row_position = g_judge_row_base * 60.0f / g_stx_blocks[block_index][sub_index].header.beat_split + start - offset;
  g_draw_row_position = row_position;
  g_draw_row = g_judge_row_base;
  for (;;) {
    if ((g_draw_row_position > -5.0f) && (g_draw_row_position < 5.0f)) {
      pos_minus_4 = g_draw_row_position - 4.0f;
      g_scroll_row_prev = g_scroll_row;
      g_scroll_row = g_draw_row;
      g_draw_block = block_index;
    }
    if (g_stx_blocks[block_index][sub_index].num_lines == 0) break;
    if ((g_stx_blocks[block_index + 1][0].num_lines == 0) &&
        (g_stx_blocks[block_index][sub_index].num_lines <= (int)g_draw_row)) break;
    if (g_scroll_row > 10) {
      g_judge_row_base = g_scroll_row - 10;
    }
    else {
      g_judge_row_base = 0;
    }
    if ((g_draw_row < g_scroll_row + 10) && (g_draw_row - g_judge_row_base < 0x14)) {
      g_row_timers[g_draw_row - g_judge_row_base] = g_draw_row_position;
    }
    y = 376.0f - (float)speed * g_draw_row_position * 0.001f;
    glPushMatrix();
    glTranslatef(0.0,y,0.0);
    if ((*player->mode_flags_ptr & 0x10) != 0) {
      if (y > 196.0f) {
        glColor4f(1.0,1.0,1.0,(256.0f - y) * 0.016666668f);
      }
      else {
        glColor4f(1.0,1.0,1.0,1.0);
      }
    }
    else {
      glColor4f(1.0,1.0,1.0,1.0);
    }
    if ((*player->mode_flags_ptr & 0x80) != 0) {
      glColor4f(1.0,1.0,1.0,0.0);
    }
    if (g_draw_row == g_scroll_row) {
      if ((STEP_CELL(0) == 2) || (STEP_CELL(0) == 0x82)) player->attention_flag = 0;
      if ((STEP_CELL(1) == 2) || (STEP_CELL(1) == 0x82)) player->attention_flag = 0;
      if ((STEP_CELL(2) == 2) || (STEP_CELL(2) == 0x82)) player->attention_flag = 0;
      if ((STEP_CELL(3) == 2) || (STEP_CELL(3) == 0x82)) player->attention_flag = 0;
      if ((STEP_CELL(4) == 2) || (STEP_CELL(4) == 0x82)) player->attention_flag = 0;
      if ((STEP_CELL(0) == 3) || (STEP_CELL(0) == 0x83)) player->attention_flag = 0;
      if ((STEP_CELL(1) == 3) || (STEP_CELL(1) == 0x83)) player->attention_flag = 0;
      if ((STEP_CELL(2) == 3) || (STEP_CELL(2) == 0x83)) player->attention_flag = 0;
      if ((STEP_CELL(3) == 3) || (STEP_CELL(3) == 0x83)) player->attention_flag = 0;
      if ((STEP_CELL(4) == 3) || (STEP_CELL(4) == 0x83)) player->attention_flag = 0;
    }
    STEP_COLUMN(0,g_sprite_arrow542,1,0x100,12,glTranslatef(-4.2f,0.0,0.0);,glTranslatef(4.2f,0.0,0.0);,0xf,
                glTranslatef(-4.0,0.0,0.0);,glTranslatef(4.0,0.0,0.0);,46.0f,==,;,;,STEP_DY,STEP_NEG_DY)
    glTranslatef(49.0,0.0,0.0);
    STEP_COLUMN(1,g_sprite_arrow541,8,0x800,16,glTranslatef(-3.0,0.0,0.0);,glTranslatef(3.0,0.0,0.0);,0x1e,
                glTranslatef(-3.0,0.0,0.0);,glTranslatef(3.0,0.0,0.0);,56.0f,==,;,;,STEP_DY,STEP_NEG_DY)
    glTranslatef(-49.0,0.0,0.0);
    glTranslatef(98.0,0.0,0.0);
    STEP_COLUMN(2,g_sprite_arrow545,4,0x400,20,;,;,0x1e,;,;,56.0f,==,float dy;,dy = STEP_DY;,dy,-dy)
    glTranslatef(-98.0,0.0,0.0);
    glTranslatef(147.0,0.0,0.0);
    STEP_COLUMN(3,g_sprite_arrow543,0x10,0x1000,18,glTranslatef(3.0,0.0,0.0);,glTranslatef(-3.0,0.0,0.0);,0x1e,
                glTranslatef(3.0,0.0,0.0);,glTranslatef(-3.0,0.0,0.0);,56.0f,!=,;,;,STEP_DY,STEP_NEG_DY)
    glTranslatef(-147.0,0.0,0.0);
    glTranslatef(196.0,0.0,0.0);
    STEP_COLUMN(4,g_sprite_arrow544,2,0x200,14,glTranslatef(4.2f,0.0,0.0);,glTranslatef(-4.2f,0.0,0.0);,0xf,
                glTranslatef(4.2f,0.0,0.0);,glTranslatef(-4.2f,0.0,0.0);,46.0f,==,;,;,STEP_DY,STEP_NEG_DY)
    glTranslatef(-196.0,0.0,0.0);
    glPopMatrix();
    g_draw_row++;
    if (y <= -60.0f) break;
    if ((g_stx_blocks[block_index][0].num_lines <= (int)g_draw_row) &&
        (g_stx_blocks[block_index + 1][0].num_lines != 0)) {
      block_index++;
      g_draw_row = 0;
      sub_index = player->next_sub_index;
      start_pos = g_stx_blocks[block_index][sub_index].header.start_pos;
      g_draw_row_position = start_pos * 2.4 + g_draw_row_position;
    }
    else {
      g_draw_row_position = 60.0f / g_stx_blocks[block_index][sub_index].header.beat_split + g_draw_row_position;
    }
  }
  if ((g_scroll_row % 0x30 == 0) && (g_scroll_row != g_scroll_row_prev)) {
    if (((g_game_flags & 0xa80) != 0) &&
        (((g_mode_flags & 0x200) != 0) || ((g_p2_mode_flags & 0x200) != 0))) {
      g_p2_high_speed = g_p1_high_speed = (rand() % 4 + 1) * 1000;
    }
    else {
      if ((g_mode_flags & 0x200) != 0) {
        g_p1_high_speed = (rand() % 4 + 1) * 1000;
      }
      if ((g_p2_mode_flags & 0x200) != 0) {
        g_p2_high_speed = (rand() % 4 + 1) * 1000;
      }
    }
  }
  if (g_scroll_row != g_scroll_row_prev) {
    tick = get_media_tick();
    if ((g_mode_flags & 0x800) != 0) {
      if (g_stx_blocks[block_index][sub_index].header.bpm > 180.0) {
        g_p1_high_speed = (tick % 0x5a > 0x2d) ? 1000 : 2000;
      }
      else {
        g_p1_high_speed = (tick % 0x78 > 0x3c) ? 2000 : 3000;
      }
    }
    if ((g_p2_mode_flags & 0x800) != 0) {
      if (g_stx_blocks[block_index][sub_index].header.bpm > 180.0) {
        g_p2_high_speed = (tick % 0x5a > 0x2d) ? 1000 : 2000;
      }
      else {
        g_p2_high_speed = (tick % 0x78 > 0x3c) ? 2000 : 3000;
      }
    }
  }
  if ((g_scroll_row == 0) && (g_draw_block != player->block_index)) {
    if (((g_game_flags & 0xa80) == 0) || (column_base == 0)) {
      player->block_index++;
      player->block_sub_index = player->next_sub_index;
      g_scroll_row = 0;
      g_judge_row_base = 0;
      if ((g_game_flags & 0xa80) != 0) {
        g_block_start_offset[0] = g_block_start_offset[1] = start_pos * 2.4 - (pos_minus_4 + 3.0f);
      }
      g_block_start_offset[column_base / 5] = start_pos * 2.4 - (pos_minus_4 + 3.0f);
      if ((g_game_flags & 1) != 0) {
        update_p1_block_speed();
      }
      if ((g_game_flags & 2) != 0) {
        update_p2_block_speed();
      }
    }
    player->div_step_g_w_compare = 1;
    if ((g_game_flags & 0x100) != 0) {
      if (g_stx_blocks[player->block_index][player->block_sub_index].header.div_step_g[0] >
          g_stx_blocks[player->block_index][player->block_sub_index].header.div_step_w[0]) {
        player->div_step_g_w_compare = 2;
      }
      if (g_stx_blocks[player->block_index][player->block_sub_index].header.div_step_g[0] <
          g_stx_blocks[player->block_index][player->block_sub_index].header.div_step_w[0]) {
        player->div_step_g_w_compare = 3;
      }
    }
    for (i = 0; i < 0x14; i++) {
      g_row_timers[i] = g_row_timer_base_00ed5340 + 200;
    }
    g_judge_row_base = 0;
    g_scroll_row = 0;
    player->dv_perfect = 0;
    player->dv_great = 0;
    player->dv_good = 0;
    player->dv_bad = 0;
    player->dv_miss = 0;
    player->stepg_count = 0;
    player->stepw_count = 0;
    player->stepa_count = 0;
    player->stepb_count = 0;
    player->stepc_count = 0;
    player->prev_stepg_count = 0;
    player->prev_stepw_count = 0;
    player->next_sub_index = 0;
    if (g_eeprom_image.game_level == 0) {
      base = g_stx_blocks[player->block_index][player->block_sub_index].header.bpm * 0.008333334f;
      g_judge_windows[0] = -12.0f * base;
      g_judge_windows[1] = 7.0f * base;
      g_judge_windows[2] = -17.0f * base;
      g_judge_windows[3] = 12.0f * base;
      g_judge_windows[4] = -22.0f * base;
      g_judge_windows[5] = 17.0f * base;
      g_judge_windows[6] = -27.0f * base;
      g_judge_windows[7] = base * 22.0f;
    }
    else if (g_eeprom_image.game_level == 1) {
      base = g_stx_blocks[player->block_index][player->block_sub_index].header.bpm * 0.008333334f;
      g_judge_windows[0] = -10.0f * base;
      g_judge_windows[1] = 5.0f * base;
      g_judge_windows[2] = -15.0f * base;
      g_judge_windows[3] = 10.0f * base;
      g_judge_windows[4] = -20.0f * base;
      g_judge_windows[5] = 15.0f * base;
      g_judge_windows[6] = -25.0f * base;
      g_judge_windows[7] = base * 20.0f;
    }
    else {
      base = g_stx_blocks[player->block_index][player->block_sub_index].header.bpm * 0.008333334f;
      g_judge_windows[0] = -8.0f * base;
      g_judge_windows[1] = 3.0f * base;
      g_judge_windows[2] = -13.0f * base;
      g_judge_windows[3] = 8.0f * base;
      g_judge_windows[4] = -18.0f * base;
      g_judge_windows[5] = 13.0f * base;
      g_judge_windows[6] = -23.0f * base;
      g_judge_windows[7] = base * 18.0f;
    }
  }
  return;
}
#undef STEP_CELL
#undef STEP_PREV
#undef STEP_DY
#undef STEP_NEG_DY
#undef STEP_COLUMN
#else
typedef struct {
    Sprite *arrow;          /* sprite of the note drawn in this column */
    uint input_p1;          /* g_game_input_stat bit while the pad is held */
    uint input_p2;
    int hold_frame;         /* g_sprite_arrowetc frame of the hold body; +1 is its tail */
    float hold_dx;          /* x shift before the hold body, undone before the tail */
    float end_dx;           /* x shift before the hold-end cap, undone before its tail */
    int free_bottom;        /* hold body y_bottom when the hold is not being pressed */
    float end_offset;       /* added to the hold-end cap's y */
    bool held_8b_inverted;  /* column 3 tests "previous row non-empty" for 0x8b */
    bool dy_rounded;        /* column 2 rounds dy to float before adding 30 */
} StepColumn;

static const StepColumn g_step_columns[5] = {
    { &g_sprite_arrow542, 0x01, 0x100,  12, -4.2f, -4.0f, 0x0f, 46.0f, false, false },
    { &g_sprite_arrow541, 0x08, 0x800,  16, -3.0f, -3.0f, 0x1e, 56.0f, false, false },
    { &g_sprite_arrow545, 0x04, 0x400,  20,  0.0f,  0.0f, 0x1e, 56.0f, false, true },
    { &g_sprite_arrow543, 0x10, 0x1000, 18,  3.0f,  3.0f, 0x1e, 56.0f, true, false },
    { &g_sprite_arrow544, 0x02, 0x200,  14,  4.2f,  4.2f, 0x0f, 46.0f, false, false },
};

static void step_column_translate(float dx)
{
    if (dx != 0.0f) {  /* column 2 has no translate calls */
        glTranslatef(dx,0.0,0.0);
    }
}

static void draw_step_column(const StepColumn *col,int column,int column_base,STXBlock *block,
                             PlayerState *player,int speed,float speed_f,float y)
{
    BYTE *cell;
    BYTE *next;
    BYTE c;
    BYTE prev;
    float row_h;
    float tail_y;
    float10 dy10;
    float dy;
    int n;
    int i;
    bool held;

#define CELL() (block->lines + g_draw_row * 10 + column_base + column)
    cell = CELL();
    if (*cell == 0) {
        return;
    }
    c = *CELL();
    if ((c == 1) || (c == 0x81)) {
        draw_textured_frame_quad(col->arrow->frames + g_arrow_anim_frame);
    }
    c = *CELL();
    if ((c == 2) || (c == 0x82)) {
        draw_textured_frame_quad(g_sprite_arrowetc.frames + g_arrow_anim_frame + 6);
    }
    c = *CELL();
    if ((c == 3) || (c == 0x83)) {
        draw_textured_frame_quad(g_sprite_arrowetc.frames + g_arrow_anim_frame);
    }
    cell = CELL();
    if (*cell == 4) {
        player->attention_flag = 1;
        *cell = 0;
    }

    /* hold start: drawn while its first row is on screen, or (0x0b/0x8b, a
       continued hold) when the previous row is empty or y is below 520 */
    cell = CELL();
    c = *cell;
    prev = cell[-10];
    if ((c == 0x0a) || (c == 0x8a) ||
        (((c == 0x0b) || (c == 0x8b)) && ((prev == 0) || (prev == 0x80) || (520.0f < y)))) {
        uint pressed = g_game_input_stat & ((column_base == 0) ? col->input_p1 : col->input_p2);

        /* count the rows up to the hold end, or until they leave the screen */
        n = 1;
        row_h = 60.0f / (float)block->header.beat_split;
        if ((float10)y - (float10)row_h > (float10)-60.0) {
            next = cell + 10;
            for (;;) {
                if ((*next == 0) || (*next == 0x80)) {
                    /* the hold has no end: clear it */
                    for (i = 0; i <= n; i++) {
                        block->lines[(g_draw_row + i) * 10 + column_base + column] = 0;
                    }
                    goto hold_end;
                }
                if ((*next == 0x0c) || (*next == 0x8c)) {
                    break;
                }
                n++;
                next += 10;
                if (!((float10)y - (float10)n * (float10)row_h > (float10)-60.0)) {
                    break;
                }
            }
        }
        tail_y = (float)(56.0 - (float10)n * (float10)row_h * ((float10)speed * 0.001));
        dy10 = (float10)speed_f * (float10)g_draw_row_position * (float10)0.001f;
        dy = (float)dy10;
        if (col->dy_rounded) {
            dy10 = (float10)dy;
        }

        held = false;
        if ((0.0f < g_draw_row_position) && (pressed != 0)) {
            c = *CELL();
            prev = CELL()[-10];
            if ((c == 0x0b) && (prev == 0)) {
                held = true;
            }
            else if (c == 0x8b) {
                /* the binary's column 3 copy has this test inverted */
                held = col->held_8b_inverted ? (prev != 0) : (prev == 0);
            }
        }
        step_column_translate(col->hold_dx);
        if (held) {
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + col->hold_frame,
                                      (long)(dy10 + (float10)30.0),
                                      (long)((float10)tail_y - (float10)5.0));
        }
        else {
            draw_frame_quad_stretched(g_sprite_arrowetc.frames + col->hold_frame,col->free_bottom,
                                      (long)((float10)tail_y - (float10)5.0));
        }
        step_column_translate(-col->hold_dx);
        draw_frame_quad_stretched(g_sprite_arrowetc.frames + col->hold_frame + 1,
                                  (long)((float10)tail_y - (float10)52.0),(long)tail_y);
        if (held) {
            /* the pressed hold keeps its arrow at the judgment line */
            glTranslatef(0.0,dy,0.0);
            draw_textured_frame_quad(col->arrow->frames + g_arrow_anim_frame);
            glTranslatef(0.0,-dy,0.0);
        }
        else {
            draw_textured_frame_quad(col->arrow->frames + g_arrow_anim_frame);
        }
    }

hold_end:
    cell = CELL();
    prev = cell[-10];
    if ((*cell == 0x0c) && ((prev == 0) || (prev == 0x80)) && (0.0f < g_draw_row_position)) {
        step_column_translate(col->end_dx);
        draw_frame_quad_stretched(g_sprite_arrowetc.frames + col->hold_frame,
                                  (long)((float10)speed_f * (float10)g_draw_row_position *
                                         (float10)0.001f + (float10)col->end_offset),0x37);
        step_column_translate(-col->end_dx);
        draw_frame_quad_stretched(g_sprite_arrowetc.frames + col->hold_frame + 1,4,0x38);
    }
#undef CELL
}

void draw_and_advance_step_rows(int column_base)
{
    PlayerState *player;
    double *start_offset;
    STXBlock *block;
    float10 offset;
    float10 start;
    float10 diff;
    int speed;
    float speed_f;
    int sub_index;
    int block_index;
    int start_pos;      /* start_pos of the block entered last; 0 until then */
    float pos_minus_4;  /* g_draw_row_position - 4 when the judgment row was last reached */
    float y;
    float alpha;
    BYTE *cell;
    uint row;
    uint i;
    int tick;
    int row_timer_reset;
    int column;
    static const float column_x[5] = { 0.0f, 49.0f, 98.0f, 147.0f, 196.0f };

    start_pos = 0;
    pos_minus_4 = 0.0f;
    if ((g_game_flags & 0xa80) == 0) {
        player = g_players + column_base / 5;
    }
    else if (((g_game_flags & 1) == 0) && ((g_game_flags & 2) != 0)) {
        player = g_players + 1;
    }
    else {
        player = g_players;
    }
    speed = (column_base == 0) ? g_p1_scroll_speed : g_p2_scroll_speed;
    sub_index = player->block_sub_index;
    block_index = player->block_index;
    glColor4f(1.0,1.0,1.0,1.0);

    /* advance the block clock by the ticks since the last frame; the beat phase
       and arrow animation frame follow it */
    block = &g_stx_blocks[block_index][sub_index];
    start_offset = g_block_start_offset + column_base / 5;
    offset = (float10)g_media_tick_delta * (float10)player->block_tempo + (float10)*start_offset;
    *start_offset = (double)offset;
    start = (float10)block->header.start_pos * (float10)player->block_tempo * (float10)2.4;
    diff = offset - start;
    g_beat_phase = (long)diff;
    while (g_beat_phase < 0) {
        g_beat_phase = (long)((float10)g_beat_phase + (float10)60.0);
    }
    g_beat_phase = g_beat_phase % 0x3c;
    g_beat_phase = (long)((diff == (float10)0.0) ? (float10)0.0
                                                 : (float10)60.0 - (float10)g_beat_phase);
    g_arrow_anim_frame = ((long)offset % 0x3c) / 10;
    g_draw_row_position =
         (float)(((float10)g_judge_row_base * (float10)60.0) / (float10)block->header.beat_split +
                 start - offset);
    row = g_judge_row_base;

    for (;;) {
        g_draw_row = row;
        for (;;) {
            if ((-5.0 < g_draw_row_position) && (g_draw_row_position < 5.0f)) {
                /* this row is at the judgment line */
                pos_minus_4 = g_draw_row_position - 4.0;
                g_scroll_row_prev = g_scroll_row;
                g_scroll_row = g_draw_row;
                g_draw_block = block_index;
            }
            if (block->num_lines == 0) {
                goto rows_done;
            }
            if ((g_stx_blocks[block_index + 1][0].num_lines == 0) &&
                (block->num_lines <= (int)g_draw_row)) {
                goto rows_done;
            }
            g_judge_row_base = (10 < g_scroll_row) ? g_scroll_row - 10 : 0;
            if (g_draw_row < g_scroll_row + 10) {
                i = g_draw_row - g_judge_row_base;
                if (i < 0x14) {
                    g_row_timers[i] = (long)g_draw_row_position;
                }
            }
            speed_f = (float)speed;
            y = (float)((float10)376.0f - (float10)speed_f * (float10)g_draw_row_position * (float10)0.001f);
            glPushMatrix();
            glTranslatef(0.0,y,0.0);
            alpha = 1.0f;
            if (((*player->mode_flags_ptr & 0x10) != 0) && (196.0f < y)) {
                alpha = (256.0f - y) * 0.016666668f;
            }
            glColor4f(1.0,1.0,1.0,alpha);
            if ((char)*player->mode_flags_ptr < '\0') {
                glColor4f(1.0,1.0,1.0,0.0);
            }
            if (g_draw_row == g_scroll_row) {
                cell = block->lines + g_draw_row * 10 + column_base;
                for (column = 0; column < 5; column++) {
                    if ((cell[column] == 2) || (cell[column] == 0x82)) {
                        player->attention_flag = 0;
                    }
                }
                for (column = 0; column < 5; column++) {
                    if ((cell[column] == 3) || (cell[column] == 0x83)) {
                        player->attention_flag = 0;
                    }
                }
            }
            /* the binary moves to column n with glTranslatef(49,0,0) for column 1
               and with -x(n-1), +x(n) pairs for the others */
            for (column = 0; column < 5; column++) {
                draw_step_column(g_step_columns + column,column,column_base,block,player,speed,
                                 speed_f,y);
                if (column != 0) {
                    glTranslatef(-column_x[column],0.0,0.0);
                    if (column < 4) {
                        glTranslatef(column_x[column + 1],0.0,0.0);
                    }
                }
                else {
                    glTranslatef(49.0,0.0,0.0);
                }
            }
            glPopMatrix();
            g_draw_row = g_draw_row + 1;
            if ((float10)y <= (float10)-60.0) {
                goto rows_done;
            }
            /* the line count is checked on the block's first sub-block */
            if (((int)g_draw_row < g_stx_blocks[block_index][0].num_lines) ||
                (g_stx_blocks[block_index + 1][0].num_lines == 0)) {
                g_draw_row_position =
                     (float)((float10)60.0f / (float10)block->header.beat_split +
                             (float10)g_draw_row_position);
                continue;
            }
            break;
        }
        /* continue into the next block */
        block_index = block_index + 1;
        sub_index = player->next_sub_index;
        block = &g_stx_blocks[block_index][sub_index];
        start_pos = block->header.start_pos;
        g_draw_row_position = (float)((float10)start_pos * (float10)2.4 + (float10)g_draw_row_position);
        row = 0;
    }

rows_done:
    if (g_scroll_row % 0x30 == 0) {
        if (g_scroll_row == g_scroll_row_prev) goto block_change;
        if (((g_game_flags & 0xa80) != 0) &&
            (((g_mode_flags & 0x200) != 0) || ((g_p2_mode_flags & 0x200) != 0))) {
            g_p1_high_speed = (rand() % 4 + 1) * 1000;
            g_p2_high_speed = g_p1_high_speed;
        }
        else {
            if ((g_mode_flags & 0x200) != 0) {
                g_p1_high_speed = (rand() % 4 + 1) * 1000;
            }
            if ((g_p2_mode_flags & 0x200) != 0) {
                g_p2_high_speed = (rand() % 4 + 1) * 1000;
            }
        }
    }
    if (g_scroll_row != g_scroll_row_prev) {
        tick = get_media_tick();
        if ((g_mode_flags & 0x800) != 0) {
            if (g_stx_blocks[block_index][sub_index].header.bpm <= 180.0) {
                g_p1_high_speed = (tick % 0x78 <= 0x3c) ? 3000 : 2000;
            }
            else {
                g_p1_high_speed = (tick % 0x5a <= 0x2d) ? 2000 : 1000;
            }
        }
        if ((g_p2_mode_flags & 0x800) != 0) {
            if (g_stx_blocks[block_index][sub_index].header.bpm <= 180.0) {
                g_p2_high_speed = (tick % 0x78 <= 0x3c) ? 3000 : 2000;
            }
            else {
                g_p2_high_speed = (tick % 0x5a <= 0x2d) ? 2000 : 1000;
            }
        }
    }

block_change:
    if ((g_scroll_row == 0) && (g_draw_block != player->block_index)) {
        uint flags = g_game_flags;
        float10 base;

        if (((flags & 0xa80) == 0) || (column_base == 0)) {
            player->block_index = player->block_index + 1;
            player->block_sub_index = player->next_sub_index;
            g_scroll_row = 0;
            g_judge_row_base = 0;
            if ((flags & 0xa80) != 0) {
                g_block_start_offset[1] = (double)start_pos * 2.4 - ((double)pos_minus_4 + 3.0);
                g_block_start_offset[0] = g_block_start_offset[1];
            }
            *start_offset = (double)start_pos * 2.4 - ((double)pos_minus_4 + 3.0);
            if ((flags & 1) != 0) {
                update_p1_block_speed();
            }
            if ((g_game_flags & 2) != 0) {
                update_p2_block_speed();
            }
        }
        player->div_step_g_w_compare = 1;
        if ((g_game_flags & 0x100) != 0) {
            block = &g_stx_blocks[player->block_index][player->block_sub_index];
            if (block->header.div_step_w[0] < block->header.div_step_g[0]) {
                player->div_step_g_w_compare = 2;
            }
            if (block->header.div_step_g[0] < block->header.div_step_w[0]) {
                player->div_step_g_w_compare = 3;
            }
        }
        row_timer_reset = g_row_timer_base_00ed5340 + 200;
        for (i = 0; i < 0x14; i++) {
            g_row_timers[i] = row_timer_reset;
        }
        g_judge_row_base = 0;
        g_scroll_row = 0;
        player->dv_perfect = 0;
        player->dv_great = 0;
        player->dv_good = 0;
        player->dv_bad = 0;
        player->dv_miss = 0;
        player->stepg_count = 0;
        player->stepw_count = 0;
        player->stepa_count = 0;
        player->stepb_count = 0;
        player->stepc_count = 0;
        player->prev_stepg_count = 0;
        player->prev_stepw_count = 0;
        player->next_sub_index = 0;
        /* judgment windows from the new block's BPM; bpm / 120 stays on the x87
           stack while __ftol pops each product */
        base = (float10)g_stx_blocks[player->block_index][player->block_sub_index]
                        .header.bpm * (float10)0.008333334f;
        if (g_eeprom_image.game_level == 0) {
            g_judge_windows[0] = (long)((float10)-12.0 * base);
            g_judge_windows[1] = (long)((float10)7.0 * base);
            g_judge_windows[2] = (long)((float10)-17.0 * base);
            g_judge_windows[3] = (long)((float10)12.0 * base);
            g_judge_windows[4] = (long)((float10)-22.0 * base);
            g_judge_windows[5] = (long)((float10)17.0 * base);
            g_judge_windows[6] = (long)((float10)-27.0 * base);
            g_judge_windows[7] = (long)(base * (float10)22.0);
        }
        else if (g_eeprom_image.game_level == 1) {
            g_judge_windows[0] = (long)((float10)-10.0 * base);
            g_judge_windows[1] = (long)((float10)5.0 * base);
            g_judge_windows[2] = (long)((float10)-15.0 * base);
            g_judge_windows[3] = (long)((float10)10.0 * base);
            g_judge_windows[4] = (long)((float10)-20.0 * base);
            g_judge_windows[5] = (long)((float10)15.0 * base);
            g_judge_windows[6] = (long)((float10)-25.0 * base);
            g_judge_windows[7] = (long)(base * (float10)20.0);
        }
        else {
            g_judge_windows[0] = (long)((float10)-8.0 * base);
            g_judge_windows[1] = (long)((float10)3.0 * base);
            g_judge_windows[2] = (long)((float10)-13.0 * base);
            g_judge_windows[3] = (long)((float10)8.0 * base);
            g_judge_windows[4] = (long)((float10)-18.0 * base);
            g_judge_windows[5] = (long)((float10)13.0 * base);
            g_judge_windows[6] = (long)((float10)-23.0 * base);
            g_judge_windows[7] = (long)(base * (float10)18.0);
        }
    }
    return;
}
#endif

/* 0x0040d170 */
void draw_step_rows_p1(void)
{
  glPushMatrix();
  glTranslatef(28.0,0.0,0.0);
  draw_and_advance_step_rows(0);
                    /* WARNING: Could not recover jumptable at 0x0040d18f. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x0040d1a0 */
void draw_step_rows_p2(void)
{
  glPushMatrix();
  glTranslatef(348.0,0.0,0.0);
  draw_and_advance_step_rows(5);
                    /* WARNING: Could not recover jumptable at 0x0040d1bf. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glPopMatrix();
  return;
}

/* 0x0040d1d0 */
void draw_step_rows_double(void)
{
  glPushMatrix();
  glTranslatef(65.0,0.0,0.0);
  draw_and_advance_step_rows(0);
  glPopMatrix();
  glPushMatrix();
  glTranslatef(312.0,0.0,0.0);
  draw_and_advance_step_rows(5);
  glPopMatrix();
  return;
}

/* The judgment pop-in zoom: the binary reads 0x0043ff74 + 4 * index, where
   index 14 is the float that follows the table (g_judgment_stepgw_scale). */
#ifdef PIU_ORIGINAL
#define JUDGMENT_POPIN_SCALE(index) g_judgment_popin_scale[index]
#else
static float judgment_popin_scale(int index)
{
  return (index < 14) ? g_judgment_popin_scale[index] : g_judgment_stepgw_scale;
}
#define JUDGMENT_POPIN_SCALE(index) judgment_popin_scale(index)
#endif

/* 0x0040d220 */
void draw_judgment_and_combo(int player)
{
  int side;  /* the player as passed: 2 selects the centred judgment x in double mode */
  float f;   /* pop-in scale, then the fade alpha (the original keeps it in the argument slot) */
  
  side = player;
  if (g_players[player].judgment != 0) {
    g_players[player].display_judgment = g_players[player].judgment;
    if ((g_players[player].judgment == 6) || (g_players[player].judgment == 7)) {
      g_players[player].judgment_display_timer = 0x28;
    }
    else {
      g_players[player].judgment_display_timer = 0x19;
    }
    g_players[player].judgment = 0;
  }
  if (player == 2) {
    player = 0;
  }
  if (g_players[player].judgment_display_timer <= 0) {
    return;
  }
  g_players[player].judgment_display_timer = g_players[player].judgment_display_timer + -1;
  glPushMatrix();
  if ((g_game_flags & 0xa80) != 0) {
    glTranslatef((float)g_judgment_x[2],240.0,0.0);
  }
  else {
    glTranslatef((float)g_judgment_x[side],240.0,0.0);
  }
  if (g_players[player].judgment_display_timer > 10) {
    if ((((g_players[player].judgment == 6) || (g_players[player].judgment == 7)) ||
         (g_players[player].display_judgment == 6)) || (g_players[player].display_judgment == 7)) {
      if (g_players[player].judgment_display_timer <= 0x19) {
        glScalef(g_judgment_stepgw_scale,g_judgment_stepgw_scale,1.0);
      }
      else {
      f = JUDGMENT_POPIN_SCALE(0x28 - g_players[player].judgment_display_timer);
      glScalef(f,f,1.0);
      }
    }
    else {
      f = JUDGMENT_POPIN_SCALE(0x19 - g_players[player].judgment_display_timer);
      glScalef(f,f,1.0);
    }
  }
  else {
    glScalef(1.0,1.0,1.0);
  }
  f = (float)g_players[player].judgment_display_timer * 0.125f;
  if (g_players[player].judgment_display_timer <= 8) {
    glColor4f(1.0,1.0,1.0,f);
    glScalef(g_judgment_fade_x_scale[g_players[player].judgment_display_timer],1.0,1.0);
    glBlendFunc(0x302,1);
  }
  else {
    glColor4f(1.0,1.0,1.0,1.0);
    glScalef(1.0,1.0,1.0);
    glBlendFunc(0x302,0x303);
  }
  glPushMatrix();
  glScalef(0.8,0.8,1.0);
  switch(g_players[player].display_judgment) {
  case 1:
    draw_textured_frame_quad(g_sprite_arrow542.frames + 7);
    break;
  case 2:
    draw_textured_frame_quad(g_sprite_arrow542.frames + 8);
    break;
  case 3:
    draw_textured_frame_quad(g_sprite_arrow542.frames + 9);
    break;
  case 4:
    draw_textured_frame_quad(g_sprite_arrow542.frames + 10);
    break;
  case 5:
    draw_textured_frame_quad(g_sprite_arrow542.frames + 0xb);
    break;
  }
  if (((g_players[player].display_judgment != 6) && (g_players[player].display_judgment != 7)) &&
     ((g_players[player].combo >= 4 || (g_players[player].miss_combo >= 4)))) {
    glScalef(1.0,1.0,1.0);
    draw_textured_frame_quad(g_sprite_arrow542.frames + 0xc);
    glScalef(0.8,0.8,1.0);
  }
  glPopMatrix();
  if ((g_players[player].display_judgment != 6) && (g_players[player].display_judgment != 7)) {
    glTranslatef(0.0,-70.0,0.0);
    if (g_players[player].combo >= 4) {
      glColor4f(1.0,1.0,1.0,f);
      combo_draw(g_players[player].combo);
    }
    if (g_players[player].miss_combo >= 4) {
      glColor4f(1.0,0.2,0.2,f);
      combo_draw(g_players[player].miss_combo);
    }
  }
  glBlendFunc(0x302,0x303);
  glPopMatrix();
  glColor4f(1.0,1.0,1.0,1.0);
  return;
}

/* 0x0040d550 */
void draw_judgments_all_players(void)
{
  if (((byte)g_game_flags & 1) != 0) {
    draw_judgment_and_combo(0);
  }
  if (((byte)g_game_flags & 2) != 0) {
    draw_judgment_and_combo(1);
  }
  return;
}
