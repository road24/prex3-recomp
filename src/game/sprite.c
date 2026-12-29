/* sprite.c: sprites (SPR, SP2, TGA)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_T[2] = "T";  /* 0x004408dc char[2] */
static char g_str_delims_space_tab_cr_lf[5] = " \t\r\n";  /* 0x00441178 char[5] */
static char g_str_sp2[4] = "sp2";  /* 0x00441250 char[4] */
static char g_str_spr[4] = "spr";  /* 0x00441254 char[4] */
static char g_str_tga[4] = "tga";  /* 0x00441258 char[4] */
static char g_str_delims_space_dot[3] = " .";  /* 0x0044125c char[3] */
static char g_str_dot[2] = ".";  /* 0x00441260 char[2] */
static char g_str_TM___SPRITE____spLoadTarga___s__[52] = "TM - SPRITE : _spLoadTarga( %s ) - file not found\n ";  /* 0x00441264 string */
static char g_str_NUM[4] = "NUM";  /* 0x00441298 char[4] */
static char g_str_TYPE[5] = "TYPE";  /* 0x0044129c char[5] */
static char g_str__spLoadSPR___s_____file_not_foun[36] = "_spLoadSPR( %s ) - file not found\n ";  /* 0x004412a4 string */
static char g_str_PATTERN[8] = "PATTERN";  /* 0x004412c8 string */
static char g_str_ANI[4] = "ANI";  /* 0x004412d0 char[4] */
static char g_str_TILE[5] = "TILE";  /* 0x004412d4 char[5] */
static char g_str__spLoadSP2___s_____file_not_foun[36] = "_spLoadSP2( %s ) - file not found\n ";  /* 0x004412dc string */
static char *g_spr_token;  /* strtok result, stored only: spr_parse_frame_line 0x41a54a.. `mov ds:0xefcd94,eax` after call strtok */
static char g_sp2_line[256];  /* sp_load_sp2: the line buffer (res_fgets of 0xfa bytes, then strtok); its address is also the end bound of the g_tm_slots loop in tm_find_texture */
static char g_spr_texture_name[64];  /* one reference: spr_parse_frame_line passes it to tm_get_texture_info as the name output (strncpy of 0x20 bytes); never read */
static char g_spr_line[256];  /* sp_load_spr: the line buffer (res_fgets of 0xfa bytes, then strtok); no other reference */

/* 0x00419eb0 */
void sp_draw_sprite(Sprite *sprite,float progress)
{
  int w;
  int h;
  int cols;
  int rows;
  int x;
  int y;
  int i;
  int n;

  switch (sprite->type) {
  case 2:
    n = (int)sprite->frame_count;
    i = (int)((float)n * progress);
    if (i >= n) {
      i = n - 1;
    }
    sp_draw_frame(&sprite->frames[i]);
    break;
  case 3:
    w = (int)sprite->frames[0].x2;
    cols = (short)(sprite->pattern_b >> 16);
    rows = sprite->pattern_b & 0xff;
    h = -(int)sprite->frames[0].y2;
    if (sprite->pattern_a != 0) {
      for (x = 0; x < cols; x++) {
        for (y = 0; y < rows; y++) {
          glPushMatrix();
          glTranslatef((float)x * (float)w,(float)y * (float)h,0.0f);
          n = (int)sprite->frame_count;
          sp_draw_frame(&sprite->frames[((int)((float)n * (1.0f - progress)) + x * rows + y) % n]);
          glPopMatrix();
        }
      }
    }
    else {
      for (y = 0; y < rows; y++) {
        for (x = 0; x < cols; x++) {
          glPushMatrix();
          glTranslatef((float)x * (float)w,(float)y * (float)h,0.0f);
          n = (int)sprite->frame_count;
          sp_draw_frame(&sprite->frames[((int)((float)n * (1.0f - progress)) + y * cols + x) % n]);
          glPopMatrix();
        }
      }
    }
    break;
  default:
    for (i = (int)sprite->frame_count - 1; i >= 0; i--) {
      sp_draw_frame(&sprite->frames[i]);
    }
    break;
  }
  return;
}

