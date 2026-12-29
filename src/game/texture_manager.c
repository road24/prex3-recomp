/* texture_manager.c: texture manager (tm_*)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "plat.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_GL_EXT_paletted_texture[24] = "GL_EXT_paletted_texture";  /* 0x00441180 string */
static char g_str_glColorTable[13] = "glColorTable";  /* 0x00441198 string */
static char g_str_OpenGL_Extensions____s[24] = "OpenGL Extensions : %s\n";  /* 0x004411a8 string */
static char g_str_TM___tmInit__[15] = "TM : tmInit()\n";  /* 0x004411c0 string */
static char g_str_TM___tmShutdown____tex__d_load__[35] = "TM : tmShutdown(), tex:%d load:%d\n";  /* 0x004411d0 string */
static char g_str_TM_____tmLoad___s___fail[26] = "TM : - tmLoad( %s ) fail\n";  /* 0x004411f4 string */
static char g_str_TM___Texture_Full___Empty_slot_n[42] = "TM : Texture Full - Empty slot not found\n";  /* 0x00441210 string */
static char g_str__PNG[5] = ".PNG";  /* 0x0044123c char[5] */
static char g_str_Read_Error[11] = "Read Error";  /* 0x00441244 string */
static byte g_tm_palette[768];
static int g_tm_png_res_handle;
static TextureSlot g_tm_slots[128];
static int g_tm_paletted_supported;
static int g_tm_full_count;
static int g_tm_load_count;
static uint g_tm_init_write_only_0;  /* one reference: tm_init stores 0 (0x419729); never read, meaning unproven */
static int g_tm_load_tag;
static char g_tm_png_path[64];  /* tm_decode_png_from_res: strncpy of the texture name (0x3c), extension replaced by ".PNG", passed to res_fopen; no other reference */
static int g_tm_wrap_mode;
static GlColorTableFn *g_glColorTable;
/* used by other files too: declared in piu32.h */
byte g_tm_pixel_buffer[262144];  /* 0x00efeca8 */

/* 0x004196b0 */
int tm_init(void)
{
  byte *extensions;
  int has_paletted;
  
  log_printf_noop(&g_log_object,g_str_TM___tmInit__);
  extensions = glGetString(0x1f03);
  log_printf_noop(&g_log_object,g_str_OpenGL_Extensions____s,extensions);
#ifdef PIU_ORIGINAL
  g_glColorTable = (void *)wglGetProcAddress(g_str_glColorTable);
#else
  g_glColorTable = plat_gl_proc_address(g_str_glColorTable);   /* rebuild: the original: wglGetProcAddress */
#endif
  extensions = glGetString(0x1f03);
  printf(g_str_OpenGL_Extensions____s,extensions);
  has_paletted = gl_has_extension(g_str_GL_EXT_paletted_texture);
  g_tm_paletted_supported = (int)(has_paletted != 0);
  g_tm_load_count = 0;
  g_tm_full_count = 0;
  g_tm_init_write_only_0 = 0;
  tm_set_load_tag(2);
  tm_set_wrap_mode(0x2900);
  memset(g_tm_slots,0,0x1a00);
  return 1;
}

/* 0x00419760 */
int tm_shutdown(void)
{
  int freed_count;
  
  freed_count = tm_free_all_textures();
  log_printf_noop(&g_log_object,g_str_TM___tmShutdown____tex__d_load__,freed_count,g_tm_load_count);
  return 1;
}

/* 0x00419790 */
void tm_set_load_tag(int tag)
{
  g_tm_load_tag = tag;
  return;
}

