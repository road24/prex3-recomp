/* io_arcade.c: pads, lamps, coins (port I/O)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "plat.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static uint g_game_input_up;
static uint g_input_released;
static OutPortWords g_ccfl_cmd;
static uint g_input_held_prev;
static uint g_input_pressed;
static uint g_sensor_scan_phase;
static ushort g_coin1_switch_prev;
static ushort g_coin2_switch_prev;
/* used by other files too: declared in piu32.h */
PadSensorBits g_p1_sensor;  /* 0x00f3ee64 */
uint g_input_held;  /* 0x00f3ee68 */
PadSensorBits g_p2_sensor;  /* 0x00f3ee6c */

/* 0x0041aab0 */
void scan_step_sensors(void)
{
  /* The scan phase is a 2-bit field of each output port word (OutPortWord), and each sensor word keeps one nibble
     per sensor in its low 16 bits plus a 4-bit field for the fifth sensor (PadSensorBits): the original updates them
     as bitfields (byte load of the field, and/or on the word). See the types in piu32.h. */
  ushort in1;
  ushort in2;
  int i;

  for (i = 200; i != 0; i--) {
    port_in_word(0x2a4);
  }
  switch (g_sensor_scan_phase++ & 3) {
  case 0:
    g_ccfl_cmd.p1.s.sel = 0;
    port_out_word(0x2a0,g_ccfl_cmd.p1.all);
    g_ccfl_cmd.p2.s.sel = 0;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    in1 = ~(port_in_word(0x2a4) & 0x1f);
    in2 = ~(port_in_word(0x2a6) & 0x1f);
    g_p1_sensor.all &= 0xffffeeee;
    g_p1_sensor.s.hi &= 0xe;
    g_p2_sensor.all &= 0xffffeeee;
    g_p1_sensor.all |= ((in1 & 1) | (in1 & 2) << 3 | (in1 & 4) << 6 | (in1 & 8) << 9);
    g_p1_sensor.s.hi |= (in1 & 0x10) >> 4;
    g_p2_sensor.s.hi &= 0xe;
    g_p2_sensor.all |= ((in2 & 1) | (in2 & 2) << 3 | (in2 & 4) << 6 | (in2 & 8) << 9);
    g_p2_sensor.s.hi |= (in2 & 0x10) >> 4;
    break;
  case 1:
    g_ccfl_cmd.p1.s.sel = 1;
    port_out_word(0x2a0,g_ccfl_cmd.p1.all);
    g_ccfl_cmd.p2.s.sel = 1;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    in1 = ~(port_in_word(0x2a4) & 0x1f);
    in2 = ~(port_in_word(0x2a6) & 0x1f);
    g_p1_sensor.all &= 0xffffdddd;
    g_p1_sensor.s.hi &= 0xd;
    g_p2_sensor.all &= 0xffffdddd;
    g_p1_sensor.all |= ((in1 & 1) | (in1 & 2) << 3 | (in1 & 4) << 6 | (in1 & 8) << 9) << 1;
    g_p1_sensor.s.hi |= (in1 & 0x10) >> 3;
    g_p2_sensor.s.hi &= 0xd;
    g_p2_sensor.all |= ((in2 & 1) | (in2 & 2) << 3 | (in2 & 4) << 6 | (in2 & 8) << 9) << 1;
    g_p2_sensor.s.hi |= (in2 & 0x10) >> 3;
    break;
  case 2:
    g_ccfl_cmd.p1.s.sel = 2;
    port_out_word(0x2a0,g_ccfl_cmd.p1.all);
    g_ccfl_cmd.p2.s.sel = 2;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    in1 = ~(port_in_word(0x2a4) & 0x1f);
    in2 = ~(port_in_word(0x2a6) & 0x1f);
    g_p1_sensor.all &= 0xffffbbbb;
    g_p1_sensor.s.hi &= 0xb;
    g_p2_sensor.all &= 0xffffbbbb;
    g_p1_sensor.all |= ((in1 & 1) | (in1 & 2) << 3 | (in1 & 4) << 6 | (in1 & 8) << 9) << 2;
    g_p1_sensor.s.hi |= (in1 & 0x10) >> 2;
    g_p2_sensor.s.hi &= 0xb;
    g_p2_sensor.all |= ((in2 & 1) | (in2 & 2) << 3 | (in2 & 4) << 6 | (in2 & 8) << 9) << 2;
    g_p2_sensor.s.hi |= (in2 & 0x10) >> 2;
    break;
  case 3:
    g_ccfl_cmd.p1.s.sel = 3;
    port_out_word(0x2a0,g_ccfl_cmd.p1.all);
    g_ccfl_cmd.p2.s.sel = 3;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    in1 = ~(port_in_word(0x2a4) & 0x1f);
    in2 = ~(port_in_word(0x2a6) & 0x1f);
    g_p1_sensor.all &= 0xffff7777;
    g_p1_sensor.s.hi &= 0x7;
    g_p2_sensor.all &= 0xffff7777;
    g_p1_sensor.all |= ((in1 & 1) | (in1 & 2) << 3 | (in1 & 4) << 6 | (in1 & 8) << 9) << 3;
    g_p1_sensor.s.hi |= (in1 & 0x10) >> 1;
    g_p2_sensor.s.hi &= 0x7;
    g_p2_sensor.all |= ((in2 & 1) | (in2 & 2) << 3 | (in2 & 4) << 6 | (in2 & 8) << 9) << 3;
    g_p2_sensor.s.hi |= (in2 & 0x10) >> 1;
    break;
  }
  return;
}

