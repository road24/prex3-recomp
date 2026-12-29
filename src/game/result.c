/* result.c: stage outro, stage break, game end, result
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_BGA_083_DAT[12] = "BGA\\083.DAT";  /* 0x00440298 string */
static char g_str_BGA_84_DAT[11] = "BGA\\84.DAT";  /* 0x004402a4 string */
static char g_str_AUDIO_83_AUD[13] = "AUDIO\\83.AUD";  /* 0x004402b0 string */
static char g_str_BGA_83_DAT[11] = "BGA\\83.DAT";  /* 0x004402c0 string */
static char g_str_BGA_LT03_DAT[13] = "BGA\\LT03.DAT";  /* 0x004402cc string */
static char g_str_BGA_LT01_DAT[13] = "BGA\\LT01.DAT";  /* 0x004402dc string */
static Bga g_bga_result;
static Bga g_bga_stage_transition;
static byte g_stage_cleared;
static uint g_result_frame;
/* used by other files too: declared in piu32.h */
int g_stage_number;  /* 0x00ed07e8 */
int g_stage_scene_frame;  /* 0x00ed52a4 */

/* 0x00412390 */
void stage_outro_to_result_frame(void)
{
  int time;
  
  time = g_stage_scene_frame + 0xb4;
  g_stage_scene_frame = g_stage_scene_frame + 1;
  bga_draw_frame(&g_bga_result,time);
  if (0xa2 < (uint)g_stage_scene_frame) {
    g_stage_scene_frame = 0;
    g_scene_state = 0x18;
  }
  return;
}

/* 0x004123d0 */
void stage_outro_to_end_frame(void)
{
  int time;
  
  time = g_stage_scene_frame;
  g_stage_scene_frame = g_stage_scene_frame + 1;
  bga_draw_frame(&g_bga_result,time);
  if (0x76 < (uint)g_stage_scene_frame) {
    g_stage_scene_frame = 0;
    g_scene_state = 0x17;
  }
  return;
}

/* 0x00412410 */
void stage_break_screen_frame(void)
{
  int time;
  
  if (g_stage_scene_frame == 0) {
    end_stage();
    bga_load(&g_bga_scene,g_str_BGA_083_DAT);
    g_scene_state = 0x16;
    if (g_wave_sound_buffers[7] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[7]->lpVtbl->Stop(g_wave_sound_buffers[7]);
      g_wave_sound_buffers[7]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[7],0);
      g_wave_sound_buffers[7]->lpVtbl->Play(g_wave_sound_buffers[7],0,0,0);
    }
  }
  time = g_stage_scene_frame;
  g_stage_scene_frame = g_stage_scene_frame + 1;
  bga_draw_frame(&g_bga_scene,time);
  if (0xfa < (uint)g_stage_scene_frame) {
    g_stage_scene_frame = 0;
    g_scene_state = 0x17;
  }
  return;
}

/* 0x004124b0 */
void game_end_screen_frame(void)
{
  int time;
  
  if (g_stage_scene_frame == 0) {
    end_stage();
    bga_load(&g_bga_scene,g_str_BGA_84_DAT);
    g_scene_state = 0x17;
  }
  time = g_stage_scene_frame;
  g_stage_scene_frame = g_stage_scene_frame + 1;
  bga_draw_frame(&g_bga_scene,time);
  if ((0xf1 < (uint)g_stage_scene_frame) || (g_eeprom_image.event_mode != 0)) {
    save_eeprom_options();
    tm_free_textures_by_tag(2);
    tm_set_load_tag(2);
    g_stage_scene_frame = 0;
    g_p2_mode_flags = 0;
    g_mode_flags = 0;
    g_game_flags = 0;
    g_stage_number = 0;
    g_p2_high_speed = 1000;
    g_p1_high_speed = 1000;
    g_p2_scroll_speed = 1000;
    g_p1_scroll_speed = 1000;
    g_scene_state = 0;
  }
  return;
}

