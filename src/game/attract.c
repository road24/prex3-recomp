/* attract.c: warning, attract, start and help screens
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_BGA_R_WARN_DAT[15] = "BGA\\R_WARN.DAT";  /* 0x0043fef0 string */
static char g_str_BGA_81_DAT[11] = "BGA\\81.DAT";  /* 0x0043ff00 string */
static char g_str_bga_82_dat[11] = "bga\\82.dat";  /* 0x0043ff0c string */
static char g_str_BGA_03_DAT[11] = "BGA\\03.DAT";  /* 0x0043ff1c string */
static int g_start_music_started;
static int g_attract_frame;
static int g_start_fade_frame;
static int g_start_join_frame;

/* 0x00408bc0 */
void play_attract_light_pattern(uint step)
{
  int pattern;
  
  pattern = (int)step % 8;
  light_p1_ccfl(g_attract_light_patterns[pattern] & 0x1000,0x20);
  light_p1_ccfl(g_attract_light_patterns[pattern] & 0x100,0x40);
  light_p1_ccfl(g_attract_light_patterns[pattern] & 0x400,0x10);
  light_p1_ccfl(g_attract_light_patterns[pattern] & 0x800,4);
  light_p1_ccfl(g_attract_light_patterns[pattern] & 0x200,8);
  light_p2_ccfl(g_attract_light_patterns[pattern] & 0x1000,0x20);
  light_p2_ccfl(g_attract_light_patterns[pattern] & 0x100,0x40);
  light_p2_ccfl(g_attract_light_patterns[pattern] & 0x400,0x10);
  light_p2_ccfl(g_attract_light_patterns[pattern] & 0x800,4);
  light_p2_ccfl(g_attract_light_patterns[pattern] & 0x200,8);
  light_halogen(g_attract_light_patterns[pattern] & 4,0x600);
  light_halogen(g_attract_light_patterns[pattern] & 2,0x180);
  light_neon(g_attract_light_patterns[pattern] & 1);
  return;
}

/* 0x00408cf0 */
void warning_screen_init(void)
{
  music_stop();
  g_attract_frame = 0;
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  bga_load(&g_bga_scene,g_str_BGA_R_WARN_DAT);
  bga_set_color_alpha_scale(1.0,1.0);
  g_scene_state = 2;
  return;
}

/* 0x00408d40 */
void warning_screen_frame(void)
{
  bga_draw_frame(&g_bga_scene,g_attract_frame);
  g_attract_frame = g_attract_frame + 1;
  if (g_attract_frame >= 900) {
    g_scene_state = 3;
  }
  return;
}

/* 0x00408d70 */
void warning_screen_end(void)
{
  bga_set_color_alpha_scale(1.0,1.0);
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  g_scene_state = 0;
  return;
}

/* 0x00408da0 */
void attract_bga81_init(void)
{
  int coin_units;
  
  music_stop();
  g_attract_frame = 0;
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  coin_units = get_coin_units_or_free();
  if (coin_units != 0) {
    g_scene_state = 0;
    return;
  }
  bga_load(&g_bga_scene,g_str_BGA_81_DAT);
  bga_set_color_alpha_scale(1.0,1.0);
  g_scene_state = 5;
  return;
}

/* 0x00408e10 */
void attract_bga81_frame(void)
{
  int coin_units;
  int frame;
  
  if ((g_game_input & 0x10000) != 0) {
    attract_bga81_end();
    g_scene_state = 0x11;
    return;
  }
  if (g_attract_frame < 0x1e0) {
    coin_units = get_coin_units_or_free();
    if (coin_units == 0) {
      bga_set_color_alpha_scale(1.0,1.0);
      frame = g_attract_frame;
      g_attract_frame = g_attract_frame + 1;
      bga_draw_frame(&g_bga_scene,frame);
      goto reset_color_and_return;
    }
  }
  attract_bga81_end();
reset_color_and_return:
  glColor3f(1.0,1.0,1.0);
  return;
}