/* 0x0041b060 */
void light_all(int on)
{
  if (on != 0) {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all | 0x47c;
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | 0x7fc;
  }
  else {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all & 0xfb83;
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & 0xf803;
  }
  port_out_word(0x2a0,g_ccfl_cmd.p1.all);
  port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  return;
}

/* 0x0041b0c0 */
void light_neon(int on)
{
  if (on != 0) {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all | 0x400;
  }
  else {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all & 0xfbff;
  }
  port_out_word(0x2a0,g_ccfl_cmd.p1.all);
  return;
}

/* 0x0041b0f0 */
void light_halogen(int on,ushort mask)
{
  if (on != 0) {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | mask;
  }
  else {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & ~mask;
  }
  port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  return;
}

/* 0x0041b130 */
void light_p1_ccfl(int on,ushort mask)
{
  if (on != 0) {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all | mask;
  }
  else {
    g_ccfl_cmd.p1.all = g_ccfl_cmd.p1.all & ~mask;
  }
  port_out_word(0x2a0,g_ccfl_cmd.p1.all);
  return;
}

/* 0x0041b170 */
void light_p2_ccfl(int on,ushort mask)
{
  if (on != 0) {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | mask;
  }
  else {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & ~mask;
  }
  port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  return;
}

/* 0x0041b1b0 */
int poll_coin1_switch(void)
{
  ushort port_value;
  ushort coin_switch;

  if (g_coin1_debounce < 0xf0) {
    g_coin1_debounce = g_coin1_debounce + 1;
  }
  port_value = port_in_word(0x2a4);
  coin_switch = (ushort)(~(uint)port_value >> 10) & 1;
  if (((g_coin1_switch_prev == 0) && (coin_switch != 0)) && (8 < g_coin1_debounce)) {
    g_coin1_switch_prev = coin_switch;
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | 0x1000;
    g_coin1_debounce = 0;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    return 1;
  }
  if (g_coin1_debounce == 0xc) {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & 0xefff;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  }
  g_coin1_switch_prev = coin_switch;
  return 0;
}

/* 0x0041b260 */
int poll_coin2_switch(void)
{
  ushort port_value;
  ushort coin_switch;
  
  if (g_coin2_debounce < 0xf0) {
    g_coin2_debounce = g_coin2_debounce + 1;
  }
  port_value = port_in_word(0x2a6);
  coin_switch = (ushort)(~(uint)port_value >> 10) & 1;
  if (((g_coin2_switch_prev == 0) && (coin_switch != 0)) && (8 < g_coin2_debounce)) {
    g_coin2_switch_prev = coin_switch;
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | 0x800;
    g_coin2_debounce = 0;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
    return 2;
  }
  if (g_coin2_debounce == 0xc) {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & 0xf7ff;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  }
  g_coin2_switch_prev = coin_switch;
  return 0;
}

/* 0x0041b310 */
void set_coin_counter2(int on)
{
  if (on != 0) {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all | 0x800;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  }
  else {
    g_ccfl_cmd.p2.all = g_ccfl_cmd.p2.all & 0xf7ff;
    port_out_word(0x2a2,g_ccfl_cmd.p2.all);
  }
  return;
}

