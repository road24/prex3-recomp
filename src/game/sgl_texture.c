/* sgl_texture.c: sgl image/texture loading (BMP, PNG)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_error__sgl_Load_BMP___Can_t_find[39] = "error: sgl_Load_BMP - Can't find %s! \n";  /* 0x0043a0a0 string */
static char g_str_error___sgl_RegistryFileName_____0043a148[47] = "error : sgl_RegistryFileName - %s ism empty! \n";  /* 0x0043a148 string */
static char g_str_error___sgl_RegistryFileName___C_0043a178[48] = "error : sgl_RegistryFileName - Can't find %s. \n";  /* 0x0043a178 string */
static char g_str_error___sgl_RegistryFileName_____0043a1a8[51] = "error : sgl_RegistryFileName - %s is empty file! \n";  /* 0x0043a1a8 string */
static char g_str_error___sgl_RegistryFileName___C_0043a1dc[47] = "error : sgl_RegistryFileName - Can't find %s \n";  /* 0x0043a1dc string */
static char g_str_error___sgl_MixImage___Maybe__s_a[69] = "error : sgl_MixImage - Maybe %s and %s 's image size is different! \n";  /* 0x0043a218 string */
static char g_str_error___sgl_DeleteOneTexture___I[53] = "error : sgl_DeleteOneTexture - Invalid texture id! \n";  /* 0x0043a260 string */
static char g_str_error___sgl_BindTexture___Invali[48] = "error : sgl_BindTexture - Invalid texture id! \n";  /* 0x0043a298 string */
static char g_str_error___sgl_Load_Image_____s__is[53] = "error : sgl_Load_Image - '%s' is not yet loadable! \n";  /* 0x0043a2c8 string */
static char g_str_error___sgl_GetBlankTextureSlot__[77] = "error : sgl_GetBlankTextureSlot - Can't register over max texture num - %d \n";  /* 0x0043a310 string */
static char g_str_error__sgl_Load_PNG___file_read_e[40] = "error: sgl_Load_PNG - file read error \n";  /* 0x0043a360 string */
static char g_str_error__sgl_Load_PNG___invalid_fi[46] = "error: sgl_Load_PNG - invalid file size %s! \n";  /* 0x0043a388 string */
static char g_str_error__sgl_Load_PNG___invalid_co[47] = "error: sgl_Load_PNG - invalid color type %s! \n";  /* 0x0043a3b8 string */
static char g_str_error__sgl_Load_PNG___png_create_0043a3e8[75] = "error: sgl_Load_PNG - png_create_info_struct - can't allocate memory %s! \n";  /* 0x0043a3e8 string */
static char g_str_error__sgl_Load_PNG___png_create_0043a438[75] = "error: sgl_Load_PNG - png_create_read_struct - can't allocate memory %s! \n";  /* 0x0043a438 string */
static char g_str_error__sgl_Load_PNG___can_t_find[44] = "error: sgl_Load_PNG - can't find file %s! \n";  /* 0x0043a48c string */
static int g_sgl_internalformat_override;
static int g_sgl_internalformat_override_enable;
static char g_sgl_texture_alpha_names[500][32];
static int g_sgl_texture_count;
static int g_sgl_png_ex_file;
static char g_sgl_texture_color_names[500][32];
static int g_sgl_registry_alpha_count;
static uint g_sgl_texture_gl_ids[500];
static SglImage g_sgl_images[2];
static int g_sgl_texture_refcount[500];
/* used by other files too: declared in piu32.h */
char g_sgl_registry_alpha_files[500][32];  /* 0x004d9370 */
char g_sgl_registry_color_files[500][32];  /* 0x004e4ef8 */

