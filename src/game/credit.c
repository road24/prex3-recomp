/* credit.c: credits, coins and the credit display
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "plat.h"
#include "game_tables.h"
#include "debug_hooks.h"
#include "autotest.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static int g_credit_display_frame_counter;
static uint g_last_frame_tick240;
/* used by other files too: declared in piu32.h */
uint g_frame_count;  /* 0x0093cc80 */
int g_coin_units;  /* 0x00db0164 */
uint g_key_scancode;  /* 0x00ed07d0 */
uint g_game_input_stat;  /* 0x00ed07d4 */

/* 0x00404b70 */
#ifdef PIU_ORIGINAL
void idle_frame_update(void)

{
  byte console_open;
  DWORD now_ms;
  int remaining;
  uint tick240;
  int *pressed;
  
  now_ms = timeGetTime();
  tick240 = (now_ms * 0xf0) / 1000;
  if (3 < tick240 - g_last_frame_tick240) {
    g_last_frame_tick240 = tick240;
    g_frame_count = g_frame_count + 1;
    glClear(0x4000);
    g_game_input = 0;
    g_game_input_stat = 0;
    if (g_key_scancode == 0x29) {
      console_toggle();
    }
    if (g_key_scancode == 1) {
      g_p2_high_speed = 1000;
      g_p1_high_speed = 1000;
      g_p2_scroll_speed = 1000;
      g_p1_scroll_speed = 1000;
      if (g_scene_state == 0xf) {
        end_stage();
      }
      g_scene_state = 0;
    }
    console_open = console_is_open();
    if (console_open != 0) {
      console_handle_key(g_key_char,g_key_scancode);
    }
    else {
      apply_keyboard_game_input(g_key_scancode);
    }
    g_key_char = 0;
    pressed = g_kb_p1_step_pressed;
    for (remaining = 10; remaining != 0; remaining = remaining + -1) {
      *pressed = 0;
      pressed = pressed + 1;
    }
    pressed = g_kb_p2_step_pressed;
    for (remaining = 10; remaining != 0; remaining = remaining + -1) {
      *pressed = 0;
      pressed = pressed + 1;
    }
    update_game_input();
    if ((g_autoplay != 0) || ((g_game_flags & 0x100000) != 0)) {
      g_game_input_stat = g_game_input_stat | 0x1f1f;
    }
    if ((g_scene_state != 0x12) && ((g_game_input & 0x20000) != 0)) {
      insert_coin(3);
    }
    if ((g_game_flags & 0x100000) != 0) {
      g_game_input = g_game_input & 0xffffe0e0;
    }
    if ((g_game_input & 0x40000) != 0) {
      g_coin_units = 0;
    }
    switch(g_scene_state) {
    case 0:
      attract_cycle_next();
      break;
    case 1:
      warning_screen_init();
      break;
    case 2:
      warning_screen_frame();
      break;
    case 3:
      warning_screen_end();
      break;
    case 4:
      attract_bga81_init();
      break;
    case 5:
      attract_bga81_frame();
      break;
    case 6:
      attract_bga81_end();
      break;
    /* the case blocks are in the order of the original code: 10-12 before 7-9, 0x23-0x26 before 0x1b-0x22 */
    case 10:
      start_screen_init();
      break;
    case 0xb:
      start_screen_frame();
      break;
    case 0xc:
      start_screen_end();
      break;
    case 7:
      help_screen_init();
      break;
    case 8:
      help_screen_frame();
      break;
    case 9:
      help_screen_end();
      break;
    case 0xd:
      next_stage_transition_frame();
      break;
    case 0xe:
      start_stage();
      break;
    case 0xf:
      play_stage_frame();
      break;
    case 0x10:
      end_stage();
      break;
    case 0x11:
      enter_setup_menu();
      break;
    case 0x12:
      setup_menu_frame();
      break;
    case 0x13:
      exit_setup_menu();
      break;
    case 0x14:
      stage_outro_to_result_frame();
      break;
    case 0x15:
      stage_outro_to_end_frame();
      break;
    case 0x16:
      stage_break_screen_frame();
      break;
    case 0x17:
      game_end_screen_frame();
      break;
    case 0x18:
      result_screen_init();
      break;
    case 0x19:
      result_screen_frame();
      break;
    case 0x1a:
      result_screen_end();
      break;
    case 0x23:
      song_select_init();
      break;
    case 0x24:
      song_select_intro_frame();
      break;
    case 0x25:
      song_select_frame();
      break;
    case 0x26:
      song_select_confirm();
      break;
    case 0x1b:
      name_entry_init();
      break;
    case 0x1c:
      name_entry_intro_frame();
      break;
    case 0x1d:
      name_entry_input_frame();
      break;
    case 0x1e:
      name_entry_end();
      break;
    case 0x1f:
      highscore_screen_init();
      break;
    case 0x20:
      highscore_screen_fadein_frame();
      break;
    case 0x21:
      highscore_screen_scroll_frame();
      break;
    case 0x22:
      highscore_screen_end();
    }
    if (g_draw_fps != 0) {
      draw_fps_overlay();
    }
    console_open = console_is_open();
    if (console_open != 0) {
      console_draw();
    }
    SwapBuffers(g_main_hdc);
    ValidateRect(g_main_hwnd,(RECT *)0x0);
    if (g_key_scancode == 0x43) {
      save_screenshot_tga();
    }
    g_key_scancode = 0;
  }
  return;
}
#else
void idle_frame_update(void)
{
  byte console_open;
  DWORD now_ms;
  int remaining;
  uint tick240;
  int *pressed;
  
  now_ms = plat_ticks_ms();   /* rebuild: the original: timeGetTime */
  tick240 = (now_ms * 0xf0) / 1000;
  if (3 < tick240 - g_last_frame_tick240) {
    g_last_frame_tick240 = tick240;
    g_frame_count = g_frame_count + 1;
    glClear(0x4000);
    g_game_input = 0;
    g_game_input_stat = 0;
    if (g_key_scancode == 0x29) {
      console_toggle();
    }
    if (g_key_scancode == 1) {
      g_p2_high_speed = 1000;
      g_p1_high_speed = 1000;
      g_p2_scroll_speed = 1000;
      g_p1_scroll_speed = 1000;
      if (g_scene_state == 0xf) {
        end_stage();
      }
      g_scene_state = 0;
    }
    console_open = console_is_open();
    if (console_open != 0) {
      console_handle_key(g_key_char,g_key_scancode);
    }
    else {
      apply_keyboard_game_input(g_key_scancode);
    }
    g_key_char = 0;
    pressed = g_kb_p1_step_pressed;
    for (remaining = 10; remaining != 0; remaining = remaining + -1) {
      *pressed = 0;
      pressed = pressed + 1;
    }
    pressed = g_kb_p2_step_pressed;
    for (remaining = 10; remaining != 0; remaining = remaining + -1) {
      *pressed = 0;
      pressed = pressed + 1;
    }
    update_game_input();
    if ((g_autoplay != 0) || ((g_game_flags & 0x100000) != 0)) {
      g_game_input_stat = g_game_input_stat | 0x1f1f;
    }
    if ((g_scene_state != 0x12) && ((g_game_input & 0x20000) != 0)) {
      insert_coin(3);
    }
    if ((g_game_flags & 0x100000) != 0) {
      g_game_input = g_game_input & 0xffffe0e0;
    }
    if ((g_game_input & 0x40000) != 0) {
      g_coin_units = 0;
    }
    switch(g_scene_state) {
    case 0:
      attract_cycle_next();
      break;
    case 1:
      warning_screen_init();
      break;
    case 2:
      warning_screen_frame();
      break;
    case 3:
      warning_screen_end();
      break;
    case 4:
      attract_bga81_init();
      break;
    case 5:
      attract_bga81_frame();
      break;
    case 6:
      attract_bga81_end();
      break;
    case 7:
      help_screen_init();
      break;
    case 8:
      help_screen_frame();
      break;
    case 9:
      help_screen_end();
      break;
    case 10:
      start_screen_init();
      break;
    case 0xb:
      start_screen_frame();
      break;
    case 0xc:
      start_screen_end();
      break;
    case 0xd:
      next_stage_transition_frame();
      break;
    case 0xe:
      start_stage();
      break;
    case 0xf:
      play_stage_frame();
      break;
    case 0x10:
      end_stage();
      break;
    case 0x11:
      enter_setup_menu();
      break;
    case 0x12:
      setup_menu_frame();
      break;
    case 0x13:
      exit_setup_menu();
      break;
    case 0x14:
      stage_outro_to_result_frame();
      break;
    case 0x15:
      stage_outro_to_end_frame();
      break;
    case 0x16:
      stage_break_screen_frame();
      break;
    case 0x17:
      game_end_screen_frame();
      break;
    case 0x18:
      result_screen_init();
      break;
    case 0x19:
      result_screen_frame();
      break;
    case 0x1a:
      result_screen_end();
      break;
    case 0x1b:
      name_entry_init();
      break;
    case 0x1c:
      name_entry_intro_frame();
      break;
    case 0x1d:
      name_entry_input_frame();
      break;
    case 0x1e:
      name_entry_end();
      break;
    case 0x1f:
      highscore_screen_init();
      break;
    case 0x20:
      highscore_screen_fadein_frame();
      break;
    case 0x21:
      highscore_screen_scroll_frame();
      break;
    case 0x22:
      highscore_screen_end();
      break;
    case 0x23:
      song_select_init();
      break;
    case 0x24:
      song_select_intro_frame();
      break;
    case 0x25:
      song_select_frame();
      break;
    case 0x26:
      song_select_confirm();
    }
    if (g_draw_fps != 0) {
      draw_fps_overlay();
    }
    console_open = console_is_open();
    if (console_open != 0) {
      console_draw();
    }
    if (debug_autocapture_due()) {  /* rebuild: PIU_AUTOCAPTURE, before the swap */
      save_screenshot_tga();
    }
    debug_audio_trace_frame();  /* rebuild: PIU_AUDIO_TRACE */
    debug_calibrate_frame();    /* rebuild: PIU_CALIBRATE, PIU_AUDIO_OFFSET_MS */
    autotest_frame();  /* rebuild: PIU_SCRIPT automation driver */
    plat_swap_buffers();   /* rebuild: SwapBuffers(g_main_hdc) */
    /* rebuild: the original then called ValidateRect on the window */
    if (g_key_scancode == 0x43) {
      save_screenshot_tga();
    }
    g_key_scancode = 0;
  }
  return;
}
#endif