/* 0x004197a0 */
int tm_load_texture(char *name)
{
  int slot;
  intptr_t format;
  intptr_t internalformat;
  char base_name [32];
  
  copy_path_basename(base_name,name);
  slot = tm_find_texture(base_name);
  if (slot != -1) {
    return slot;
  }
  slot = tm_get_blank_slot();
  if (slot == -1) {
    g_tm_full_count = g_tm_full_count + 1;
    log_printf_noop(&g_log_object,g_str_TM___Texture_Full___Empty_slot_n);
    return -1;
  }
  if (tm_decode_png_from_res(name,g_tm_slots + slot) == 0) {
    log_printf_noop(&g_log_object,g_str_TM_____tmLoad___s___fail,name);
    return -1;
  }
#ifndef PIU_ORIGINAL
  /* the original leaves both uninitialised for a format outside 1..4; VC6 homed them in the `name` argument slot */
  format = (intptr_t)name;
  internalformat = (intptr_t)name;
#endif
  glPixelStorei(0xcf5,1);
  glGenTextures(1,&g_tm_slots[slot].gl_texture);
  glBindTexture(0xde1,g_tm_slots[slot].gl_texture);
#ifndef PIU_MODERN_GL
  glTexParameterf(0xde1,0x2802,(float)(uint)g_tm_wrap_mode);
  glTexParameterf(0xde1,0x2803,(float)(uint)g_tm_wrap_mode);
#else
  /* PIU_MODERN_GL (set by the Makefile for the port, never for the 1:1 build): with linear filtering, current drivers blend the black border colour into the edge pixels of a GL_CLAMP
     (0x2900) texture, which draws dark lines where two pieces meet (the start screen's halves at x = 320).
     GL_CLAMP_TO_EDGE (0x812f) repeats the edge texel instead. */
  {
    float wrap = g_tm_wrap_mode == 0x2900 ? (float)0x812f : (float)(uint)g_tm_wrap_mode;
    glTexParameterf(0xde1,0x2802,wrap);
    glTexParameterf(0xde1,0x2803,wrap);
  }
#endif
  glTexParameteri(0xde1,0x2800,0x2601);
  glTexParameteri(0xde1,0x2801,0x2601);
  switch((char)g_tm_slots[slot].format) {
  case 1:
    internalformat = 0x1908;
    format = 0x1908;
    break;
  case 2:
    internalformat = 0x1907;
    format = 0x1907;
    break;
  case 3:
    internalformat = 0x1909;
    format = 0x1909;
    break;
  case 4:
    internalformat = 0x80e5;
    format = 0x1900;
    break;
  }
  if (format == 0x1900) {
    (*g_glColorTable)(0xde1,0x1907,0x100,0x1907,0x1401,g_tm_palette);
  }
  glTexImage2D(0xde1,0,(int)internalformat,(int)g_tm_slots[slot].width,
               (int)g_tm_slots[slot].height,0,(uint)format,0x1401,g_tm_pixel_buffer);
  g_tm_slots[slot].load_tag = (short)g_tm_load_tag;
  g_tm_load_count = g_tm_load_count + 1;
  return slot;
}

/* 0x004199b0 */
int tm_find_texture(char *name)
{
  int i;

  for (i = 0; i < 128; i++) {
    if (strcmpi(g_tm_slots[i].name,name) == 0) {
      return i;
    }
  }
  return -1;
}

/* 0x004199f0 */
int tm_get_blank_slot(void)
{
  int i;

  for (i = 0; i < 128; i++) {
    if (g_tm_slots[i].gl_texture == 0) {
      return i;
    }
  }
  return -1;
}

/* 0x00419a10 */
int tm_free_all_textures(void)
{
  int count;
  uint *textures;

  count = 0;
  textures = &g_tm_slots[0].gl_texture;
  do {
    if (*textures != 0) {
      glDeleteTextures(1,textures);
      memset(textures + -8,0,0x34);
      count = count + 1;
    }
    textures = textures + 0xd;
  } while ((int)textures < (int)((char *)&g_tm_slots + 0x1a20));
  return count;
}

/* 0x00419a50 */
int tm_free_textures_by_tag(int tag)
{
  int count;
  int i;

  count = 0;
  for (i = 0; i < 128; i++) {
    if ((g_tm_slots[i].gl_texture != 0) && (g_tm_slots[i].load_tag == tag)) {
      glDeleteTextures(1,&g_tm_slots[i].gl_texture);
      memset(&g_tm_slots[i],0,sizeof(TextureSlot));
      count = count + 1;
    }
  }
  return count;
}

/* 0x00419aa0 */
int tm_bind_texture(int texture)
{
  glBindTexture(0xde1,g_tm_slots[texture].gl_texture);
  return 1;
}

/* 0x00419ad0 */
int tm_set_wrap_mode(int gl_wrap)
{
  int ok = 0;
  if (gl_wrap == 0x2900) {
    g_tm_wrap_mode = 0x2900;
    ok = 1;
  }
  else if (gl_wrap == 0x2901) {
    g_tm_wrap_mode = 0x2901;
    ok = 1;
  }
  else {
    g_tm_wrap_mode = 0x2901;
  }
  return ok;
}