/* 0x00402120 */
int sgl_registry_file_name(char *color_file,char *alpha_file)
{
  int i;
  int n;
  int stream;
  char *ext;
  char *dir;
  char *token[6];
  char line[100];

  g_sgl_registry_alpha_count = 0;
  g_sgl_registry_color_count = 0;
  for (i = 0; i < 500; i++) {
    g_sgl_registry_alpha_files[i][0] = '\0';
    g_sgl_registry_color_files[i][0] = '\0';
  }
  ext = (char *)0x0;
  dir = (char *)0x0;
  split_path_name_ext(color_file,&dir,&ext);
  if (strcmp(ext,".ifl") == 0) {
    stream = ex_fopen(color_file,g_str_rt);
    if (stream == 0) {
      log_printf_noop(g_str_error___sgl_RegistryFileName___C_0043a1dc,color_file);
      return 0;
    }
    while (ex_fgets(line,100,stream) != 0) {
      if (line[0] != ';') {
        n = split_whitespace_tokens(token,line);
        if (n <= 0) break;
        strcpy(g_sgl_registry_color_files[g_sgl_registry_color_count],token[0]);
        str_to_lower_inplace(g_sgl_registry_color_files[g_sgl_registry_color_count]);
        g_sgl_registry_color_count = g_sgl_registry_color_count + 1;
      }
    }
    ex_fclose(stream);
    if (g_sgl_registry_color_count == 0) {
      log_printf_noop(g_str_error___sgl_RegistryFileName_____0043a1a8,color_file);
      return 0;
    }
  }
  else {
    g_sgl_registry_color_count = 1;
    strcpy(g_sgl_registry_color_files[0],color_file);
  }
  ext = (char *)0x0;
  dir = (char *)0x0;
  split_path_name_ext(alpha_file,&dir,&ext);
  if ((ext != (char *)0x0) && (strcmp(ext,".ifl") == 0)) {
    stream = ex_fopen(alpha_file,g_str_rt);
    if (stream == 0) {
      log_printf_noop(g_str_error___sgl_RegistryFileName___C_0043a178,alpha_file);
      return 0;
    }
    while (ex_fgets(line,100,stream) != 0) {
      if (line[0] != ';') {
        n = split_whitespace_tokens(token,line);
        if (n <= 0) break;
        strcpy(g_sgl_registry_alpha_files[g_sgl_registry_alpha_count],token[0]);
        str_to_lower_inplace(g_sgl_registry_alpha_files[g_sgl_registry_alpha_count]);
        g_sgl_registry_alpha_count = g_sgl_registry_alpha_count + 1;
      }
    }
    ex_fclose(stream);
    n = g_sgl_registry_alpha_count;
    if (g_sgl_registry_alpha_count == 0) {
      log_printf_noop(g_str_error___sgl_RegistryFileName_____0043a148,color_file);
      return 0;
    }
  }
  else {
    n = 1;
    g_sgl_registry_alpha_count = 1;
    if (alpha_file != (char *)0x0) {
      strcpy(g_sgl_registry_alpha_files[0],alpha_file);
    }
    else {
      g_sgl_registry_alpha_files[0][0] = '\0';
    }
  }
  if ((g_sgl_registry_color_count <= 1) || (n != 1)) {
    if ((g_sgl_registry_color_count == 1) && (1 < n)) {
      g_sgl_registry_color_count = n;
      for (i = 1; i < n; i++) {
        strcpy(g_sgl_registry_color_files[i],g_sgl_registry_color_files[0]);
      }
      return 1;
    }
    if (g_sgl_registry_color_count != n) {
      i = g_sgl_registry_color_count;
      if (i > n) {
        i = n;
      }
      g_sgl_registry_alpha_count = i;
      g_sgl_registry_color_count = i;
    }
  }
  else {
    g_sgl_registry_alpha_count = g_sgl_registry_color_count;
    if (1 < g_sgl_registry_color_count) {
      for (i = 1; i < g_sgl_registry_color_count; i++) {
        strcpy(g_sgl_registry_alpha_files[i],g_sgl_registry_alpha_files[0]);
      }
      return 1;
    }
  }
  return 1;
}

/* 0x00402490 */
int sgl_clear_texture_tables(void)
{
  g_sgl_texture_count = 0;
  memset(g_sgl_texture_refcount,0,2000);
  memset(g_sgl_texture_gl_ids,0,2000);
  return 1;
}

/* 0x004024c0 */
void sgl_delete_all_textures(void)
{
  int i;

  for (i = 0; i < 500; i++) {
    glDeleteTextures(1,&g_sgl_texture_gl_ids[i]);
  }
  sgl_clear_texture_tables();
  return;
}

