/* bga.c: BGA animation loading and drawing
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_Warning___pic___d______d__event_o[45] = "Warning - pic( %d ) = %d, event overflow - \n";  /* 0x0043a508 char[45] */
static char g_str_Error_in_BGA___PIC__d_[24] = "Error in BGA : PIC[%d]\n";  /* 0x0043a538 string */
static char g_str_Now_Loading__s___OK[20] = "Now Loading %s...OK";  /* 0x0043a550 string */
static char g_str_Load___s____[15] = "Load( %s ) - \n";  /* 0x0043a564 string */
static char g_str__BGA[5] = ".BGA";  /* 0x0043a588 char[5] */
static char g_str_fail____s[11] = "fail - %s\n";  /* 0x0043a590 string */
static char g_bga_file_name[64];
static char g_bga_file_magic[4];

/* 0x004034f0 */
/* Legacy (pre-BGA2) file layout, recovered from the assembly of
   bga_parse_legacy: read whole into one buffer, then converted. */
typedef struct BgaLegacyEvent {
  short time;
  short visible;
  float x;
  float y;
  float center_x;
  float center_y;
  float scale;          /* used for both axes */
  float rotation;
  float color[4];
} BgaLegacyEvent;         /* 0x2c */

typedef struct BgaLegacyLayer {
  char name[64];
  int event_count;
  byte unread_44[3884];  /* Sprite-sized gap; the file data does not fill it */
  BgaLegacyEvent events[300];
} BgaLegacyLayer;         /* 0x4300 */

typedef struct BgaLegacy {
  int header[3];
  byte unused_0c[12];
  BgaLegacyLayer layers[50];
} BgaLegacy;              /* 0xd1618 */

_Static_assert(sizeof(BgaLegacyEvent) == 0x2c, "BgaLegacyEvent size");
_Static_assert(sizeof(BgaLegacyLayer) == 0x4300, "BgaLegacyLayer size");
_Static_assert(sizeof(BgaLegacy) == 0xd1618, "BgaLegacy size");

int bga_parse_legacy(Bga *bga,char *name,int file)
{
  /* A 0xd1618-byte stack local (allocated with _chkstk) in the original;
     static here, cleared on every call as the original does. */
#ifdef PIU_ORIGINAL
  BgaLegacy legacy;
#else
  static BgaLegacy legacy;
#endif
  int i;
  int j;
  
  (void)name;
  memset(&legacy,0,sizeof(legacy));
  res_fread(&legacy.header[1],4,1,file);
  res_fread(&legacy.header[2],4,1,file);
  res_fread(&legacy.header[0],4,1,file);
  for (i = 0; i < 50; i = i + 1) {
    res_fread(legacy.layers[i].name,0x40,1,file);
    res_fread(&legacy.layers[i].event_count,4,1,file);
    /* The original tests the destination layer's count, which bga_load has
       just zeroed, so the overflow branch never runs (kept as is). */
    if (bga->layers[i].event_count > 300) {
      res_fread(legacy.layers[i].events,0x2c,300,file);
      res_fread(g_tm_pixel_buffer,0x2c,legacy.layers[i].event_count + -300,file);
      log_printf_noop(&g_log_object,g_str_Warning___pic___d______d__event_o,i,legacy.layers[i].event_count);
    }
    else {
      res_fread(legacy.layers[i].events,0x2c,legacy.layers[i].event_count,file);
    }
  }
  bga->magic = 0x32414742;  /* "BGA2" */
  for (i = 0; i < 50; i = i + 1) {
    strcpy(bga->layers[i].name,legacy.layers[i].name);
    bga->layers[i].event_count = legacy.layers[i].event_count;
    for (j = 0; j < 300; j = j + 1) {
      bga->layers[i].events[j].time = legacy.layers[i].events[j].time;
      bga->layers[i].events[j].visible = legacy.layers[i].events[j].visible;
      bga->layers[i].events[j].blend_mode = 0;
      bga->layers[i].events[j].x = legacy.layers[i].events[j].x;
      bga->layers[i].events[j].y = legacy.layers[i].events[j].y;
      bga->layers[i].events[j].center_x = legacy.layers[i].events[j].center_x;
      bga->layers[i].events[j].center_y = legacy.layers[i].events[j].center_y;
      bga->layers[i].events[j].scale_x = legacy.layers[i].events[j].scale;
      bga->layers[i].events[j].scale_y = legacy.layers[i].events[j].scale;
      bga->layers[i].events[j].rotation = legacy.layers[i].events[j].rotation;
      bga->layers[i].events[j].color[0] = legacy.layers[i].events[j].color[0];
      bga->layers[i].events[j].color[1] = legacy.layers[i].events[j].color[1];
      bga->layers[i].events[j].color[2] = legacy.layers[i].events[j].color[2];
      bga->layers[i].events[j].color[3] = legacy.layers[i].events[j].color[3];
    }
  }
  return 1;
}

