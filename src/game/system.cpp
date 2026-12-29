/* system.c: startup, shutdown, attract cycle, FPS overlay
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "vfs.h"   /* rebuild: file access through the VFS */
#include "lockchip_emu.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_colon_space[3] = ": ";  /* 0x0043a5b4 char[3] */
static char g_str_BT_MC02_SPR[12] = "BT_MC02.SPR";  /* 0x0043a658 string */
static char g_str_BT_MC01_SPR[12] = "BT_MC01.SPR";  /* 0x0043a664 string */
static char g_str_HD05_SPR[9] = "HD05.SPR";  /* 0x0043a670 string */
static char g_str_HD03_SPR[9] = "HD03.SPR";  /* 0x0043a67c string */
static char g_str_HD02_SPR[9] = "HD02.SPR";  /* 0x0043a688 string */
static char g_str_HD01_SPR[9] = "HD01.SPR";  /* 0x0043a694 string */
static char g_str_m05_spr[8] = "m05.spr";  /* 0x0043a6a0 string */
static char g_str_m04_spr[8] = "m04.spr";  /* 0x0043a6a8 string */
static char g_str_m03_spr[8] = "m03.spr";  /* 0x0043a6b0 string */
static char g_str_m02_spr[8] = "m02.spr";  /* 0x0043a6b8 string */
static char g_str_m01_spr[8] = "m01.spr";  /* 0x0043a6c0 string */
static char g_str_w05_spr[8] = "w05.spr";  /* 0x0043a6c8 string */
static char g_str_05_spr[7] = "05.spr";  /* 0x0043a6d0 string */
static char g_str_w04_spr[8] = "w04.spr";  /* 0x0043a6d8 string */
static char g_str_w03_spr[8] = "w03.spr";  /* 0x0043a6e0 string */
static char g_str_04_spr[7] = "04.spr";  /* 0x0043a6e8 string */
static char g_str_03_spr[7] = "03.spr";  /* 0x0043a6f0 string */
static char g_str_w02_spr[8] = "w02.spr";  /* 0x0043a6f8 string */
static char g_str_w01_spr[8] = "w01.spr";  /* 0x0043a700 string */
static char g_str_02_spr[7] = "02.spr";  /* 0x0043a708 string */
static char g_str_01_spr[7] = "01.spr";  /* 0x0043a710 string */
static char g_str_arrowf_spr[11] = "arrowf.spr";  /* 0x0043a718 string */
static char g_str_arrowETC_sp2[13] = "arrowETC.sp2";  /* 0x0043a724 string */
static char g_str_arrow545_sp2[13] = "arrow545.sp2";  /* 0x0043a734 string */
static char g_str_arrow544_sp2[13] = "arrow544.sp2";  /* 0x0043a744 string */
static char g_str_arrow543_sp2[13] = "arrow543.sp2";  /* 0x0043a754 string */
static char g_str_arrow542_sp2[13] = "arrow542.sp2";  /* 0x0043a764 string */
static char g_str_arrow541_sp2[13] = "arrow541.sp2";  /* 0x0043a774 string */
static char g_str_dec00_tga[10] = "dec00.tga";  /* 0x0043a784 string */
static char g_str_BGA_00_DAT[11] = "BGA\\00.DAT";  /* 0x0043a79c string */
static char g_str___cap_pr__03d_TGA[18] = ".\\cap\\pr_%03d.TGA";  /* 0x0043a7ac string */
static char g_str_STAGE_CFG[10] = "STAGE.CFG";  /* 0x0043a7d0 string */
static char g_str_LOAD_ERR_TIMEOUT___d__d__d[27] = "LOAD/ERR/TIMEOUT: %d/%d/%d";  /* 0x0043a7dc string */
static char g_str_FPS___3_1f[11] = "FPS: %3.1f";  /* 0x0043a7f8 string */
static char g_str_PLTIME___02d_c_02d_c_02d[25] = "PLTIME: %02d%c%02d%c%02d";  /* 0x0043a804 string */
static char g_str_UPTIME___02d_c_02d_c_02d[25] = "UPTIME: %02d%c%02d%c%02d";  /* 0x0043a820 string */
static int g_attract_cycle_index;
static char g_start_directory[120];
static Sprite g_sprite_w04;
static CHAR g_dir_change_path[128];
static int g_demo_song_counter;
static Sprite g_sprite_bt_mc02;
static Sprite g_sprite_m03;
static char g_debug_status_line_text[80];  /* draw_debug_status_line (0x404770): vsprintf target, then drawn with font_printf_8px; no other reference */
static uint g_init_subsystems_write_only_1;  /* one reference in PIU32.EXE: init_subsystems stores 1 (0x404736); never read, meaning unproven */
static uint g_dir_suffix_index;
static float g_fps_value;  /* draw_fps_overlay: frames * 240 / elapsed ticks (fstp 0x404852), printed with "FPS : %3.1f" and compared with 57.0 */
static int g_fps_frame_count;
static int g_fps_last_tick;
/* used by other files too: declared in piu32.h */
int g_screenshot_index;  /* 0x00ed07fc */
Sprite g_sprite_arrow545;  /* 0x009306a8 */
Sprite g_sprite_arrow542;  /* 0x009315d8 */
Sprite g_sprite_arrow544;  /* 0x00932508 */
Sprite g_sprite_arrow541;  /* 0x00933438 */
Sprite g_sprite_arrow543;  /* 0x00934368 */
Sprite g_sprite_01;  /* 0x00935320 */
Sprite g_sprite_02;  /* 0x0093624c */
Sprite g_sprite_w03;  /* 0x00937178 */
Sprite g_sprite_03;  /* 0x00938fd0 */
Sprite g_sprite_04;  /* 0x00939efc */
Sprite g_sprite_05;  /* 0x0093ae28 */
Sprite g_sprite_w05;  /* 0x0093bd54 */
Sprite g_sprite_hd01;  /* 0x00a57808 */
Sprite g_sprite_hd02;  /* 0x00a58734 */
Sprite g_sprite_hd03;  /* 0x00a59660 */
Sprite g_sprite_hd05;  /* 0x00a5a58c */
Sprite g_sprite_w01;  /* 0x00dab570 */
Sprite g_sprite_w02;  /* 0x00dac49c */
Sprite g_sprite_arrowetc;  /* 0x00dad3d0 */
Sprite g_sprite_bt_mc01;  /* 0x00dae300 */
int g_dec00_texture;  /* 0x00ecac58 */
Sprite g_sprite_m01;  /* 0x00ecac68 */
Sprite g_sprite_m02;  /* 0x00ecbb94 */
Sprite g_sprite_m04;  /* 0x00ecd9ec */
Sprite g_sprite_m05;  /* 0x00ece918 */
int g_file_load_error_count;  /* 0x00ecf89c */
Sprite g_sprite_arrowf;  /* 0x00ecf8a0 */
int g_file_load_count;  /* 0x00ed07d8 */
Han *g_han;  /* 0x00ed07f4 */