/* 0x0041b340 */
void update_game_input(void)
{
  ushort p1_switches;
  ushort p2_switches;
  
  g_input_held = 0;
  g_input_pressed = 0;
  g_input_released = 0;
  p1_switches = port_in_word(0x2a4) & 0xc600;
  p2_switches = port_in_word(0x2a6) & 0x400;
  if ((g_p1_sensor.all & 0xf) != 0) {
    g_input_held = g_input_held | 8;
  }
  if ((g_p1_sensor.all & 0xf0) != 0) {
    g_input_held = g_input_held | 0x10;
  }
  if ((g_p1_sensor.all & 0xf00) != 0) {
    g_input_held = g_input_held | 4;
  }
  if ((g_p1_sensor.all & 0xf000) != 0) {
    g_input_held = g_input_held | 1;
  }
  if (g_p1_sensor.s.hi != 0) {
    g_input_held = g_input_held | 2;
  }
  if ((g_p2_sensor.all & 0xf) != 0) {
    g_input_held = g_input_held | 0x800;
  }
  if ((g_p2_sensor.all & 0xf0) != 0) {
    g_input_held = g_input_held | 0x1000;
  }
  if ((g_p2_sensor.all & 0xf00) != 0) {
    g_input_held = g_input_held | 0x400;
  }
  if ((g_p2_sensor.all & 0xf000) != 0) {
    g_input_held = g_input_held | 0x100;
  }
  if (g_p2_sensor.s.hi != 0) {
    g_input_held = g_input_held | 0x200;
  }
  if ((p1_switches & 0x400) == 0) {
    g_input_held = g_input_held | 0x100000;
  }
  if ((p1_switches & 0x200) == 0) {
    g_input_held = g_input_held | 0x10000;
  }
  if ((p1_switches & 0x4000) == 0) {
    g_input_held = g_input_held | 0x20000;
  }
  if ((p1_switches & 0x8000) == 0) {
    g_input_held = g_input_held | 0x40000;
  }
  if ((p2_switches & 0x400) == 0) {
    g_input_held = g_input_held | 0x200000;
  }
  if (((g_input_held & 1) != 0) && ((g_input_held_prev & 1) == 0)) {
    g_input_pressed = g_input_pressed | 1;
  }
  if (((g_input_held & 2) != 0) && ((g_input_held_prev & 2) == 0)) {
    g_input_pressed = g_input_pressed | 2;
  }
  if (((g_input_held & 4) != 0) && ((g_input_held_prev & 4) == 0)) {
    g_input_pressed = g_input_pressed | 4;
  }
  if (((g_input_held & 8) != 0) && ((g_input_held_prev & 8) == 0)) {
    g_input_pressed = g_input_pressed | 8;
  }
  if (((g_input_held & 0x10) != 0) && ((g_input_held_prev & 0x10) == 0)) {
    g_input_pressed = g_input_pressed | 0x10;
  }
  if (((g_input_held & 0x100) != 0) && ((g_input_held_prev & 0x100) == 0)) {
    g_input_pressed = g_input_pressed | 0x100;
  }
  if (((g_input_held & 0x200) != 0) && ((g_input_held_prev & 0x200) == 0)) {
    g_input_pressed = g_input_pressed | 0x200;
  }
  if (((g_input_held & 0x400) != 0) && ((g_input_held_prev & 0x400) == 0)) {
    g_input_pressed = g_input_pressed | 0x400;
  }
  if (((g_input_held & 0x800) != 0) && ((g_input_held_prev & 0x800) == 0)) {
    g_input_pressed = g_input_pressed | 0x800;
  }
  if (((g_input_held & 0x1000) != 0) && ((g_input_held_prev & 0x1000) == 0)) {
    g_input_pressed = g_input_pressed | 0x1000;
  }
  if (((g_input_held & 0x10000) != 0) && ((g_input_held_prev & 0x10000) == 0)) {
    g_input_pressed = g_input_pressed | 0x10000;
  }
  if (((g_input_held & 0x20000) != 0) && ((g_input_held_prev & 0x20000) == 0)) {
    g_input_pressed = g_input_pressed | 0x20000;
  }
  if (((g_input_held & 0x40000) != 0) && ((g_input_held_prev & 0x40000) == 0)) {
    g_input_pressed = g_input_pressed | 0x40000;
  }
  if (((g_input_held & 1) == 0) && ((g_input_held_prev & 1) != 0)) {
    g_input_released = g_input_released | 1;
  }
  if (((g_input_held & 2) == 0) && ((g_input_held_prev & 2) != 0)) {
    g_input_released = g_input_released | 2;
  }
  if (((g_input_held & 4) == 0) && ((g_input_held_prev & 4) != 0)) {
    g_input_released = g_input_released | 4;
  }
  if (((g_input_held & 8) == 0) && ((g_input_held_prev & 8) != 0)) {
    g_input_released = g_input_released | 8;
  }
  if (((g_input_held & 0x10) == 0) && ((g_input_held_prev & 0x10) != 0)) {
    g_input_released = g_input_released | 0x10;
  }
  if (((g_input_held & 0x100) == 0) && ((g_input_held_prev & 0x100) != 0)) {
    g_input_released = g_input_released | 0x100;
  }
  if (((g_input_held & 0x200) == 0) && ((g_input_held_prev & 0x200) != 0)) {
    g_input_released = g_input_released | 0x200;
  }
  if (((g_input_held & 0x400) == 0) && ((g_input_held_prev & 0x400) != 0)) {
    g_input_released = g_input_released | 0x400;
  }
  if (((g_input_held & 0x800) == 0) && ((g_input_held_prev & 0x800) != 0)) {
    g_input_released = g_input_released | 0x800;
  }
  if (((g_input_held & 0x1000) == 0) && ((g_input_held_prev & 0x1000) != 0)) {
    g_input_released = g_input_released | 0x1000;
  }
  if (((g_input_held & 0x10000) == 0) && ((g_input_held_prev & 0x10000) != 0)) {
    g_input_released = g_input_released | 0x10000;
  }
  if (((g_input_held & 0x20000) == 0) && ((g_input_held_prev & 0x20000) != 0)) {
    g_input_released = g_input_released | 0x20000;
  }
  if (((g_input_held & 0x40000) == 0) && ((g_input_held_prev & 0x40000) != 0)) {
    g_input_released = g_input_released | 0x40000;
  }
  g_game_input = g_game_input | g_input_pressed;
  g_game_input_up = g_input_released;
  g_game_input_stat = g_game_input_stat | g_input_held;
  g_input_held_prev = g_input_held;
  if ((((g_game_flags & 0x100000) == 0) && (g_scene_state == 0xf)) || (g_scene_state == 0x12)) {
    if ((g_input_pressed & 1) != 0) {
      light_p1_ccfl(1,0x20);
    }
    if ((g_input_pressed & 2) != 0) {
      light_p1_ccfl(1,0x40);
    }
    if ((g_input_pressed & 4) != 0) {
      light_p1_ccfl(1,0x10);
    }
    if ((g_input_pressed & 8) != 0) {
      light_p1_ccfl(1,4);
    }
    if ((g_input_pressed & 0x10) != 0) {
      light_p1_ccfl(1,8);
    }
    if ((g_input_pressed & 0x100) != 0) {
      light_p2_ccfl(1,0x20);
    }
    if ((g_input_pressed & 0x200) != 0) {
      light_p2_ccfl(1,0x40);
    }
    if ((g_input_pressed & 0x400) != 0) {
      light_p2_ccfl(1,0x10);
    }
    if ((g_input_pressed & 0x800) != 0) {
      light_p2_ccfl(1,4);
    }
    if ((g_input_pressed & 0x1000) != 0) {
      light_p2_ccfl(1,8);
    }
    if ((g_input_released & 1) != 0) {
      light_p1_ccfl(0,0x20);
    }
    if ((g_input_released & 2) != 0) {
      light_p1_ccfl(0,0x40);
    }
    if ((g_input_released & 4) != 0) {
      light_p1_ccfl(0,0x10);
    }
    if ((g_input_released & 8) != 0) {
      light_p1_ccfl(0,4);
    }
    if ((g_input_released & 0x10) != 0) {
      light_p1_ccfl(0,8);
    }
    if ((g_input_released & 0x100) != 0) {
      light_p2_ccfl(0,0x20);
    }
    if ((g_input_released & 0x200) != 0) {
      light_p2_ccfl(0,0x40);
    }
    if ((g_input_released & 0x400) != 0) {
      light_p2_ccfl(0,0x10);
    }
    if ((g_input_released & 0x800) != 0) {
      light_p2_ccfl(0,4);
    }
    if ((g_input_released & 0x1000) != 0) {
      light_p2_ccfl(0,8);
    }
  }
  return;
}

/* 0x0041b920 */
#ifdef PIU_ORIGINAL
void flash_lights_at_startup(void)

{
  set_coin_counter2(0);
  light_all(1);
  Sleep(500);
  light_all(0);
  return;
}
#else
void flash_lights_at_startup(void)
{
  set_coin_counter2(0);
  light_all(1);
  plat_sleep_ms(500);   /* rebuild: the original: Sleep */
  light_all(0);
  return;
}
#endif

/* 0x0041b950 */
#ifdef PIU_ORIGINAL
void io_arcade_uninitialize(void)

{
  Sleep(100);
  light_all(0);
  return;
}
#else
void io_arcade_uninitialize(void)
{
  plat_sleep_ms(100);   /* rebuild: the original: Sleep */
  light_all(0);
  return;
}
#endif
