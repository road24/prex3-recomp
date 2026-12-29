/* title_card.c: TITLE\*.PNZ title cards
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "plat.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_TITLE__s_PNZ[13] = "TITLE\\%s.PNZ";  /* 0x004409b4 string */
static byte *g_png_mem_data;  /* decode_png_from_memory 0x416ebe stores its src argument; png_read_from_memory_callback 0x417094 adds g_png_mem_pos and copies from it */
static char g_title_card_path[64];  /* show_title_card (0x416e30): sprintf("TITLE\%s.PNZ") target passed to decode_file; no other reference */
static uint g_png_mem_pos;  /* read offset into g_png_mem_data: zeroed at 0x416eb4, += length at 0x4170c2 (dword; signedness not shown by the code) */

/* 0x00416d50 */
#ifdef PIU_ORIGINAL
void show_fullscreen_rgb_640x480(byte *rgb)

{
  byte r;
  byte g;
  byte b;
  byte *s;
  byte *d;
  int x;
  int y;

  for (y = 0; y < 0x1e0; y++) {
    s = rgb + y * 0x780;
    d = g_scratch_buffer + (0x1df - y) * 0x780;
    for (x = 0; x < 0x280; x++) {
      r = *s++;
      g = *s++;
      b = *s++;
      *d++ = r;
      *d++ = g;
      *d++ = b;
    }
  }
  glDisable(0xde1);
  glColor4ubv(g_title_card_color);
  glBegin(0);
  glVertex3i(0,0,0);
  glEnd();
  glDrawPixels(0x280,0x1e0,0x1907,0x1401,g_scratch_buffer);
  glEnable(0xde1);
  glFlush();
  SwapBuffers(g_main_hdc);
  glClear(0x4000);
  return;
}
#else
void show_fullscreen_rgb_640x480(byte *rgb)
{
  byte r;
  byte g;
  byte b;
  byte *s;
  byte *d;
  int x;
  int y;

  for (y = 0; y < 0x1e0; y++) {
    s = rgb + y * 0x780;
    d = g_scratch_buffer + (0x1df - y) * 0x780;
    for (x = 0; x < 0x280; x++) {
      r = *s++;
      g = *s++;
      b = *s++;
      *d++ = r;
      *d++ = g;
      *d++ = b;
    }
  }
  glDisable(0xde1);
  glColor4ubv(g_title_card_color);
  glBegin(0);
  glVertex3i(0,0,0);
  glEnd();
  /* rebuild: the 640x480 card is scaled to the window (the original assumed a
     640x480 window and drew at the default raster position) */
  glRasterPos2i(0,0);
  glPixelZoom((float)g_window_width / 640.0f,(float)g_window_height / 480.0f);
  glDrawPixels(0x280,0x1e0,0x1907,0x1401,g_scratch_buffer);
  glPixelZoom(1.0f,1.0f);
  glEnable(0xde1);
  glFlush();
  plat_swap_buffers();   /* rebuild: SwapBuffers(g_main_hdc) */
  glClear(0x4000);
  return;
}
#endif

/* 0x00416e30 */
void show_title_card(char *name)
{
  int height;
  int width;
  int bpp;   /* the original keeps it in the argument slot of name (0x416e56 lea ecx,[esp+0x20]); the compiler does that for a local */
  
  sprintf(g_title_card_path,g_str_TITLE__s_PNZ,name);
  decode_file(g_title_card_path,g_scratch_buffer);
  decode_png_from_memory(g_unpack_buffer,g_scratch_buffer,&width,&height,&bpp);
  show_fullscreen_rgb_640x480(g_unpack_buffer);
  return;
}

/* 0x00416e90 */
int decode_png_from_memory(byte *dest,void *src,int *width,int *height,int *bits_per_pixel)
{
  int jmp_code;
  int row_bytes;
  uint channels;
  byte **p;
  int row;
  int bit_depth;
  int image_width;
  int color_type;
  int image_height;
  png_infop info_ptr;   /* rebuild: was int */
  png_structp png_ptr;
  
  png_ptr = NULL;
  info_ptr = 0;
  g_png_mem_pos = 0;
  g_png_mem_data = (byte *)src;
  png_ptr = png_create_read_struct(g_str_1_2_5,0,0,0);
  if (png_ptr == NULL) {
    return 0;
  }
  info_ptr = png_create_info_struct(png_ptr);
  if (info_ptr == 0) {
    png_destroy_read_struct(&png_ptr,0,0);
    return 0;
  }
  png_set_read_fn(png_ptr,0,png_read_from_memory_callback);
  jmp_code = setjmp(png_ptr->jmpbuf);
  if (jmp_code != 0) {
    png_destroy_read_struct(&png_ptr,&info_ptr,0);
    return 0;
  }
  png_read_info(png_ptr,info_ptr);
  png_get_IHDR(png_ptr,info_ptr,&image_width,&image_height,&bit_depth,&color_type,0,0,0);
  png_read_update_info(png_ptr,info_ptr);
  png_get_IHDR(png_ptr,info_ptr,&image_width,&image_height,&bit_depth,&color_type,0,0,0);
  if (color_type == 0) {
    channels = 1;
  }
  else if (color_type == 4) {
    channels = 2;
  }
  else if (color_type == 2) {
    channels = 3;
  }
  else {
    channels = (color_type != 6) - 1 & 4;
  }
  *width = image_width;
  *height = image_height;
  *bits_per_pixel = channels * 8;
  row_bytes = png_get_rowbytes(png_ptr,info_ptr);
  p = (byte **)malloc(image_height * sizeof(byte *));   /* rebuild: row pointers (was * 4) */
  if (p == NULL) {
    png_destroy_read_struct(&png_ptr,&info_ptr,0);
    return 0;
  }
  for (row = 0; row < image_height; row++) {
    p[row] = dest + row * row_bytes;
  }
  png_read_image(png_ptr,p);
  png_read_end(png_ptr,info_ptr);
  png_destroy_read_struct(&png_ptr,&info_ptr,0);
  free(p);
  return 1;
}

/* 0x00417090 */
void png_read_from_memory_callback(void *png_ptr,byte *data,uint length)
{
  memcpy(data,g_png_mem_data + g_png_mem_pos,length);
  g_png_mem_pos = g_png_mem_pos + length;
  return;
}