/* 0x0041a0e0 */
void draw_frame_quad_stretched(SpriteFrame *frame,int y_bottom,int y_top)
{
  tm_bind_texture(frame->texture);
  glBegin(7);
  glTexCoord2f(frame->u1,frame->v1);
  glVertex2i((int)frame->x1,y_top);
  glTexCoord2f(frame->u2,frame->v1);
  glVertex2i((int)frame->x2,y_top);
  glTexCoord2f(frame->u2,frame->v2);
  glVertex2i((int)frame->x2,y_bottom);
  glTexCoord2f(frame->u1,frame->v2);
  glVertex2i((int)frame->x1,y_bottom);
                    /* WARNING: Could not recover jumptable at 0x0041a15c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glEnd();
  return;
}

/* 0x0041a170 */
void draw_textured_frame_quad(SpriteFrame *frame)
{
  tm_bind_texture(frame->texture);
  glBegin(7);
  glTexCoord2f(frame->u1,frame->v1);
  glVertex2i((int)frame->x1,(int)frame->y2);
  glTexCoord2f(frame->u2,frame->v1);
  glVertex2i((int)frame->x2,(int)frame->y2);
  glTexCoord2f(frame->u2,frame->v2);
  glVertex2i((int)frame->x2,(int)frame->y1);
  glTexCoord2f(frame->u1,frame->v2);
  glVertex2i((int)frame->x1,(int)frame->y1);
                    /* WARNING: Could not recover jumptable at 0x0041a1f2. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glEnd();
  return;
}

/* 0x0041a200 */
void sp_draw_frame(SpriteFrame *frame)
{
  tm_bind_texture(frame->texture);
  glBegin(7);
  glTexCoord2f(frame->u1,frame->v1);
  glVertex2i((int)frame->x1,0x1e0 - frame->y1);
  glTexCoord2f(frame->u2,frame->v1);
  glVertex2i((int)frame->x2,0x1e0 - frame->y1);
  glTexCoord2f(frame->u2,frame->v2);
  glVertex2i((int)frame->x2,0x1e0 - frame->y2);
  glTexCoord2f(frame->u1,frame->v2);
  glVertex2i((int)frame->x1,0x1e0 - frame->y2);
                    /* WARNING: Could not recover jumptable at 0x0041a29e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glEnd();
  return;
}

/* 0x0041a2b0 */
int sp_load_sprite(Sprite *sprite,char *path)
{
  char *ext;
  int result;
  char path_buf [256];
  
  sprite->frame_count = 0;
  strncpy(path_buf,path,0x3c);
  strtok(path_buf,g_str_dot);
  ext = strtok(NULL,g_str_delims_space_dot);
  if (strcmpi(ext,g_str_tga) == 0) {
    result = sp_load_targa(sprite,path);
  }
  else if (strcmpi(ext,g_str_spr) == 0) {
    result = sp_load_spr(sprite,path);
  }
  else if (strcmpi(ext,g_str_sp2) == 0) {
    result = sp_load_sp2(sprite,path);
  }
  else {
    return 0;
  }
  if (result == 0) {
    copy_path_basename(path_buf,path);
    strncpy(sprite->name,path_buf,0x10);
  }
  return result;
}

/* 0x0041a390 */
int sp_load_targa(Sprite *sprite,char *path)
{
  int texture;
  int height;
  int width;
  int bits_per_pixel;
  char texture_name [256];
  
  memset(sprite->frames,0,0xf00);
  texture = tm_load_texture(path);
  sprite->frames[0].texture = texture;
  if (texture == -1) {
    log_printf_noop(&g_log_object,g_str_TM___SPRITE____spLoadTarga___s__,path);
    return 0;
  }
  tm_get_texture_info(texture,&width,&height,&bits_per_pixel,texture_name);
  sprite->frames[0].x1 = 0;
  sprite->frames[0].y1 = 0;
  sprite->frames[0].u1 = 0.0;
  sprite->frames[0].x2 = (short)width;
  sprite->frames[0].v1 = 0.0;
  sprite->frames[0].u2 = 1.0;
  sprite->frames[0].v2 = 1.0;
  sprite->frames[0].y2 = (short)height;
  sprite->frame_count = 1;
  sprite->type = 1;
  return 1;
}

/* 0x0041a450 */
int sp_load_spr(Sprite *sprite,char *path)
{
  int handle;
  char *keyword;

  handle = res_fopen(path,g_current_res_pack);
  if (handle == -1) {
    log_printf_noop(&g_log_object,g_str__spLoadSPR___s_____file_not_foun,path);
    return 0;
  }
  while (1) {
    if (res_fgets(g_spr_line,0xfa,handle) == 0) break;
    keyword = strtok(g_spr_line,g_str_delims_space_tab_cr_lf);
    if (keyword != NULL) {
      if (strcmpi(keyword,g_str_T) == 0) {
        spr_parse_frame_line(sprite);
      }
      else if (strcmpi(keyword,g_str_TYPE) == 0) {
        spr_parse_type_line(sprite);
      }
      else if (strcmpi(keyword,g_str_NUM) == 0) {
        spr_parse_num_line(sprite);
      }
    }
  }
  res_fclose(handle);
  return (int)sprite->frame_count;
}

/* 0x0041a530 */
void spr_parse_frame_line(Sprite *sprite)
{
  int frame_index;
  Sprite *spr;
  int texture;
  int value;
  /* Stack layout of the original: the width lives in the argument slot; height and the scratch int are one 8-byte
     object (height below). Each size is converted to float in place before its first division, the first three
     UV numbers go through the bits-per-pixel slot and the last one through the width slot. */
  union { int i; float f; } width;
  struct { union { int i; float f; } height; int n; } hb;
  
  spr = sprite;
  frame_index = sprite->frame_count;
  g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  texture = tm_load_texture(g_spr_token);
  spr->frames[frame_index].texture = texture;
  if (texture != -1) {
    tm_get_texture_info(texture,&width.i,&hb.height.i,&hb.n,g_spr_texture_name);
    if ((width.i != 0) && (hb.height.i != 0)) {
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      value = atoi(g_spr_token);
      spr->frames[frame_index].x1 = (short)value;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      value = atoi(g_spr_token);
      spr->frames[frame_index].y1 = (short)value;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      value = atoi(g_spr_token);
      spr->frames[frame_index].x2 = (short)value;
      spr->frames[frame_index].x2 += spr->frames[frame_index].x1;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      value = atoi(g_spr_token);
      spr->frames[frame_index].y2 = (short)value;
      spr->frames[frame_index].y2 += spr->frames[frame_index].y1;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      width.f = (float)width.i;
      hb.n = atoi(g_spr_token);
      spr->frames[frame_index].u1 = (float)hb.n / width.f;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      hb.height.f = (float)hb.height.i;
      hb.n = atoi(g_spr_token);
      spr->frames[frame_index].v1 = (float)hb.n / hb.height.f;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      hb.n = atoi(g_spr_token);
      spr->frames[frame_index].u2 = (float)hb.n / width.f;
      g_spr_token = strtok(NULL,g_str_delims_space_tab_cr_lf);
      width.i = atoi(g_spr_token);
      spr->frames[frame_index].v2 = (float)width.i / hb.height.f;
      spr->frame_count = spr->frame_count + 1;
    }
  }
  return;
}

/* 0x0041a6d0 */
void spr_parse_type_line(Sprite *sprite)
{
  char *token;
  int value;
  
  sprite->pattern_b = 0;
  sprite->pattern_a = 0;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  if (strcmpi(token,g_str_TILE) == 0) {
    sprite->type = 1;
    return;
  }
  if (strcmpi(token,g_str_ANI) == 0) {
    sprite->type = 2;
    return;
  }
  if (strcmpi(token,g_str_PATTERN) == 0) {
    sprite->type = 3;
    token = strtok(NULL,g_str_delims_space_tab_cr_lf);
    value = atoi(token);
    sprite->pattern_a = value;
    token = strtok(NULL,g_str_delims_space_tab_cr_lf);
    value = atoi(token);
    sprite->pattern_b = value << 0x10;
    token = strtok(NULL,g_str_delims_space_tab_cr_lf);
    value = atoi(token);
    sprite->pattern_b = sprite->pattern_b + value;
    return;
  }
  sprite->type = 0;
  return;
}

/* 0x0041a7a0 */
void spr_parse_num_line(Sprite *sprite)
{
  strtok(NULL,g_str_delims_space_tab_cr_lf);
  memset(sprite->frames,0,0xf00);
  return;
}

/* 0x0041a7d0 */
int sp_load_sp2(Sprite *sprite,char *path)
{
  int handle;
  char *keyword;

  handle = res_fopen(path,g_current_res_pack);
  if (handle == -1) {
    log_printf_noop(&g_log_object,g_str__spLoadSP2___s_____file_not_foun,path);
    return 0;
  }
  while (1) {
    if (res_fgets(g_sp2_line,0xfa,handle) == 0) break;
    keyword = strtok(g_sp2_line,g_str_delims_space_tab_cr_lf);
    if (keyword != NULL) {
      if (strcmpi(keyword,g_str_T) == 0) {
        sp2_parse_frame_line(sprite);
      }
      else if (strcmpi(keyword,g_str_TYPE) == 0) {
        spr_parse_type_line(sprite);
      }
      else if (strcmpi(keyword,g_str_NUM) == 0) {
        spr_parse_num_line(sprite);
      }
    }
  }
  res_fclose(handle);
  return (int)sprite->frame_count;
}

/* 0x0041a8b0 */
void sp2_parse_frame_line(Sprite *sprite)
{
  int frame_index;
  char *token;
  int texture;
  int value;
  
  frame_index = sprite->frame_count;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  strncpy(sprite->frames[frame_index].name,token,0x1e);
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  texture = tm_load_texture(token);
  sprite->frames[frame_index].texture = texture;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].x1 = (short)value;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].y1 = (short)value;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].x2 = (short)value;
  sprite->frames[frame_index].x2 += sprite->frames[frame_index].x1;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].y2 = (short)value;
  sprite->frames[frame_index].y2 += sprite->frames[frame_index].y1;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].u1 = (float)value * 0.00390625f;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].v1 = (float)value * 0.00390625f;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].u2 = (float)value * 0.00390625f + sprite->frames[frame_index].u1;
  token = strtok(NULL,g_str_delims_space_tab_cr_lf);
  value = atoi(token);
  sprite->frames[frame_index].v2 = (float)value * 0.00390625f + sprite->frames[frame_index].v1;
  sprite->frame_count = sprite->frame_count + 1;
  return;
}

/* 0x0041a9f0 */
void replace_extension(char *path,char *ext)
{
  int len;
  int i;
  len = strlen(path);
  for (i = 0; i < len; i++) {
    if (path[i] == '.') {
      strcpy(path + i,ext);
      return;
    }
  }
  return;
}

/* 0x0041aa30 */
int copy_path_basename(char *dest,char *path)
{
  int i;

  for (i = strlen(path); i >= 0; i--) {
    if (path[i] == '\\') {
      strcpy(dest,path + i + 1);
      return 1;
    }
  }
  strcpy(dest,path);
  return 1;
}