#ifdef PIU_ORIGINAL
#include <direct.h>   /* _getcwd, for the matching build only */
#endif

/* 0x00404050 */
void load_startup_resources(void)
{
  tm_set_load_tag(1);
  g_current_res_pack = res_load(g_str_BGA_00_DAT);
  g_font_texture = tm_load_texture(g_str_font_tga);
  g_dec00_texture = tm_load_texture(g_str_dec00_tga);
  sp_load_sprite(&g_sprite_arrow541,g_str_arrow541_sp2);
  sp_load_sprite(&g_sprite_arrow542,g_str_arrow542_sp2);
  sp_load_sprite(&g_sprite_arrow543,g_str_arrow543_sp2);
  sp_load_sprite(&g_sprite_arrow544,g_str_arrow544_sp2);
  sp_load_sprite(&g_sprite_arrow545,g_str_arrow545_sp2);
  sp_load_sprite(&g_sprite_arrowetc,g_str_arrowETC_sp2);
  sp_load_sprite(&g_sprite_arrowf,g_str_arrowf_spr);
  sp_load_sprite(&g_sprite_01,g_str_01_spr);
  sp_load_sprite(&g_sprite_02,g_str_02_spr);
  sp_load_sprite(&g_sprite_w01,g_str_w01_spr);
  sp_load_sprite(&g_sprite_w02,g_str_w02_spr);
  sp_load_sprite(&g_sprite_03,g_str_03_spr);
  sp_load_sprite(&g_sprite_04,g_str_04_spr);
  sp_load_sprite(&g_sprite_w03,g_str_w03_spr);
  sp_load_sprite(&g_sprite_w04,g_str_w04_spr);
  sp_load_sprite(&g_sprite_05,g_str_05_spr);
  sp_load_sprite(&g_sprite_w05,g_str_w05_spr);
  sp_load_sprite(&g_sprite_m01,g_str_m01_spr);
  sp_load_sprite(&g_sprite_m02,g_str_m02_spr);
  sp_load_sprite(&g_sprite_m03,g_str_m03_spr);
  sp_load_sprite(&g_sprite_m04,g_str_m04_spr);
  sp_load_sprite(&g_sprite_m05,g_str_m05_spr);
  sp_load_sprite(&g_sprite_hd01,g_str_HD01_SPR);
  sp_load_sprite(&g_sprite_hd02,g_str_HD02_SPR);
  sp_load_sprite(&g_sprite_hd03,g_str_HD03_SPR);
  sp_load_sprite(&g_sprite_hd05,g_str_HD05_SPR);
  sp_load_sprite(&g_sprite_bt_mc01,g_str_BT_MC01_SPR);
  sp_load_sprite(&g_sprite_bt_mc02,g_str_BT_MC02_SPR);
  res_unload(g_current_res_pack);
  return;
}

