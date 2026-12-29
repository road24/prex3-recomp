/* timer.c: 240 Hz tick counters
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static byte g_post_display_value;
static int g_coin2_poll_result;
static uint g_uptime_seconds;
static int g_coin1_poll_result;
static int g_media_tick;
static uint g_uptime_ticks;
static uint g_scene_timer_ticks;

/* 0x00405500 */
void timer_tick_240hz(void)
{
  g_uptime_ticks = g_uptime_ticks + 1;
  g_media_tick = g_media_tick + 1;
  g_scene_timer_ticks = g_scene_timer_ticks + 1;
  if (g_uptime_ticks % 0xf0 == 0) {
    g_uptime_seconds = g_uptime_seconds + 1;
  }
  if (g_scene_timer_ticks % 0x18 == 0) {
    g_post_display_value =
         (char)(((int)g_frame_count / 0x3c) % 10) * '\x10' + (char)((int)g_uptime_seconds % 10);
                    /* POST port 0x80 = MK5 two-digit diagnostic display. High digit: rendered-frame
                       seconds ((frames/60) % 10). Low digit: timer seconds (% 10). At a full 60 fps
                       both digits step together once per second; a slower frame rate makes the high
                       digit lag; a stalled render loop freezes the high digit while the low one
                       keeps counting. */
    port_out_byte(0x80,g_post_display_value);
  }
  scan_step_sensors();
  sync_media_tick_from_position();
  if ((g_uptime_ticks & 1) == 0) {
    g_coin1_poll_result = poll_coin1_switch();
    g_coin2_poll_result = poll_coin2_switch();
    if ((g_coin1_poll_result != 0) && (g_eeprom_image.coin1_coins_per_credit != 0)) {
      insert_coin(g_coin1_poll_result);
    }
    if ((g_coin2_poll_result != 0) && (g_eeprom_image.coin1_coins_per_credit != 0)) {
      insert_coin(g_coin2_poll_result);
    }
  }
  return;
}

/* 0x00405600 */
int get_uptime_ticks(void)
{
  return g_uptime_ticks;
}

/* 0x00405610 */
void set_media_tick(int tick)
{
  g_media_tick = tick;
  return;
}

/* 0x00405620 */
int get_media_tick(void)
{
  return g_media_tick;
}

/* 0x00405630 */
int get_scene_timer_ticks(void)
{
  return g_scene_timer_ticks;
}

/* 0x00405640 */
void reset_scene_timer(void)
{
  g_scene_timer_ticks = 0;
  return;
}