/* 0x00404f20 */
void draw_credit_display(void)
{
  int uptime_ticks;

  if (g_eeprom_image.coin1_coins_per_credit == 0) {
    if ((g_scene_state != 0x24) && (g_scene_state != 0x25)) {
      glPushMatrix();
      glTranslatef(320.0f,16.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x17);
      glPopMatrix();
    }
    else {
      glPushMatrix();
      glTranslatef(320.0f,-16.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x17);
      glPopMatrix();
    }
  }
  else if (g_eeprom_image.event_mode == 1) {
    if (g_scene_state != 0xb) {
      glPushMatrix();
      glTranslatef(320.0f,5.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x16);
      glPopMatrix();
    }
    else {
      glPushMatrix();
      glTranslatef(320.0f,21.0f,0.0f);
      draw_textured_frame_quad(g_sprite_arrow542.frames + 0x16);
      glPopMatrix();
    }
  }
  else {
    if (g_scene_state != 0xb) {
      draw_icon_frame_at(0xeb,3,0x12);
      draw_small_number(0x146,5,g_coin_units / (int)(uint)g_eeprom_image.coin1_coins_per_credit);
      draw_icon_frame_at(0x156,5,0x14);
      draw_small_number(0x160,5,g_coin_units % (int)(uint)g_eeprom_image.coin1_coins_per_credit);
      draw_icon_frame_at(0x16c,5,0x16);
      if (g_eeprom_image.coin1_coins_per_credit >= 10) {
        draw_small_number(0x187,5,(uint)g_eeprom_image.coin1_coins_per_credit);
        draw_icon_frame_at(0x192,5,0x15);
      }
      else {
        draw_small_number(0x17c,5,(uint)g_eeprom_image.coin1_coins_per_credit);
        draw_icon_frame_at(0x188,5,0x15);
      }
    }
    else {
      draw_icon_frame_at(0xeb,37,0x12);
      draw_small_number(0x146,39,g_coin_units / (int)(uint)g_eeprom_image.coin1_coins_per_credit);
      draw_icon_frame_at(0x156,39,0x14);
      draw_small_number(0x160,39,g_coin_units % (int)(uint)g_eeprom_image.coin1_coins_per_credit);
      draw_icon_frame_at(0x16c,39,0x16);
      if (g_eeprom_image.coin1_coins_per_credit >= 10) {
        draw_small_number(0x187,39,(uint)g_eeprom_image.coin1_coins_per_credit);
        draw_icon_frame_at(0x192,39,0x15);
      }
      else {
        draw_small_number(0x17c,39,(uint)g_eeprom_image.coin1_coins_per_credit);
        draw_icon_frame_at(0x188,39,0x15);
      }
    }
  }
  if ((g_scene_state >= 0x23) && (g_scene_state <= 0x26)) {
    return;
  }
  uptime_ticks = get_uptime_ticks();
  glColor4f(1.0f,1.0f,1.0f,(float)(fabs((float)(uptime_ticks % 200 - 100) * 0.01f) + 0.2f));
  switch(g_scene_state) {
  case 0xf:
    if ((g_game_flags & 0x100000) != 0) break;
    if ((g_game_flags & 1) == 0) {
      switch (g_eeprom_image.language) {
      case 1:
        draw_icon_frame_at(0x30,0x16,0x11);
        break;
      case 2:
        draw_icon_frame_at(0x30,0x16,0x1d);
        break;
      case 3:
        draw_icon_frame_at(0x30,0x16,0x1e);
        break;
      default:
        draw_icon_frame_at(0x30,0x16,0x11);
        break;
      }
    }
    if ((g_game_flags & 2) == 0) {
      switch (g_eeprom_image.language) {
      case 1:
        draw_icon_frame_at(0x1a8,0x16,0x11);
        break;
      case 2:
        draw_icon_frame_at(0x1a8,0x16,0x1d);
        break;
      case 3:
        draw_icon_frame_at(0x1a8,0x16,0x1e);
        break;
      default:
        draw_icon_frame_at(0x1a8,0x16,0x11);
        break;
      }
    }
    break;
  case 0xb:
  case 0x23:
  case 0x24:
  case 0x25:
  case 0x26:
    if ((g_game_flags & 0xa80) == 0) break;
    if ((g_game_flags & 1) == 0) {
      switch (g_eeprom_image.language) {
      case 1:
        draw_icon_frame_at(0x30,0x16,0x11);
        break;
      case 2:
        draw_icon_frame_at(0x30,0x16,0x1d);
        break;
      case 3:
        draw_icon_frame_at(0x30,0x16,0x1e);
        break;
      default:
        draw_icon_frame_at(0x30,0x16,0x11);
        break;
      }
    }
    if ((g_game_flags & 2) == 0) {
      switch (g_eeprom_image.language) {
      case 1:
        draw_icon_frame_at(0x1a8,0x16,0x11);
        break;
      case 2:
        draw_icon_frame_at(0x1a8,0x16,0x1d);
        break;
      case 3:
        draw_icon_frame_at(0x1a8,0x16,0x1e);
        break;
      default:
        draw_icon_frame_at(0x1a8,0x16,0x11);
        break;
      }
    }
    break;
  }
  g_credit_display_frame_counter = g_credit_display_frame_counter + 1;
  if (g_credit_display_frame_counter > 0x3c) {
    g_credit_display_frame_counter = 0;
  }
  return;
}

