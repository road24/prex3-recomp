/* keyboard.c: PIUKEY.CFG keyboard map (dead in this build)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "vfs.h"   /* rebuild: file access through the VFS */

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str__02x__02x__02x__02x__02x__02x__0[46] = "%02x %02x %02x %02x %02x %02x %02x %02x %02x\n";  /* 0x0043a5e4 string */
static char g_str____OK[7] = "...OK\n";  /* 0x0043a614 string */
static char g_str____FALSE[10] = "...FALSE\n";  /* 0x0043a61c string */
static char g_str_piukey_cfg[11] = "piukey.cfg";  /* 0x0043a628 string */
static char g_str_KEYInitialize___LOADING_PIUKEY_C[36] = "KEYInitialize : LOADING PIUKEY.CFG\n";  /* 0x0043a634 string */
static byte g_piukey_scancodes[18];
/* used by other files too: declared in piu32.h */
uint g_game_input;  /* 0x00ecac54 */
LogObject g_log_object;  /* 0x00ecac5c */

/* 0x00403db0 */
/* rebuild: the original read the two lines with fscanf on a text-mode FILE */
#ifdef PIU_ORIGINAL
void load_piukey_config(void)

{
  void *stream;
  
  g_piukey_scancodes[0] = 0x2c;
  g_piukey_scancodes[1] = 0x2d;
  g_piukey_scancodes[2] = 0x2e;
  g_piukey_scancodes[3] = 0x1e;
  g_piukey_scancodes[4] = 0x1f;
  g_piukey_scancodes[5] = 0x20;
  g_piukey_scancodes[6] = 0x10;
  g_piukey_scancodes[7] = 0x11;
  g_piukey_scancodes[8] = 0x12;
  g_piukey_scancodes[9] = 0x4f;
  g_piukey_scancodes[10] = 0x50;
  g_piukey_scancodes[0xb] = 0x51;
  g_piukey_scancodes[0xc] = 0x4b;
  g_piukey_scancodes[0xd] = 0x4c;
  g_piukey_scancodes[0xe] = 0x4d;
  g_piukey_scancodes[0xf] = 0x47;
  g_piukey_scancodes[0x10] = 0x48;
  g_piukey_scancodes[0x11] = 0x49;
  log_printf_noop(&g_log_object,g_str_KEYInitialize___LOADING_PIUKEY_C);
  stream = fopen(g_str_piukey_cfg,g_str_rt);
  if (stream == (void *)0x0) {
    log_printf_noop(&g_log_object,g_str____FALSE);
    return;
  }
  log_printf_noop(&g_log_object,g_str____OK);
  fscanf(stream,g_str__02x__02x__02x__02x__02x__02x__0,g_piukey_scancodes,0x93cc85,0x93cc86,
         0x93cc87,0x93cc88,0x93cc89,0x93cc8a,0x93cc8b,0x93cc8c);
  fscanf(stream,g_str__02x__02x__02x__02x__02x__02x__0,0x93cc8d,0x93cc8e,0x93cc8f,0x93cc90,
         0x93cc91,0x93cc92,0x93cc93,0x93cc94,0x93cc95);
  fclose(stream);
  return;
}
#else
void load_piukey_config(void)
{
  void *stream;
  char line[256];   /* rebuild: each line is read with vfs_gets and scanned */
  
  g_piukey_scancodes[0] = 0x2c;
  g_piukey_scancodes[1] = 0x2d;
  g_piukey_scancodes[2] = 0x2e;
  g_piukey_scancodes[3] = 0x1e;
  g_piukey_scancodes[4] = 0x1f;
  g_piukey_scancodes[5] = 0x20;
  g_piukey_scancodes[6] = 0x10;
  g_piukey_scancodes[7] = 0x11;
  g_piukey_scancodes[8] = 0x12;
  g_piukey_scancodes[9] = 0x4f;
  g_piukey_scancodes[10] = 0x50;
  g_piukey_scancodes[0xb] = 0x51;
  g_piukey_scancodes[0xc] = 0x4b;
  g_piukey_scancodes[0xd] = 0x4c;
  g_piukey_scancodes[0xe] = 0x4d;
  g_piukey_scancodes[0xf] = 0x47;
  g_piukey_scancodes[0x10] = 0x48;
  g_piukey_scancodes[0x11] = 0x49;
  log_printf_noop(&g_log_object,g_str_KEYInitialize___LOADING_PIUKEY_C);
  stream = vfs_open(g_str_piukey_cfg,g_str_rt);
  if (stream == (void *)0x0) {
    log_printf_noop(&g_log_object,g_str____FALSE);
    return;
  }
  log_printf_noop(&g_log_object,g_str____OK);
  if (vfs_gets(line,sizeof(line),stream) != NULL) sscanf(line,g_str__02x__02x__02x__02x__02x__02x__0,g_piukey_scancodes,&g_piukey_scancodes[0x1],&g_piukey_scancodes[0x2],
         &g_piukey_scancodes[0x3],&g_piukey_scancodes[0x4],&g_piukey_scancodes[0x5],&g_piukey_scancodes[0x6],&g_piukey_scancodes[0x7],&g_piukey_scancodes[0x8]);
  if (vfs_gets(line,sizeof(line),stream) != NULL) sscanf(line,g_str__02x__02x__02x__02x__02x__02x__0,&g_piukey_scancodes[0x9],&g_piukey_scancodes[0xa],&g_piukey_scancodes[0xb],&g_piukey_scancodes[0xc],
         &g_piukey_scancodes[0xd],&g_piukey_scancodes[0xe],&g_piukey_scancodes[0xf],&g_piukey_scancodes[0x10],&g_piukey_scancodes[0x11]);
  vfs_close(stream);
  return;
}
#endif

/* 0x00403f00 */
void apply_keyboard_game_input(int key)
{
  switch(key) {
  case 2:
    g_p1_high_speed = 1000;
    g_p2_high_speed = 1000;
    return;
  case 3:
    g_p1_high_speed = 2000;
    g_p2_high_speed = 2000;
    return;
  case 4:
    g_p1_high_speed = 3000;
    g_p2_high_speed = 3000;
    return;
  case 5:
    g_p1_high_speed = 4000;
    g_p2_high_speed = 4000;
    return;
  case 6:
    g_p1_high_speed = 5000;
    g_p2_high_speed = 5000;
    return;
  case 7:
    g_p1_high_speed = 6000;
    g_p2_high_speed = 6000;
    return;
  case 8:
    g_p1_high_speed = 7000;
    g_p2_high_speed = 7000;
    return;
  case 9:
    g_p1_high_speed = 8000;
    g_p2_high_speed = 8000;
    return;
  case 0x3b:
    g_game_input = g_game_input | 0x10000;
    return;
  case 0x3c:
    g_game_input = g_game_input | 0x20000;
    return;
  case 0x3f:
    g_game_input = g_game_input | 0x100000;
    return;
  case 0x40:
    g_game_input = g_game_input | 0x200000;
    return;
  case 1:
  case 0x3d:
    g_game_input = g_game_input | 0x40000;
    break;
  }
  return;
}