/* 0x004024f0 */
/* 0x004024f0 */
int sgl_mix_image(char *color_file,char *alpha_file)
{
  int slot;

  str_to_lower_inplace(color_file);
  if (alpha_file != (char *)0x0) {
    str_to_lower_inplace(alpha_file);
  }
  slot = sgl_find_texture(color_file,alpha_file);
  if (slot >= 0) {
    g_sgl_texture_refcount[slot] = g_sgl_texture_refcount[slot] + 1;
    return slot;
  }
  if (sgl_load_image(0,color_file) == 0) {
    return -1;
  }
  if (sgl_load_image(1,alpha_file) == 0) {
    return -1;
  }
  g_sgl_images[0].channels = 1;
  if (strlen(alpha_file) >= 2) {
    g_sgl_images[0].channels = 2;
    if (sgl_merge_alpha_image() == 0) {
      log_printf_noop(g_str_error___sgl_MixImage___Maybe__s_a,color_file,alpha_file);
      return -1;
    }
  }
  slot = sgl_get_blank_texture_slot();
  if (slot < 0) {
    return -1;
  }
  g_sgl_texture_gl_ids[slot] = sgl_create_gl_texture();
  strcpy(g_sgl_texture_color_names[slot],color_file);
  if (alpha_file != (char *)0x0) {
    strcpy(g_sgl_texture_alpha_names[slot],alpha_file);
  }
  else {
    g_sgl_texture_alpha_names[slot][0] = '\0';
  }
  g_sgl_texture_refcount[slot] = 1;
  g_sgl_texture_count = g_sgl_texture_count + 1;
  return slot;
}

/* 0x00402620 */
int sgl_delete_one_texture(int id)
{
  int refcount;

  if (g_sgl_texture_refcount[id] <= 0) {
    log_printf_noop(g_str_error___sgl_DeleteOneTexture___I);
    return 0;
  }
  refcount = g_sgl_texture_refcount[id] + -1;
  g_sgl_texture_refcount[id] = refcount;
  if (refcount <= 0) {
    glDeleteTextures(1,g_sgl_texture_gl_ids + id);
    g_sgl_texture_color_names[id][0] = '\0';
    g_sgl_texture_alpha_names[id][0] = '\0';
    g_sgl_texture_count = g_sgl_texture_count - 1;
  }
  return 1;
}

/* 0x00402680 */
int sgl_bind_texture(int id)
{
  
  if (g_sgl_texture_refcount[id] <= 0) {
    log_printf_noop(g_str_error___sgl_BindTexture___Invali);
    return 0;
  }
  glTexEnvf(0x2300,0x2200,8448.0);
  glBindTexture(0xde1,g_sgl_texture_gl_ids[id]);
  glEnable(0xde1);
  return 1;
}

/* 0x004026e0 */
/* 0x004026e0 */
int sgl_find_texture(char *color_file,char *alpha_file)
{
  int i;
  int seen;
  
  i = 0;
  seen = 0;
  while (seen < g_sgl_texture_count) {
    if (g_sgl_texture_refcount[i] > 0) {
      if ((strcmp(color_file,g_sgl_texture_color_names[i]) == 0) && (alpha_file != (char *)0x0) &&
          (g_sgl_texture_alpha_names[i] != (char *)0x0) &&
          (strcmp(alpha_file,g_sgl_texture_alpha_names[i]) == 0)) {
        return i;
      }
      seen++;
    }
    i++;
    if (i >= 500) break;
  }
  return -1;
}

/* 0x004027b0 */
/* 0x004027b0 */
int sgl_load_image(int is_alpha,char *path)
{
  char *ext;
  char *name;
  char png_path[100];
  
  if (strlen(path) < 2) {
    return 1;
  }
  split_path_name_ext(path,&name,&ext);
  if (strcmp(ext,".bmp") == 0) {
    strcpy(png_path,name);
    strcat(png_path,".png");
    if (sgl_load_png(is_alpha,png_path) != 0) {
      return 1;
    }
    return sgl_load_bmp(is_alpha,path);
  }
  log_printf_noop(g_str_error___sgl_Load_Image_____s__is,ext);
  return 0;
}