/* 0x00419b00 */
int tm_get_texture_info(int texture,int *width,int *height,int *bits_per_pixel,char *name)
{
  *width = (int)g_tm_slots[texture].width;
  *height = (int)g_tm_slots[texture].height;
  *bits_per_pixel = (int)g_tm_slots[texture].bits_per_pixel;
  strncpy(name,g_tm_slots[texture].name,0x20);
  return 1;
}

/* 0x00419b50 */
int tm_decode_png_from_res(char *name,TextureSlot *slot)
{
  int row_bytes;
  byte **rows;
  int i;
  png_structp png_ptr;
  png_infop info_ptr;   /* rebuild: was int */
  int height;
  int bytes_per_pixel;
  int color_type;
  int width;
  int bit_depth;
  int num_palette;
  byte *palette;

  png_ptr = (png_structp)0x0;
  info_ptr = 0;
  strncpy(g_tm_png_path,name,0x3c);
  replace_extension(g_tm_png_path,g_str__PNG);
  g_tm_png_res_handle = res_fopen(g_tm_png_path,g_current_res_pack);
  if (g_tm_png_res_handle == -1) {
    return 0;
  }
  png_ptr = png_create_read_struct(g_str_1_2_5,0,0,0);
  if (png_ptr == (png_structp)0x0) {
    res_fclose(g_tm_png_res_handle);
    return 0;
  }
  info_ptr = png_create_info_struct(png_ptr);
  if (info_ptr == 0) {
    res_fclose(g_tm_png_res_handle);
    png_destroy_read_struct(&png_ptr,0,0);
    return 0;
  }
  png_set_read_fn(png_ptr,0,png_read_from_res_callback);
  if (setjmp(png_ptr->jmpbuf) != 0) {
    res_fclose(g_tm_png_res_handle);
    png_destroy_read_struct(&png_ptr,&info_ptr,0);
    return 0;
  }
  png_read_info(png_ptr,info_ptr);
  png_get_IHDR(png_ptr,info_ptr,&width,&height,&bit_depth,&color_type,0,0,0);
  if ((color_type == 3) && (g_tm_paletted_supported == 0)) {
    png_set_palette_to_rgb(png_ptr);
  }
  png_read_update_info(png_ptr,info_ptr);
  png_get_IHDR(png_ptr,info_ptr,&width,&height,&bit_depth,&color_type,0,0,0);
  switch(color_type) {
  case 3:
    bytes_per_pixel = 1;
    slot->format = 4;
    png_get_PLTE(png_ptr,info_ptr,&palette,&num_palette);
    memcpy(g_tm_palette,palette,num_palette * 3);
    break;
  case 0:
    bytes_per_pixel = 1;
    slot->format = 3;
    break;
  case 4:
    bytes_per_pixel = 2;
    slot->format = 0;
    break;
  case 2:
    bytes_per_pixel = 3;
    slot->format = 2;
    break;
  case 6:
    bytes_per_pixel = 4;
    slot->format = 1;
    break;
  default:
    res_fclose(g_tm_png_res_handle);
    slot->format = 0;
    return 0;
  }
  row_bytes = png_get_rowbytes(png_ptr,info_ptr);
  rows = (byte **)malloc(height * sizeof(byte *));   /* rebuild: row pointers (was * 4) */
  if (rows == (byte **)0x0) {
    res_fclose(g_tm_png_res_handle);
    png_destroy_read_struct(&png_ptr,&info_ptr,0);
    return 0;
  }
  for (i = 0; i < height; i++) {
    rows[i] = g_tm_pixel_buffer + i * row_bytes;
  }
  png_read_image(png_ptr,rows);
  png_read_end(png_ptr,info_ptr);
  png_destroy_read_struct(&png_ptr,&info_ptr,0);
  free(rows);
  res_fclose(g_tm_png_res_handle);
  slot->width = (short)width;
  slot->height = (short)height;
  slot->bits_per_pixel = (short)bytes_per_pixel * 8;
  slot->load_tag = (short)g_tm_load_tag;
  copy_path_basename(slot->name,name);
  return 1;
}

/* 0x00419e70 */
void png_read_from_res_callback(void *png_ptr,byte *data,uint length)
{
  uint bytes_read;
  
  bytes_read = res_fread(data,1,length,g_tm_png_res_handle);
  if (bytes_read != length) {
    png_error(png_ptr,g_str_Read_Error);
  }
  return;
}