/* 0x00404240 */
void init_gl_state(void)
{
  glClearColor(0.0,0.0,0.0,1.0);
  glDisable(0xb44);
  glEnable(0xb71);
  glDepthFunc(0x203);
  glEnable(0xb57);
  glShadeModel(0x1d00);
  glEnable(0xbd0);
  glEnable(0xbe2);
  glBlendFunc(0x302,0x303);
  glTexEnvi(0x2300,0x2200,0x2100);
  glEnable(0xde1);
  glViewport(0,0,g_window_width,g_window_height);
  glMatrixMode(0x1701);
  glLoadIdentity();
  glOrtho(0.0,640.0,0.0,480.0,0.0,1.0);
  glMatrixMode(0x1700);
  glLoadIdentity();
  return;
}

/* Rewritten from the decompilation: Ghidra split the 18-byte TGA header and
   the GL_VIEWPORT result into separate locals, which the original relies on
   being adjacent on the stack (glGetIntegerv writes four ints, fwrite writes
   the header as one block). Same bytes, in real arrays. As in the original,
   the R/B swap covers 480 rows and the file holds width * height * 3 bytes.
   The PIU_ORIGINAL body is the form that compiles to the original bytes (packed
   header struct, fopen on ".\\cap\\pr_%03d.TGA"); the port body below writes through the VFS. */
/* 0x00404330 */
#pragma pack(push,1)
typedef struct ScreenshotTgaHeader {
  byte id_length;
  byte colormap_type;
  byte image_type;
  byte colormap_spec[5];
  short x_origin;
  short y_origin;
  short width;
  short height;
  byte bits_per_pixel;
  byte descriptor;
} ScreenshotTgaHeader;
#pragma pack(pop)
PIU_ASSERT_SIZE(ScreenshotTgaHeader, 18);
#ifdef PIU_ORIGINAL