/* 0x00402880 */
/* 0x00402880 */
int sgl_merge_alpha_image(void)
{
  int i;
  int n;
  byte *src;
  byte *dst;
  
  if (g_sgl_images[1].loaded != 0) {
    if (g_sgl_images[0].width != g_sgl_images[1].width) {
      return 0;
    }
    if (g_sgl_images[0].height != g_sgl_images[1].height) {
      return 0;
    }
    n = g_sgl_images[0].height * g_sgl_images[1].width;
    src = g_sgl_images[1].pixels;
    dst = g_sgl_images[0].pixels;
    for (i = 0; i < n; i++) {
      dst[3] = (byte)((src[0] + src[1] + src[2]) * 0.33333334f);
      src += 4;
      dst += 4;
    }
  }
  return 1;
}

/* 0x00402900 */
int sgl_get_blank_texture_slot(void)
{
  int slot;
  
  slot = 0;
  do {
    if (g_sgl_texture_refcount[slot] <= 0) {
      return slot;
    }
    slot = slot + 1;
  } while (slot < 500);
  log_printf_noop(g_str_error___sgl_GetBlankTextureSlot__,500);
  return -1;
}

/* 0x00402930 */
/* 0x00402930 */
uint sgl_create_gl_texture(void)
{
  int internalformat;
  uint gl_texture;
  
  glGenTextures(1,&gl_texture);
  glBindTexture(0xde1,gl_texture);
  glPixelStorei(0xcf5,1);
  glTexParameteri(0xde1,0x2800,0x2601);
  glTexParameteri(0xde1,0x2801,0x2601);
  internalformat = (g_sgl_images[0].channels == 1) ? 0x8057 : 0x8056;
  if (g_sgl_internalformat_override_enable != 0) {
    internalformat = g_sgl_internalformat_override;
  }
  glTexImage2D(0xde1,0,internalformat,g_sgl_images[0].width,g_sgl_images[0].height,0,0x1908,0x1401
               ,g_sgl_images[0].pixels);
  return gl_texture;
}

/* 0x004029e0 */
/* 0x004029e0 */
int sgl_load_bmp(int is_alpha,char *path)
{
  SglImage *img;
  int handle;
  int x;
  int y;
  int row_size;
  int total;
  byte *dst;
  byte *src;
  struct {
    ushort bfType,biPlanes,biBitCount,bfReserved1,bfReserved2;
    uint bfSize,bfOffBits,biSize,biCompression,biSizeImage,biClrUsed,biClrImportant;
    int biWidth,biHeight,biXPelsPerMeter,biYPelsPerMeter;
  } h;
  byte row[768];
  
  img = &g_sgl_images[is_alpha];
  img->loaded = 0;
  if (path != (char *)0x0) {
    handle = ex_fopen(path,g_str_rb);
    if (handle == 0) {
      log_printf_noop(g_str_error__sgl_Load_BMP___Can_t_find,path);
      return 0;
    }
    ex_fread(&h.bfType,2,1,handle);
    ex_fread(&h.bfSize,4,1,handle);
    ex_fread(&h.bfReserved1,2,1,handle);
    ex_fread(&h.bfReserved2,2,1,handle);
    ex_fread(&h.bfOffBits,4,1,handle);
    ex_fread(&h.biSize,4,1,handle);
    ex_fread(&h.biWidth,4,1,handle);
    ex_fread(&h.biHeight,4,1,handle);
    ex_fread(&h.biPlanes,2,1,handle);
    ex_fread(&h.biBitCount,2,1,handle);
    ex_fread(&h.biCompression,4,1,handle);
    ex_fread(&h.biSizeImage,4,1,handle);
    ex_fread(&h.biXPelsPerMeter,4,1,handle);
    ex_fread(&h.biYPelsPerMeter,4,1,handle);
    ex_fread(&h.biClrUsed,4,1,handle);
    ex_fread(&h.biClrImportant,4,1,handle);
    img->width = h.biWidth;
    img->pitch = h.biWidth * 4;
    img->height = h.biHeight;
    total = img->pitch * h.biHeight;
    row_size = h.biWidth * 3;
    for (y = 0; y < h.biHeight; y++) {
      ex_fread(row,row_size,1,handle);
      dst = img->pixels + (total - img->pitch * (y + 1));
      src = row;
      for (x = 0; x < h.biWidth; x++) {
        dst[0] = src[2];
        dst[1] = src[1];
        dst[2] = src[0];
        if (src[1] + src[2] + src[0] == 0) {
          dst[3] = 0;
        }
        else {
          dst[3] = 0xff;
        }
        dst += 4;
        src += 3;
      }
    }
    img->loaded = 1;
    ex_fclose(handle);
  }
  return 1;
}