/* 0x004036b0 */
/* 0x004036b0 */
int bga_parse_bga2(Bga *bga,char *name,int file)
{
  int i;
  
  res_fread(bga->header,4,3,file);
  for (i = 0; i < 50; i++) {
    res_fread(bga->layers[i].name,0x40,1,file);
    res_fread(&bga->layers[i].event_count,4,1,file);
    if (bga->layers[i].event_count < 0) {
      log_printf_noop(&g_log_object,g_str_Error_in_BGA___PIC__d_,i);
      bga->layers[i].event_count = 1;
    }
    if (bga->layers[i].event_count > 300) {
      res_fread(bga->layers[i].events,0x40,300,file);
      res_fread(g_tm_pixel_buffer,0x40,bga->layers[i].event_count + -300,file);
      log_printf_noop(&g_log_object,g_str_Warning___pic___d______d__event_o,i,bga->layers[i].event_count);
    }
    else {
      res_fread(bga->layers[i].events,0x40,bga->layers[i].event_count,file);
    }
  }
  return 1;
}

/* 0x00403790 */
/* 0x00403790 */
int bga_load(Bga *bga,char *name)
{
  int file;
  int layers_left;
  BgaLayer *layer;
  
  g_bga_color_scale = 1.0;
  g_bga_alpha_scale = 1.0;
  memset(bga,0,sizeof(Bga));   /* 0x11aae4 */
  pump_set_dir(0);
  g_current_res_pack = res_load(name);
  if (g_current_res_pack == -1) {
    log_printf_noop(&g_log_object,g_str_fail____s,name);  /* name pushed at 0x004037d1 */
    return 0;
  }
  copy_path_basename(g_bga_file_name,name);
  replace_extension(g_bga_file_name,g_str__BGA);
  draw_debug_status_line(g_str_Now_Loading__s___,name);
  log_printf_noop(&g_log_object,g_str_Load___s____,g_bga_file_name);
  file = res_fopen(g_bga_file_name,g_current_res_pack);
  if (file == -1) {
    res_unload(g_current_res_pack);
    return 0;
  }
  res_fread(g_bga_file_magic,4,1,file);
  if (g_bga_file_magic[0] == 'B' && g_bga_file_magic[1] == 'G' &&
      g_bga_file_magic[2] == 'A' && g_bga_file_magic[3] == '2') {
    bga_parse_bga2(bga,name,file);
  }
  else {
    bga_parse_legacy(bga,name,file);
  }
  res_fclose(file);
  layer = bga->layers;
  layers_left = 0x32;
  do {
    if ((layer->name[0] != '\0') && (layer->name[0] != ' ')) {
      sp_load_sprite(&layer->sprite,layer->name);
    }
    layer = layer + 1;
    layers_left = layers_left + -1;
  } while (layers_left != 0);
  res_unload(g_current_res_pack);
  draw_debug_status_line(g_str_Now_Loading__s___OK,name);
  return 1;
}

/* 0x004038f0 */
void set_blend_mode(int mode)
{
  switch(mode) {
  case 0:
    glBlendFunc(0x302,0x303);
    return;
  case 1:
    glBlendFunc(0x302,1);
    return;
  case 2:
    glBlendFunc(0,0x300);
    return;
  case 3:
    glBlendFunc(0x306,0x302);
    return;
  case 4:
    glBlendFunc(0x307,0x301);
  }
  return;
}