void save_screenshot_tga(void)
{
  int viewport[4];
  ScreenshotTgaHeader header;
  char path[32];
  byte *pixels;
  byte swap;
  FILE *stream;
  int size;   /* its own variable: with the product inside the calloc call the registers after it rotate */
  int stride;
  int x;
  int y;

  memset(&header,0,sizeof(header));
  header.id_length = 0;
  header.colormap_type = 0;
  header.image_type = 2;
  header.bits_per_pixel = 0x18;
  header.descriptor = 1;
  sprintf(path,g_str___cap_pr__03d_TGA,g_screenshot_index++ % 1000);
  glGetIntegerv(0xba2,viewport);
  header.width = (short)viewport[2];
  header.height = (short)viewport[3];
  stride = viewport[2] * 3 + 3 & 0xfffffffc;
  size = stride * viewport[3];
  pixels = (byte *)calloc(size,1);
  glFinish();
  glPixelStorei(0xd05,4);
  glPixelStorei(0xd02,0);
  glPixelStorei(0xd03,0);
  glPixelStorei(0xd04,0);
  glReadPixels(0,0,viewport[2],viewport[3],0x1907,0x1401,pixels);
  for (y = 0; y < 0x1e0; y++) {
    for (x = 0; x < stride; x = x + 3) {
      swap = pixels[y * stride + x];
      pixels[y * stride + x] = pixels[y * stride + x + 2];
      pixels[y * stride + x + 2] = swap;
    }
  }
  stream = fopen(path,g_str_wb);
  if (stream != NULL) {
    fwrite(&header,0x12,1,stream);
    fwrite(pixels,1,header.height * header.width * 3,stream);
    fclose(stream);
    free(pixels);
  }
  return;
}
#else
void save_screenshot_tga(void)
{
  ScreenshotTgaHeader header;
  int viewport[4];
  char path[32];
  byte *pixels;
  byte *row;
  byte swap;
  VfsFile *stream;
  int number;
  uint stride;
  uint x;
  int y;

  memset(&header,0,sizeof(header));
  number = g_screenshot_index % 1000;
  g_screenshot_index = g_screenshot_index + 1;
  header.image_type = 2;         /* uncompressed true-color */
  header.bits_per_pixel = 0x18;  /* 24 bits per pixel */
  header.descriptor = 1;
  /* rebuild: the screenshots go to /dev/cap (the original: ".\\cap\\pr_%03d.TGA",
     next to the game) */
  sprintf(path,"/dev/cap/pr_%03d.TGA",number);
  glGetIntegerv(0xba2,viewport);
  header.width = (short)viewport[2];
  header.height = (short)viewport[3];
  stride = viewport[2] * 3 + 3U & 0xfffffffc;
  pixels = (unsigned char *)calloc(stride * viewport[3],1);
  glFinish();
  glPixelStorei(0xd05,4);
  glPixelStorei(0xd02,0);
  glPixelStorei(0xd03,0);
  glPixelStorei(0xd04,0);
  glReadPixels(0,0,viewport[2],viewport[3],0x1907,0x1401,pixels);
  row = pixels;
  for (y = 0; y < 0x1e0; y++) {
    for (x = 0; x < stride; x = x + 3) {
      swap = row[x];
      row[x] = row[x + 2];
      row[x + 2] = swap;
    }
    row = row + stride;
  }
  stream = vfs_open(path,g_str_wb);   /* rebuild: the VFS user mount */
  if (stream != NULL) {
    vfs_write(&header,0x12,1,stream);
    vfs_write(pixels,1,(int)(short)viewport[3] * (int)(short)viewport[2] * 3,stream);
    vfs_close(stream);
    free(pixels);
  }
  return;
}
#endif

/* 0x004044a0 */
void attract_cycle_reset(void)
{
  g_attract_cycle_index = 0;
  return;
}