/* 0x00402c20 */
void sgl_png_read_callback(png_structp png_ptr,png_bytep data,png_size_t length)
{
  DWORD bytes_read;
  
  bytes_read = ex_fread(data,1,length,g_sgl_png_ex_file);
  if (bytes_read != length) {
    log_printf_noop(g_str_error__sgl_Load_PNG___file_read_e);
                    /* WARNING: Subroutine does not return */
    longjmp(png_ptr->jmpbuf,1);
  }
  return;
}

/* 0x00402c60 */
int sgl_load_png(int is_alpha,char *path)
{
  byte *rows[256];   /* libpng row pointers */
  int bit_depth;
  int row_bytes;
  SglImage *img;
  int color_type;
  png_uint_32 width;
  png_uint_32 height;
  png_infop info;
  png_structp png;
  uint y;
  int i;
  byte *src;
  byte *dst;
  
  img = &g_sgl_images[is_alpha];
  img->loaded = 0;
  g_sgl_png_ex_file = ex_fopen(path,g_str_rb);
  if (g_sgl_png_ex_file == 0) {
    log_printf_noop(g_str_error__sgl_Load_PNG___can_t_find,path);
    return 0;
  }
  png = png_create_read_struct(g_str_1_2_5,0,0,0);
  if (png == (png_structp)0x0) {
    ex_fclose(g_sgl_png_ex_file);
    log_printf_noop(g_str_error__sgl_Load_PNG___png_create_0043a438,path);
    return 0;
  }
  info = png_create_info_struct(png);
  if (info == 0) {
    png_destroy_read_struct(&png,&info,0);
    ex_fclose(g_sgl_png_ex_file);
    log_printf_noop(g_str_error__sgl_Load_PNG___png_create_0043a3e8,path);
    return 0;
  }
  png_set_read_fn(png,0,sgl_png_read_callback);
  if (setjmp(png->jmpbuf) != 0) {
    png_destroy_read_struct(&png,&info,0);
    ex_fclose(g_sgl_png_ex_file);
    return 0;
  }
  png_read_info(png,info);
  png_get_IHDR(png,info,&width,&height,&bit_depth,&color_type,0,0,0);
  png_read_update_info(png,info);
  png_get_IHDR(png,info,&width,&height,&bit_depth,&color_type,0,0,0);
  if ((width > 0x100) || (height > 0x100)) {
    log_printf_noop(g_str_error__sgl_Load_PNG___invalid_fi,path);
    longjmp(png->jmpbuf,1);
  }
  if ((color_type & 2) != 2) {
    log_printf_noop(g_str_error__sgl_Load_PNG___invalid_co,path);
    longjmp(png->jmpbuf,1);
  }
  row_bytes = png_get_rowbytes(png,info);
  for (y = 0; y < height; y++) {
    rows[y] = img->pixels + y * row_bytes;
  }
  png_read_image(png,rows);
  png_read_end(png,info);
  png_destroy_read_struct(&png,&info,0);
  ex_fclose(g_sgl_png_ex_file);
  if (color_type == 2) {
    /* expand RGB to RGBA in place, from the last pixel back; black becomes transparent */
    i = row_bytes * height - 3;
    src = img->pixels + i;
    dst = img->pixels + width * height * 4 - 4;
    do {
      dst[0] = src[0];
      dst[1] = src[1];
      dst[2] = src[2];
      if (src[0] + src[2] + src[1] == 0) {
        dst[3] = 0;
      }
      else {
        dst[3] = 0xff;
      }
      dst -= 4;
      src -= 3;
      i -= 3;
    } while (i >= 0);
  }
  img->width = width;
  img->height = height;
  img->pitch = row_bytes;
  img->loaded = 1;
  return 1;
}
