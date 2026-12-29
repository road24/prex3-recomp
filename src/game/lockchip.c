/* lockchip.c: MK3 lockchip protocol
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "plat.h"
#include "game_tables.h"
#include "lockchip_emu.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static byte g_lockchip_test_challenge[32];
static byte g_lockchip_test_response[32];
static int g_lockchip_test_fail_count;
static int g_lockchip_test_pass_count;
static uint g_lockchip_test_count;

/* 0x0041cbf0 */
void lockchip_reset(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow & 0xffef;
  port_out_word(0x2ae,g_port_2ae_shadow);
  port_out_word(0x2ae,g_port_2ae_shadow);
  g_port_2ae_shadow = g_port_2ae_shadow | 0xff10;
  port_out_word(0x2ae,g_port_2ae_shadow);
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041cc50 */
void lockchip_begin(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow & 0xff7f;
  port_out_word(0x2ae,g_port_2ae_shadow);
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041cc80 */
void lockchip_end(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow | 0xff80;
  port_out_word(0x2ae,g_port_2ae_shadow);
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041ccb0 */
void lockchip_data_high(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow | 0xff40;
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041ccd0 */
void lockchip_data_low(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow & 0xffb0;
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041ccf0 */
void lockchip_clock_high(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow | 0xff20;
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041cd10 */
void lockchip_clock_low(void)
{
  g_port_2ae_shadow = g_port_2ae_shadow & 0xffd0;
  port_out_word(0x2ae,g_port_2ae_shadow);
  return;
}

/* 0x0041cd30 */
#ifdef PIU_ORIGINAL
/* the original has no wrapper: this is lockchip_dec_chunk. The byte merges (xor/and/xor) and the
   or/and pairs on one bit are bitfield stores, so the bytes are viewed through a bitfield union. */
#define lockchip_dec_chunk_ports lockchip_dec_chunk
#endif
#ifdef PIU_ORIGINAL
void lockchip_dec_chunk_ports(byte len,byte *src,byte *dest)
#else
static void lockchip_dec_chunk_ports(byte len,byte *src,byte *dest)
#endif
{
  typedef union { byte b; struct { byte b0:1; byte pad:5; byte b6:1; byte b7:1; } s; struct { byte lo2:2; byte mid:4; byte hi2:2; } t; } LcByte;
  LcByte buf[32];
  LcByte t;
  uint n;
  uint i;
  int j;
  byte r;
  byte c;

  lockchip_reset();
  lockchip_begin();
  i = 0;
  n = len;
  for (; i < n; i++) {
    len = src[i];
    buf[i].b = 0;
    for (j = 0; j < 8; j++) {
      if (len & 1) {
        lockchip_clock_low();
        lockchip_data_low();
      }
      else {
        lockchip_clock_low();
        lockchip_data_high();
      }
      lockchip_clock_high();
      len >>= 1;
      buf[i].b <<= 1;
      if (port_in_word(0x2aa) & 1) {
        buf[i].s.b0 = 1;
      }
      else {
        buf[i].s.b0 = 0;
      }
    }
  }
  buf[n].b = 0;
  for (j = 0; j < 2; j++) {
    lockchip_clock_low();
    lockchip_data_low();
    lockchip_clock_high();
    buf[n].b <<= 1;
    if (port_in_word(0x2aa) & 1) {
      buf[n].s.b6 = 1;
    }
    else {
      buf[n].s.b6 = 0;
    }
  }
  lockchip_end();
#ifndef PIU_ORIGINAL
  r = 0;   /* rebuild: the original leaves it uninitialised; all 8 bits are shifted out before it is stored */
#endif
  for (i = 0; i < n; i++) {
    t.b = buf[i].b << 2;
    t.t.lo2 = buf[i + 1].b >> 6;
    c = t.b;
    for (j = 0; j < 8; j++) {
      r <<= 1;
      if (c & 1) {
        r |= 1;
      }
      else {
        r &= 0xfe;
      }
      c >>= 1;
    }
    buf[i].b = r;
  }
  memcpy(dest,buf,n);
  return;
}

#ifdef PIU_ORIGINAL
#undef lockchip_dec_chunk_ports
#else
/* Port only, down to lockchip_show_error_and_hang: none of this is in PIU32.EXE (lockchip_mode's initialised static
   would add 4 bytes to .data, before zlib's data at 0x00442600). */
/* Lockchip selection (rebuild), PIU_LOCKCHIP:
     unset   the emulated MK3 chip answers the self-test (lockchip_self_test),
             data decryption gets the no-chip result (all 0xff), which the
             null-keyed packs in assets/PIU need (user decision, 2026-10-06)
     prex3   the emulated chip for everything (data keyed to a real chip)
     none    no chip for everything: the original's lock checks then fail and
             the game stops with "Lock Error!!!", as it would on real hardware
   The emulated chip is the pumptools software lockchip (lockchip_emu.c), which
   reproduces the binary's 100 self-test vectors (tools/test_lockchip.sh); the
   no-chip result comes from running the original code above against the port
   stub, which reads all ones. */
static int lockchip_mode(void)
{
  static int mode = -1;   /* 0 unset, 1 prex3, 2 none */
  const char *value;

  if (mode < 0) {
    value = plat_getenv("PIU_LOCKCHIP");
    mode = 0;
    if (value != NULL && strcmp(value,"prex3") == 0) mode = 1;
    if (value != NULL && strcmp(value,"none") == 0) mode = 2;
  }
  return mode;
}

void lockchip_dec_chunk(byte len,byte *src,byte *dest)
{
  if (lockchip_mode() == 1) {
    lockchip_emu_dec_chunk(len,src,dest);
  }
  else {
    lockchip_dec_chunk_ports(len,src,dest);
  }
}

/* The self-test's view of the chip (see lockchip_mode). */
static void lockchip_dec_chunk_self_test(byte len,byte *src,byte *dest)
{
  if (lockchip_mode() == 2) {
    lockchip_dec_chunk_ports(len,src,dest);
  }
  else {
    lockchip_emu_dec_chunk(len,src,dest);
  }
}

/* Shared tail of lockchip_startup_check (0x00404557) and lockchip_stage_check
   (0x00410d69) in the original: the screen-test grid, "Lock Error!!!"
   (0x0043a7c0, referenced only by the code the PC hack removed) in red, then
   an endless loop. */
void lockchip_show_error_and_hang(void)
{
  glColor3f(1.0,1.0,1.0);
  glClear(0x4000);
  draw_screen_test_grid();
  glColor3f(1.0,0.0,0.0);
  draw_text_printf(g_han,280.0,240.0,"Lock Error!!!");
  plat_swap_buffers();   /* rebuild: SwapBuffers(g_main_hdc) */
  /* rebuild: the original then called ValidateRect on the window */
  for (;;) {
  }
}
#endif

/* 0x0041ce80 */
int lockchip_self_test(void)
{
  int length;
  int i;
  int vector_offset;
  uint vector;
  int ok;
  
  memset(g_lockchip_test_challenge,0,sizeof(g_lockchip_test_challenge));
  memset(g_lockchip_test_response,0,sizeof(g_lockchip_test_response));
  vector = g_lockchip_test_count % 100;
  g_lockchip_test_count = g_lockchip_test_count + 1;
  length = (int)g_lockchip_test_lengths[vector];
  vector_offset = vector * 0x11;
  memcpy(g_lockchip_test_challenge,g_lockchip_test_challenges + vector_offset,length);
#ifdef PIU_ORIGINAL
  lockchip_dec_chunk((byte)length,g_lockchip_test_challenge,g_lockchip_test_response);
#else
  lockchip_dec_chunk_self_test((byte)length,g_lockchip_test_challenge,g_lockchip_test_response);  /* rebuild: see lockchip_mode */
#endif
  i = 0;
  if (length > 0) {
    do {
      if (g_lockchip_test_response[i] != g_lockchip_test_responses[i + vector_offset]) {
        ok = 0;
        g_lockchip_test_fail_count = g_lockchip_test_fail_count + 1;
        goto out;
      }
      i = i + 1;
    } while (i < (int)length);
  }
  g_lockchip_test_pass_count = g_lockchip_test_pass_count + 1;
  ok = 1;
out:
  return ok;
}