/* 0x00405260 */
void draw_small_number(int x,int y,int value)
{
  tm_bind_texture(g_font_texture);
  do {
    draw_small_digit(x,y,value % 10);
    x = x - 12;
    value = value / 10;
  } while (value != 0);
  return;
}

/* 0x004052a0 */
void draw_small_digit(int x,int y,int digit)
{
  float s;
  float t;
  float u;
  float v;
  s = (float)(digit % 10) * 0.0546875f + 0.3046875f;
  t = (float)(digit / 10) * 0.0546875f + 0.1796875f;
  u = s + 0.0546875f; v = t + 0.0546875f;
  glBegin(7);
  glTexCoord2f(s,t);
  glVertex2i(x,y + 0xe);
  glTexCoord2f(s,v);
  glVertex2i(x,y);
  glTexCoord2f(u,v);
  glVertex2i(x + 0xe,y);
  glTexCoord2f(u,t);
  glVertex2i(x + 0xe,y + 0xe);
  glEnd();
  return;
}

/* 0x00405380 */
void insert_coin(int source)
{
  int coins_per_credit;

  if (g_eeprom_image.event_mode == 1) {
    return;
  }
  if (g_eeprom_image.coin1_coins_per_credit != 0) {
    if (source == 1) {
      g_eeprom_image.bookkeeping_coin1_count = g_eeprom_image.bookkeeping_coin1_count + 1;
      g_coin_units = g_coin_units + 1;
    }
    else if (source == 2) {
      g_eeprom_image.bookkeeping_coin2_count = g_eeprom_image.bookkeeping_coin2_count + 1;
      g_coin_units = g_coin_units +
                     (uint)g_eeprom_image.coin2_credits_per_coin *
                     (uint)g_eeprom_image.coin1_coins_per_credit;
    }
    else if (source == 3) {
      g_eeprom_image.bookkeeping_service_count = g_eeprom_image.bookkeeping_service_count + 1;
      g_coin_units = g_coin_units + 1;
    }
    coins_per_credit = (uint)g_eeprom_image.coin1_coins_per_credit;
    if (g_coin_units / coins_per_credit >= 9) {
      g_coin_units = coins_per_credit * 9;
    }
    if (g_coin_units % coins_per_credit == 0) {
      if (g_wave_sound_buffers[0x15] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[0x15]->lpVtbl->Stop(g_wave_sound_buffers[0x15]);
        g_wave_sound_buffers[0x15]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x15],0);
        g_wave_sound_buffers[0x15]->lpVtbl->Play(g_wave_sound_buffers[0x15],0,0,0);
      }
    }
    else {
      if (g_wave_sound_buffers[0] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[0]->lpVtbl->Stop(g_wave_sound_buffers[0]);
        g_wave_sound_buffers[0]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0],0);
        g_wave_sound_buffers[0]->lpVtbl->Play(g_wave_sound_buffers[0],0,0,0);
      }
    }
  }
  else {
      if (g_wave_sound_buffers[0x15] != (IDirectSoundBuffer *)0x0) {
        g_wave_sound_buffers[0x15]->lpVtbl->Stop(g_wave_sound_buffers[0x15]);
        g_wave_sound_buffers[0x15]->lpVtbl->SetCurrentPosition(g_wave_sound_buffers[0x15],0);
        g_wave_sound_buffers[0x15]->lpVtbl->Play(g_wave_sound_buffers[0x15],0,0,0);
      }
  }
  return;
}

/* 0x00405480 */
int get_credit_count(void)
{
  if ((g_eeprom_image.coin1_coins_per_credit != 0) && (g_eeprom_image.event_mode != 1)) {
    return g_coin_units / (int)(uint)g_eeprom_image.coin1_coins_per_credit;
  }
  return 99;
}

/* 0x004054b0 */
int get_coin_units_or_free(void)
{
  if (g_eeprom_image.coin1_coins_per_credit == 0 || g_eeprom_image.event_mode == 1) {
    return 99;
  }
  return g_coin_units;
}

/* 0x004054d0 */
void consume_credit(void)
{
  int credits;
  
  credits = get_credit_count();
  if ((credits != 0) && (g_eeprom_image.event_mode != 1)) {
    g_coin_units = g_coin_units - (uint)g_eeprom_image.coin1_coins_per_credit;
  }
  return;
}