/* 0x00408e90 */
void attract_bga81_end(void)
{
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  g_scene_state = 0;
  return;
}

/* 0x00408ec0 */
void start_screen_init(void)
{
  g_start_music_started = 0;
  music_stop();
  g_attract_frame = 0;
  g_start_fade_frame = 0;
  g_start_join_frame = 0;
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  bga_load(&g_bga_scene,g_str_bga_82_dat);
  bga_set_color_alpha_scale(1.0,1.0);
  open_audio_aud(0x52);
  g_p2_mode_flags = 0;
  g_mode_flags = 0;
  g_game_flags = 0;
  g_stage_number = 0;
  g_scene_state = 0xb;
  return;
}

/* 0x00408f40 */
void start_screen_frame(void)
{
  int coin_units;
  int credits;
  char *version;
  int text_alpha;
  
  if ((g_game_input & 0x10000) != 0) {
    start_screen_end();
    g_scene_state = 0x11;
    return;
  }
  if ((g_game_flags & 3) != 0) {
    g_start_fade_frame = g_start_fade_frame + 1;
    g_start_join_frame = g_start_join_frame + 1;
  }
  if ((0x3c < g_start_join_frame) || ((g_game_flags & 3) == 3)) {
    bga_set_color_alpha_scale(1.0,1.0);
    if ((g_eeprom_image.show_help != 0) && (g_eeprom_image.event_mode == 0)) {
      help_screen_init();
      return;
    }
    song_select_init();
    return;
  }
  if ((g_attract_frame >= 0x780) && (coin_units = get_coin_units_or_free(), coin_units == 0)) {
    g_start_fade_frame = g_start_fade_frame + 1;
  }
  if (((g_game_flags & 3) == 0) && (get_coin_units_or_free() != 0)) {
    g_start_fade_frame = 0;
  }
  if (g_start_fade_frame > 0x1e) {
    bga_set_color_alpha_scale((float)((0x3c - g_start_fade_frame) * 0.033333335f),1.0);
    text_alpha = (int)((0x3c - g_start_fade_frame) * 0.033333335f);
  }
  else {
    bga_set_color_alpha_scale(1.0,1.0);
    text_alpha = 1;
  }
  if (g_attract_frame % 0x14 == 0) {
    play_attract_light_pattern(g_attract_frame / 0x14);
  }
  bga_draw_frame(&g_bga_scene,g_attract_frame % 0x19f);
  g_attract_frame = g_attract_frame + 1;
  draw_credit_display();
  coin_units = get_coin_units_or_free();
  if (((coin_units != 0) || (g_eeprom_image.demo_sound != 0)) && (g_start_music_started == 0)) {
    music_play();
    g_start_music_started = 1;
  }
  credits = get_credit_count();
  if (credits != 0) {
    if ((g_game_flags & 1) == 0) {
      bga_draw_frame(&g_bga_scene,g_attract_frame % 0x1a + g_start_screen_frame_base[g_eeprom_image.language + 8]);
    }
    if ((g_game_flags & 2) == 0) {
      bga_draw_frame(&g_bga_scene,g_attract_frame % 0x1a + g_start_screen_frame_base[g_eeprom_image.language + 0xc]);
    }
  }
  else {
    if ((g_game_flags & 1) == 0) {
      if (g_attract_frame < 0x19) {
        bga_draw_frame(&g_bga_scene,g_start_screen_frame_base[g_eeprom_image.language] + g_attract_frame);
      }
      else {
        bga_draw_frame(&g_bga_scene,g_start_screen_frame_base[g_eeprom_image.language] + 0x19 + (g_attract_frame - 0x19) % 0x1a);
      }
    }
    if ((g_game_flags & 2) == 0) {
      if (g_attract_frame < 0x19) {
        bga_draw_frame(&g_bga_scene,g_start_screen_frame_base[g_eeprom_image.language + 4] + g_attract_frame);
      }
      else {
        bga_draw_frame(&g_bga_scene,g_start_screen_frame_base[g_eeprom_image.language + 4] + 0x19 + (g_attract_frame - 0x19) % 0x1a);
      }
    }
  }
  glColor4f(0.0,0.0,0.0,(float)text_alpha);
  version = get_version_string();
  draw_text_printf(g_han,560.0,458.0,g_str__s,version);
  glColor4f(1.0,1.0,1.0,(float)text_alpha);
  version = get_version_string();
  draw_text_printf(g_han,560.0,459.0,g_str__s,version);
  if (((g_attract_frame >= 0x7bc) && (coin_units = get_coin_units_or_free(), coin_units == 0)) &&
     ((g_game_flags & 3) == 0)) {
    g_scene_state = 0xc;
  }
  if (music_poll_complete() == 1) {
    music_stop();
    music_play();
  }
  credits = get_credit_count();
  if (credits != 0) {
    if (((g_game_flags & 1) == 0) && ((g_game_input & 4) != 0)) {
      attract_cycle_reset();
      consume_credit();
      g_game_flags = g_game_flags | 1;
      if (g_wave_sound_buffers[2] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[2]->lpVtbl->Stop(g_wave_sound_buffers[2]);
        g_wave_sound_buffers[2]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[2],0);
        g_wave_sound_buffers[2]->lpVtbl->Play(g_wave_sound_buffers[2],0,0,0);
        return;
      }
    }
    else if (((g_game_flags & 2) == 0) && ((g_game_input & 0x400) != 0)) {
      attract_cycle_reset();
      consume_credit();
      g_game_flags = g_game_flags | 2;
      if (g_wave_sound_buffers[2] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[2]->lpVtbl->Stop(g_wave_sound_buffers[2]);
        g_wave_sound_buffers[2]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[2],0);
        g_wave_sound_buffers[2]->lpVtbl->Play(g_wave_sound_buffers[2],0,0,0);
        return;
      }
    }
  }
  return;
}