/* 0x00412570 */
void result_screen_init(void)
{
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  bga_load(&g_bga_result,g_str_BGA_83_DAT);
  g_stage_scene_frame = 0;
  g_players[0].total_score = g_players[0].total_score + g_players[0].score;
  g_players[1].total_score = g_players[1].total_score + g_players[1].score;
  g_result_frame = 0;
  g_scene_state = 0x19;
  if (!(g_players[0].score_judge < 0.6f) ||
     (g_stage_cleared = 0, !(g_players[1].score_judge < 0.6f))) {
    g_stage_cleared = 1;
  }
  music_stop();
  open_music_via_temp_file(g_str_AUDIO_83_AUD);
  music_play();
  light_all(1);
  result_screen_frame();
  return;
}

/* 0x00412630 */
void result_screen_frame(void)
{
  uint t;  /* frames since the grade appears (frame 0xd2) */
  
  if ((g_game_input & 0x10000) != 0) {
    result_screen_end();
    g_scene_state = 0x11;
    return;
  }
  bga_set_color_alpha_scale(1.0,1.0);
  bga_draw_layer_frame(&g_bga_result,g_stage_scene_frame,1);
  bga_draw_layer_frame(&g_bga_result,g_stage_scene_frame,3);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x1f);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x20);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x22);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x24);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x25);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x28);
  bga_draw_layer_frame(&g_bga_result,g_result_frame,0x29);
  if (((byte)g_game_flags & 1) != 0) {
    glPushMatrix();
    if ((g_result_frame >= 0x195) && (g_result_frame < 0x1a0)) {
      glTranslatef((float)(g_result_frame - 0x195) * -22.72f,0.0f,0.0f);
    }
    glColor4f(1.0,1.0,1.0,1.0);
    if (g_result_frame < 0x1a0) {
      if (g_result_frame >= 0x3c) {
        draw_number_rolling_p1(0x34,0x136,g_players[0].perfect,3,g_result_frame - 0x3c);
      }
      if (g_result_frame >= 0x46) {
        draw_number_rolling_p1(0x34,0x108,g_players[0].great,3,g_result_frame - 0x46);
      }
      if (g_result_frame >= 0x50) {
        draw_number_rolling_p1(0x34,0xda,g_players[0].good,3,g_result_frame - 0x50);
      }
      if (g_result_frame >= 0x5a) {
        draw_number_rolling_p1(0x34,0xac,g_players[0].bad,3,g_result_frame - 0x5a);
      }
      if (g_result_frame >= 100) {
        draw_number_rolling_p1(0x34,0x7e,g_players[0].miss,3,g_result_frame - 100);
      }
      if (g_result_frame >= 0x6e) {
        draw_number_rolling_p1(0x34,0x50,g_players[0].max_combo,3,g_result_frame - 0x6e);
      }
      if (g_result_frame >= 0x78) {
        draw_number_rolling_p1(0x8c,0x22,g_players[0].total_score,7,g_result_frame - 0x78);
      }
    }
    glPopMatrix();
    if ((0xd2 < g_result_frame) && (g_result_frame < 0x1a0)) {
      glPushMatrix();
      t = g_result_frame - 0xd2;
      glColor4f(1.0f,1.0f,1.0f,0.5f);
      if (g_select_channel == 6) {
        if (g_players[0].max_combo > g_players[1].max_combo) {
          bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2a);
        }
        else if (g_players[0].max_combo == g_players[1].max_combo) {
          if (g_players[0].score >= g_players[1].score) {
            bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2a);
          }
          else {
            bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2b);
          }
        }
        else {
          bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2b);
        }
      }
      else if (g_players[0].score_judge >= 1.0f && g_players[0].miss == 0) {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2c);
      }
      else if (g_players[0].score_judge >= 0.9f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2d);
      }
      else if (g_players[0].score_judge >= 0.8f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2e);
      }
      else if (g_players[0].score_judge >= 0.7f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x2f);
      }
      else if (g_players[0].score_judge >= 0.6f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x30);
      }
      else {
        bga_draw_layer_frame(&g_bga_result,t + 0x41a,0x31);
      }
      glPopMatrix();
    }
  }
  if (((byte)g_game_flags & 2) != 0) {
    glPushMatrix();
    if ((g_result_frame >= 0x195) && (g_result_frame < 0x1a0)) {
      glTranslatef((float)(g_result_frame - 0x195) * 23.11f,0.0f,0.0f);
    }
    glColor4f(1.0,1.0,1.0,1.0);
    if (g_result_frame < 0x1a0) {
      if (g_result_frame >= 0x3c) {
        draw_number_rolling(0x25b,0x136,g_players[1].perfect,3,g_result_frame - 0x3c);
      }
      if (g_result_frame >= 0x46) {
        draw_number_rolling(0x25b,0x108,g_players[1].great,3,g_result_frame - 0x46);
      }
      if (g_result_frame >= 0x50) {
        draw_number_rolling(0x25b,0xda,g_players[1].good,3,g_result_frame - 0x50);
      }
      if (g_result_frame >= 0x5a) {
        draw_number_rolling(0x25b,0xac,g_players[1].bad,3,g_result_frame - 0x5a);
      }
      if (g_result_frame >= 100) {
        draw_number_rolling(0x25b,0x7e,g_players[1].miss,3,g_result_frame - 100);
      }
      if (g_result_frame >= 0x6e) {
        draw_number_rolling(0x25b,0x50,g_players[1].max_combo,3,g_result_frame - 0x6e);
      }
      if (g_result_frame >= 0x78) {
        draw_number_rolling(0x25b,0x22,g_players[1].total_score,7,g_result_frame - 0x78);
      }
    }
    glPopMatrix();
    if ((0xd2 < g_result_frame) && (g_result_frame < 0x1a0)) {
      glPushMatrix();
      t = g_result_frame - 0xd2;
      glColor4f(1.0f,1.0f,1.0f,0.5f);
      if (g_select_channel == 6) {
        if (g_players[0].max_combo < g_players[1].max_combo) {
          bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2a);
        }
        else if (g_players[0].max_combo == g_players[1].max_combo) {
          if (g_players[0].score < g_players[1].score) {
            bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2a);
          }
          else {
            bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2b);
          }
        }
        else {
          bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2b);
        }
      }
      else if (g_players[1].score_judge >= 1.0f && g_players[1].miss == 0) {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2c);
      }
      else if (g_players[1].score_judge >= 0.9f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2d);
      }
      else if (g_players[1].score_judge >= 0.8f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2e);
      }
      else if (g_players[1].score_judge >= 0.7f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x2f);
      }
      else if (g_players[1].score_judge >= 0.6f) {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x30);
      }
      else {
        bga_draw_layer_frame(&g_bga_result,t + 0x50a,0x31);
      }
      glPopMatrix();
    }
  }
  if (g_result_frame >= 0x1a4) {
    if (g_stage_cleared != 0) {
      bga_draw_layer_frame(&g_bga_result,g_result_frame + 0xc1,0x1d);
    }
    else {
      bga_draw_layer_frame(&g_bga_result,g_result_frame + 0x175,0x1b);
    }
  }
  if (g_result_frame < 0x3c) {
check_lights_off_frame:
    if (g_result_frame == 600) goto lights_off;
  }
  else {
    if (g_result_frame < 0xb4) {
      light_halogen(g_result_frame / 3 & 1,0x600);
      light_halogen(~(g_result_frame / 3) & 1,0x180);
    }
    if (g_result_frame != 0x3c) goto check_lights_off_frame;
lights_off:
    light_all(0);
  }
  if ((((g_result_frame >= 0x3c) && (g_result_frame <= 0xb4)) && (g_result_frame % 5 == 0)) &&
     (g_wave_sound_buffers[8] != (IDirectSoundBuffer *)0x0)) {
    g_wave_sound_buffers[8]->lpVtbl->Stop(g_wave_sound_buffers[8]);
    g_wave_sound_buffers[8]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[8],0);
    g_wave_sound_buffers[8]->lpVtbl->Play(g_wave_sound_buffers[8],0,0,0);
  }
  if ((g_result_frame == 0xda) &&
     (light_all(1), g_wave_sound_buffers[9] != (IDirectSoundBuffer *)0x0)) {
    g_wave_sound_buffers[9]->lpVtbl->Stop(g_wave_sound_buffers[9]);
    g_wave_sound_buffers[9]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[9],0);
    g_wave_sound_buffers[9]->lpVtbl->Play(g_wave_sound_buffers[9],0,0,0);
  }
  g_stage_scene_frame = g_stage_scene_frame + 1;
  if (g_eeprom_image.event_mode == 1) {
    if ((((uint)g_stage_scene_frame <= 0x168) || ((uint)g_stage_scene_frame >= 6000)) ||
       (g_result_frame > 0x168)) {
      g_result_frame = g_result_frame + 1;
    }
    if ((((byte)g_game_flags & 1) != 0) && ((g_game_input & 4) != 0)) {
      g_result_frame = g_result_frame + 1;
    }
    if ((((byte)g_game_flags & 2) != 0) && ((g_game_input & 0x400) != 0)) goto advance_result_frame;
  }
  else {
advance_result_frame:
    g_result_frame = g_result_frame + 1;
  }
  if (g_result_frame == 0xdf) {
    if (((byte)g_game_flags & 0x40) == 0) {
      if (!(g_players[0].score_judge >= 0.9f) && !(g_players[1].score_judge >= 0.9f)) {
        if (!(g_players[0].score_judge >= 0.8f) && !(g_players[1].score_judge >= 0.8f)) {
          if (!(g_players[0].score_judge >= 0.7f) && !(g_players[1].score_judge >= 0.7f)) {
            if (!(g_players[0].score_judge >= 0.6f) && !(g_players[1].score_judge >= 0.6f)) {
              if (g_wave_sound_buffers[0x1b] != (IDirectSoundBuffer *)0x0) {
                g_wave_sound_buffers[0x1b]->lpVtbl->Stop(g_wave_sound_buffers[0x1b]);
                g_wave_sound_buffers[0x1b]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x1b],0);
                g_wave_sound_buffers[0x1b]->lpVtbl->Play(g_wave_sound_buffers[0x1b],0,0,0);
              }
            }
            else {
              if (g_wave_sound_buffers[0x1a] != (IDirectSoundBuffer *)0x0) {
                g_wave_sound_buffers[0x1a]->lpVtbl->Stop(g_wave_sound_buffers[0x1a]);
                g_wave_sound_buffers[0x1a]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x1a],0);
                g_wave_sound_buffers[0x1a]->lpVtbl->Play(g_wave_sound_buffers[0x1a],0,0,0);
              }
            }
          }
          else {
            if (g_wave_sound_buffers[0x19] != (IDirectSoundBuffer *)0x0) {
              g_wave_sound_buffers[0x19]->lpVtbl->Stop(g_wave_sound_buffers[0x19]);
              g_wave_sound_buffers[0x19]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x19],0);
              g_wave_sound_buffers[0x19]->lpVtbl->Play(g_wave_sound_buffers[0x19],0,0,0);
            }
          }
        }
        else {
          if (g_wave_sound_buffers[0x18] != (IDirectSoundBuffer *)0x0) {
            g_wave_sound_buffers[0x18]->lpVtbl->Stop(g_wave_sound_buffers[0x18]);
            g_wave_sound_buffers[0x18]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x18],0);
            g_wave_sound_buffers[0x18]->lpVtbl->Play(g_wave_sound_buffers[0x18],0,0,0);
          }
        }
      }
      else {
        if (g_wave_sound_buffers[0x17] != (IDirectSoundBuffer *)0x0) {
          g_wave_sound_buffers[0x17]->lpVtbl->Stop(g_wave_sound_buffers[0x17]);
          g_wave_sound_buffers[0x17]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x17],0);
          g_wave_sound_buffers[0x17]->lpVtbl->Play(g_wave_sound_buffers[0x17],0,0,0);
        }
      }
    }
  }
  if (g_result_frame > 0x258) {
    light_all(0);
    g_scene_state = 0x1a;
    result_screen_end();
  }
  return;
}