/* 0x004044b0 */
void attract_cycle_next(void)
{
  switch(g_attract_cycle_index & 3) {
  case 0:
    g_scene_state = 4;
    g_attract_cycle_index = g_attract_cycle_index + 1;
    return;
  case 1:
    g_scene_state = 10;
    g_attract_cycle_index = g_attract_cycle_index + 1;
    return;
  case 2:
    start_demo_play(g_demo_song_counter++);
    g_attract_cycle_index = g_attract_cycle_index + 1;
    return;
  case 3:
    g_scene_state = 0x1f;
  }
  g_attract_cycle_index = g_attract_cycle_index + 1;
  return;
}

/* 0x00404540 */
/* WARNING: Removing unreachable block (ram,0x00404557) */
/* WARNING: Removing unreachable block (ram,0x004045c2) */

/* Restored from the original binary (0x00404540): the PC-hack binary this
   project analyzes replaces the self-test call with MOV EAX,1 (file offset
   0x4543 in PIU32.dif), which left an empty 500-step loop. */
#ifdef PIU_ORIGINAL
#ifdef PIU_NULLPACK
/* PIU_NULLPACK: the behaviour of the patched bin/PIU32.EXE (the lock self-test result is replaced by 1, so the
   500-step check can never fail); the code itself differs from the patch. */
void lockchip_startup_check(void)
{
  return;
}
#else
void lockchip_startup_check(void)
{
  int i;

  for (i = 0; i < 500; i++) {
    if (lockchip_self_test() == 0) {
      glColor3f(1.0f,1.0f,1.0f);
      glClear(0x4000);
      draw_screen_test_grid();
      glColor3f(1.0f,0.0f,0.0f);
      draw_text_printf(g_han,280.0f,240.0f,"Lock Error!!!");
      SwapBuffers(g_main_hdc);
      ValidateRect(g_main_hwnd,NULL);
      for (;;) {
      }
    }
  }
  return;
}
#endif
#else
void lockchip_startup_check(void)
{
  int i;

  for (i = 0; i < 500; i++) {
    if (lockchip_self_test() == 0) {
      lockchip_show_error_and_hang();
    }
  }
  return;
}
#endif

/* 0x004045d0 */
/* rebuild: the directory changes are in the VFS (vfs_chdir), so g_start_directory is
   "/", the root of the mounted game data.
   pump_set_dir(advance): _chdir(g_start_directory + g_dir_suffixes[g_dir_suffix_index & 1]).
   All 9 call sites pass advance = 0 and both suffixes are "", so in this build it always changes
   back to the startup (EXE) directory. Called before loading relative paths (BGA, STEP, banners,
   ExFile, fonts) and once in init_subsystems. Nothing else in the game changes the working
   directory (only WinMain's SetCurrentDirectoryA and this _chdir).
   Leftover: right after the suffix table are unreferenced pointers to "\\DATA2" and "\\DATA1"
   (g_unreferenced_string_ptrs), so the suffix/toggle mechanism was meant to switch between DATA1
   and DATA2 subdirectories; in this build it is disabled (empty suffixes, advance never set).
    */

void pump_set_dir(int advance)
{
  int i;
  char c;

  if (advance != 0) {
    g_dir_suffix_index = g_dir_suffix_index + 1;
  }
  memset(g_dir_change_path,0,0x80);
  /* the original copies the start directory with this byte loop (not an inlined strcpy) */
  i = 0;
  do {
    c = g_start_directory[i];
    g_dir_change_path[i] = c;
    i++;
  } while (c != '\0');
  strcat(g_dir_change_path,g_dir_suffixes[(int)g_dir_suffix_index % 2]);
  vfs_chdir(g_dir_change_path);   /* rebuild: the VFS current directory (the original: _chdir) */
  return;
}