/* 0x004093c0 */
void start_screen_end(void)
{
  bga_set_color_alpha_scale(1.0,1.0);
  g_attract_frame = 0;
  music_stop();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  light_all(0);
  g_scene_state = 0;
  return;
}

/* 0x00409410 */
void help_screen_init(void)
{
  music_stop();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  bga_load(&g_bga_scene,g_str_BGA_03_DAT);
  glColor3f(1.0,1.0,1.0);
  bga_set_color_alpha_scale(1.0,1.0);
  if ((((byte)g_game_flags & 3) != 0) || (g_eeprom_image.demo_sound != 0)) {
    open_audio_aud(3);
    music_play();
  }
  g_scene_state = 8;
  g_attract_frame = 0;
  return;
}

/* 0x004094a0 */
void help_screen_frame(void)
{
  int units;
  
  if (g_game_input & 0x10000) {
    help_screen_end();
    g_scene_state = 0x11;
    return;
  }
  if (g_attract_frame < 0x708) {
    bga_draw_frame(&g_bga_scene,g_attract_frame++);
  }
  else {
    help_screen_end();
  }
  if (((byte)g_game_flags & 3) == 0) {
    units = get_coin_units_or_free();
    if (units != 0) {
      help_screen_end();
      return;
    }
  }
  else if ((g_game_input & 0x404) != 0) {
    if (g_wave_sound_buffers[3] != (IDirectSoundBuffer *)0x0) {
      g_wave_sound_buffers[3]->lpVtbl->Stop(g_wave_sound_buffers[3]);
      g_wave_sound_buffers[3]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[3],0);
      g_wave_sound_buffers[3]->lpVtbl->Play(g_wave_sound_buffers[3],0,0,0);
    }
    help_screen_end();
    return;
  }
  return;
}

/* 0x00409540 */
void help_screen_end(void)
{
  music_stop();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  if (((byte)g_game_flags & 3) == 0) {
    g_scene_state = 0;
    return;
  }
  song_select_init();
  return;
}