/* 0x00413010 */
void draw_number_rolling_p1(int x,int y,int value,int digits,int frame)
{
  int i;
  int d;
  int settled;    /* digits from the left that show their final value */
  int threshold;  /* frame at which digit k stops rolling: 10 * (k + 1) */
  int roll;       /* rolling digit: frame - 10 * k */

  settled = 0;
  threshold = 0;
  tm_bind_texture(g_font_texture);
  x += 0x16 - digits * 0x16;
  i = digits - 1;
  if (i >= 0) {
    roll = frame + 10;
    for (; i >= 0; i--) {
      d = (int)(value / pow(10.0,(double)i));
      threshold = threshold + 10;
      roll = roll - 10;
      if (digits - i - 1 < settled) {
        draw_digit_font_tga(x,y,d % 10);
      }
      else {
        if (digits - i - 1 != settled) {
          return;
        }
        if (frame < threshold) {
          draw_digit_font_tga(x,y,roll % 10);
        }
        else {
          draw_digit_font_tga(x,y,d % 10);
          settled = settled + 1;
        }
      }
      x = x + 0x16;
    }
  }
  return;
}

/* 0x00413100 */
void result_screen_end(void)
{
  byte flags;
  int stage;
  int p1_rank;
  int p2_rank;
  
  music_stop();
  stage = g_stage_number;
  flags = (byte)g_game_flags;
  if (((byte)g_game_flags & 1) != 0) {
    g_stage_score_judge[g_stage_number * 2] = g_players[0].score_judge;
  }
  if ((flags & 2) != 0) {
    g_stage_score_judge[stage * 2 + 1] = g_players[1].score_judge;
  }
  g_stage_scene_frame = 0;
  end_stage();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  glColor3f(1.0f,1.0f,1.0f);
  bga_set_color_alpha_scale(1.0f,1.0f);
  if (g_stage_cleared != 0) {
    switch(g_stage_number) {
    case 0:
      if (g_eeprom_image.event_mode == 1) {
        g_scene_state = 0;
        return;
      }
    case 1:
      bga_load(&g_bga_stage_transition,g_str_BGA_LT01_DAT);
      g_scene_state = 0xd;
      g_stage_number = g_stage_number + 1;
      break;
    case 2:
      if ((g_stage_score_judge[0] >= 0.9 && g_stage_score_judge[2] >= 0.9 &&
           g_stage_score_judge[4] >= 0.9) ||
          (g_stage_score_judge[1] >= 0.9 && g_stage_score_judge[3] >= 0.9 &&
           g_stage_score_judge[5] >= 0.9)) {
        bga_load(&g_bga_stage_transition,g_str_BGA_LT03_DAT);
        g_scene_state = 0xd;
        g_stage_number = g_stage_number + 1;
      }
      else {
        p1_rank = find_highscore_rank(g_players[0].total_score);
        p2_rank = find_highscore_rank(g_players[1].total_score);
        if (p1_rank != -1 || p2_rank != -1) {
          g_scene_state = 0x1b;
        }
        else {
          g_scene_state = 0x17;
        }
      }
      break;
    case 3:
      p1_rank = find_highscore_rank(g_players[0].total_score);
      p2_rank = find_highscore_rank(g_players[1].total_score);
      if (p1_rank != -1 || p2_rank != -1) {
        g_scene_state = 0x1b;
      }
      else {
        g_scene_state = 0x17;
      }
      break;
    }
  }
  else {
    g_scene_state = 0x17;
  }
  return;
}

/* 0x004132f0 */
void next_stage_transition_frame(void)
{
  int time;
  
  time = g_stage_scene_frame;
  g_stage_scene_frame = g_stage_scene_frame + 1;
  bga_draw_frame(&g_bga_stage_transition,time);
  if ((uint)g_stage_scene_frame >= 0x28) {
    unload_vsl_scene();
    tm_free_textures_by_tag(2);
    tm_set_load_tag(2);
    g_stage_scene_frame = 0;
    g_scene_state = 0x23;
  }
  return;
}