/* 0x00404660 */
void init_subsystems(void)
{
  srand(time(0));
#ifdef PIU_ORIGINAL
  strncpy(g_start_directory,getcwd(NULL,0),0x78);
#else
  strncpy(g_start_directory,vfs_getcwd(),0x78);   /* rebuild: the VFS current directory (the original: _getcwd(NULL,0)) */
#endif
  pump_set_dir(0);
  ovr_init();
  create_media_player();
  create_main_window_640x480();
  init_gl_state();
  flash_lights_at_startup();
  load_piukey_config();
  lockchip_startup_check();
  console_init_insert_mode();
  tm_init();
  load_startup_resources();
  load_bga00_and_font();
  g_han = new Han;
  load_stage_cfg(g_str_STAGE_CFG);
  load_eeprom_options();
  attract_cycle_reset();
  init_ex_file();
  init_vsl_and_sgl_tables();
  init_stub_returns_1();
  g_init_subsystems_write_only_1 = 1;
  g_draw_fps = 0;
  return;
}

/* 0x00404760 */
void shutdown_io_and_textures(void)
{
  io_arcade_uninitialize();
  tm_shutdown();
  return;
}

/* 0x00404770 */
void draw_debug_status_line(char *fmt,...)
{
  if (g_draw_fps != 0) {
    va_list args;
  va_start(args,fmt);
  vsprintf(g_debug_status_line_text,fmt,args);
  va_end(args);
    glDrawBuffer(0x404);
    glColor4f(0.0,0.0,0.0,1.0);
    draw_solid_rect(0.0,0.0,320.0,16.0);
    glColor4f(1.0,1.0,1.0,1.0);
    font_printf_8px(0,0,g_debug_status_line_text);
    glDrawBuffer(0x405);
  }
  return;
}

/* 0x00404800 */
void draw_fps_overlay(void)
{
  int tick;
  int diff;
  char line [64];
  
  tick = get_uptime_ticks();
  diff = tick - g_fps_last_tick;
  g_fps_frame_count = g_fps_frame_count + 1;
  if (diff > 0xf0) {
    g_fps_value = (float)(g_fps_frame_count * 0xf0) / (float)diff;
    g_fps_frame_count = 0;
    g_fps_last_tick = tick;
  }
  /* the seconds argument (pushed first, at 0x004048a1) was dropped by the decompiler */
  sprintf(line,g_str_UPTIME___02d_c_02d_c_02d,tick / 0xd2f00,(int)g_str_colon_space[tick / 0x78 % 2],
          tick / 0x3840 % 0x3c,(int)g_str_colon_space[tick / 0x78 % 2],tick / 0xf0 % 0x3c);
  glColor4f(0.0,0.0,0.0,1.0);
  font_printf_8px(0x1f8,0x40,line);
  glColor4f(1.0,1.0,1.0,1.0);
  font_printf_8px(0x1f7,0x41,line);
  tick = get_media_tick();
  sprintf(line,g_str_PLTIME___02d_c_02d_c_02d,tick / 0xd2f00,(int)g_str_colon_space[tick / 0x78 % 2],
          tick / 0x3840 % 0x3c,(int)g_str_colon_space[tick / 0x78 % 2],tick / 0xf0 % 0x3c);
  if (g_fps_value < 57.0f) {
    console_printf(line);
  }
  glColor4f(0.0,0.0,0.0,1.0);
  font_printf_8px(0x1f8,0x30,line);
  glColor4f(1.0,1.0,1.0,1.0);
  font_printf_8px(0x1f7,0x31,line);
  sprintf(line,g_str_FPS___3_1f,(double)g_fps_value);
  glColor4f(0.0,0.0,0.0,1.0);
  font_printf_8px(0x230,0x20,line);
  glColor4f(1.0,1.0,1.0,1.0);
  font_printf_8px(0x22f,0x21,line);
  sprintf(line,g_str_LOAD_ERR_TIMEOUT___d__d__d,g_file_load_count,g_file_load_error_count,
          g_file_read_timeout_count);
  glColor4f(0.0,0.0,0.0,1.0);
  font_printf_8px((0x4f - strlen(line)) * 8,0x10,line);
  glColor4f(1.0,1.0,1.0,1.0);
  font_printf_8px(0x277 - strlen(line) * 8,0x11,line);
  return;
}