/* 0x00403970 */
int bga_layer_draw(BgaLayer *layer,int frame)
{
  BgaEvent *prev;
  BgaEvent *ev;
  int i;
  int n;
  float t;
  float color[4];
  float sx;
  float sy;
  float angle;
  float x;
  float y;

  n = layer->event_count;
  if (n == 0) {
    return 0;
  }
  if (frame < layer->events[0].time) {
    return 0;
  }
  for (i = 0; i < n; i++) {
    if (layer->events[i].time > frame) {
      goto found;
    }
  }
  return 1;
found:
  if (i == 0) {
    if (layer->events[0].visible == 0) {
      return 0;
    }
    color[0] = g_bga_color_scale * layer->events[0].color[0];
    color[1] = g_bga_color_scale * layer->events[0].color[1];
    color[2] = g_bga_color_scale * layer->events[0].color[2];
    color[3] = g_bga_alpha_scale * layer->events[0].color[3];
    glPushMatrix();
    glTranslatef(0.0f,480.0f,0.0f);
    glTranslatef(layer->events[0].x,-layer->events[0].y,0.0f);
    glTranslatef(layer->events[0].center_x,-layer->events[0].center_y,0.0f);
    glRotatef(layer->events[0].rotation,0.0f,0.0f,1.0f);
    glScalef(layer->events[0].scale_x,layer->events[0].scale_y,1.0f);
    glTranslatef(-layer->events[0].center_x,layer->events[0].center_y,0.0f);
    glTranslatef(0.0f,-480.0f,0.0f);
    glColor4fv(color);
    set_blend_mode((int)layer->events[0].blend_mode);
    sp_draw_sprite(&layer->sprite,0.0f);
    set_blend_mode(0);
    glPopMatrix();
    return 1;
  }
  ev = &layer->events[i];
  prev = ev - 1;
  if (prev->visible == 0) {
    return 0;
  }
  t = (float)(frame - prev->time) / (float)(ev->time - prev->time);
  color[0] = lerp(prev->color[0],ev->color[0],t) * g_bga_color_scale;
  color[1] = lerp(prev->color[1],ev->color[1],t) * g_bga_color_scale;
  color[2] = lerp(prev->color[2],ev->color[2],t) * g_bga_color_scale;
  color[3] = lerp(prev->color[3],ev->color[3],t) * g_bga_alpha_scale;
  sx = lerp(prev->scale_x,ev->scale_x,t);
  sy = lerp(prev->scale_y,ev->scale_y,t);
  angle = lerp(prev->rotation,ev->rotation,t);
  x = lerp(prev->x,ev->x,t);
  y = -lerp(prev->y,ev->y,t);
  glPushMatrix();
  glTranslatef(0.0f,480.0f,0.0f);
  glTranslatef(x,y,0.0f);
  glTranslatef(prev->center_x,-prev->center_y,0.0f);
  glRotatef(angle,0.0f,0.0f,1.0f);
  glScalef(sx,sy,1.0f);
  glTranslatef(-prev->center_x,prev->center_y,0.0f);
  glTranslatef(0.0f,-480.0f,0.0f);
  glColor4fv(color);
  set_blend_mode((int)prev->blend_mode);
  sp_draw_sprite(&layer->sprite,t);
  set_blend_mode(0);
  glPopMatrix();
  return 1;
}

/* 0x00403cc0 */
void bga_draw_frame(Bga *bga,int frame)
{
  BgaLayer *layer;
  int layers_left;
  
  if (frame < 0) {
    frame = 0;
  }
  layers_left = 0x32;
  layer = bga->layers;
  do {
    bga_layer_draw(layer,frame);
    layer = layer + 1;
    layers_left = layers_left + -1;
  } while (layers_left != 0);
  return;
}

/* 0x00403d00 */
void bga_draw_layer_frame(Bga *bga,int frame,int layer)
{
  if (frame < 0) {
    frame = 0;
  }
  if (layer >= 0 && layer <= 0x31) {
    bga_layer_draw(bga->layers + layer,frame);
  }
  return;
}

/* 0x00403d50 */
void bga_set_color_alpha_scale(float rgb_scale,float alpha_scale)
{
  g_bga_color_scale = rgb_scale;
  g_bga_alpha_scale = alpha_scale;
  return;
}
