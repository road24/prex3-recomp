/* sgl_material.c: sgl material table and GL material state
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_error__sgl_CreateMaterial___Can__0043a0cc[52] = "error: sgl_CreateMaterial - Can't allocate memory \n";  /* 0x0043a0cc string */
static char g_str_error__sgl_CreateMaterial___Can__0043a100[72] = "error: sgl_CreateMaterial - Can't register over max material num - %d \n";  /* 0x0043a100 string */
static char g_sgl_material_names[500][32];
static SglMaterial g_sgl_materials[500];
static int g_sgl_material_used[500];
static int g_sgl_material_count;

#ifdef PIU_ORIGINAL
/* the original allocates these arrays with operator new and releases them with operator delete (calls to 0x00429d4d
   and 0x00429d5b, not to malloc/free) */
#define malloc(n) operator new(n)
#define free(p) operator delete(p)
#endif

/* 0x004014c0 */
void static_init_materials_500(void)
{
  SglMaterial *material;
  int remaining;
  
  material = g_sgl_materials;
  remaining = 500;
  do {
    (material)->material_init_keys();
    material = material + 1;
    remaining = remaining + -1;
  } while (remaining != 0);
  return;
}

/* 0x004014e0 */
int sgl_clear_material_table(void)
{
  g_sgl_material_count = 0;
  memset(g_sgl_material_used,0,2000);
  return 1;
}

#ifdef PIU_ORIGINAL
/* 0x00401500: `jmp sgl_clear_material_table`. sgl_free_materials_and_textures calls this one. */
int thunk_sgl_clear_material_table(void)
{
  return sgl_clear_material_table();
}
#endif

/* 0x00401510 */
int sgl_find_material(char *name)
{
  int i;
  int found;

  i = 0;
  found = 0;
  if (0 < g_sgl_material_count) {
    do {
      if (g_sgl_material_used[i] != 0) {
        if (strcmp(name,g_sgl_material_names[i]) == 0) {
          return i;
        }
        found = found + 1;
      }
      i = i + 1;
    } while ((i < 500) && (found < g_sgl_material_count));
  }
  return -1;
}

/* 0x004015a0 */
int sgl_get_blank_material_slot(void)
{
  int i;
  
  i = 0;
  do {
    if (g_sgl_material_used[i] == 0) {
      return i;
    }
    i = i + 1;
  } while (i < 500);
  return -1;
}

/* 0x004015c0 */
int sgl_create_material(SglMaterial *src)
{
  bool allocated;
  int id;

  str_to_lower_inplace(src->name);
  id = sgl_find_material(src->name);
  if (id < 0) {
    id = sgl_get_blank_material_slot();
    if (id < 0) {
      log_printf_noop((void *)g_str_error__sgl_CreateMaterial___Can__0043a100,(char *)0x1f4);
      return -1;
    }
    allocated = (g_sgl_materials + id)->material_alloc_keys(src->key_count);
    if ((int)allocated == 0) {
      log_printf_noop((void *)g_str_error__sgl_CreateMaterial___Can__0043a0cc);
      return -1;
    }
    g_sgl_material_used[id] = 1;
    strcpy(g_sgl_material_names[id],src->name);
    g_sgl_material_count = g_sgl_material_count + 1;
    strcpy(g_sgl_materials[id].name,src->name);
    g_sgl_materials[id].flags = src->flags;
    g_sgl_materials[id].key_count = src->key_count;
    g_sgl_materials[id].unread_28 = src->unread_28;
    g_sgl_materials[id].line_width = src->line_width;
    memcpy(g_sgl_materials[id].ambient,src->ambient,src->key_count * 16);
    memcpy(g_sgl_materials[id].diffuse,src->diffuse,src->key_count * 16);
    memcpy(g_sgl_materials[id].specular,src->specular,src->key_count * 16);
    memcpy(g_sgl_materials[id].emission,src->emission,src->key_count * 16);
    memcpy(g_sgl_materials[id].shininess,src->shininess,src->key_count * 4);
  }
  return id;
}

/* 0x00401740 */
void sgl_delete_material(int id)
{
  if (g_sgl_material_used[id] != 0) {
    g_sgl_material_used[id] = 0;
    (g_sgl_materials + id)->material_free_keys();
    g_sgl_material_count = g_sgl_material_count + -1;
  }
  return;
}

/* 0x00401780 */
int apply_material_gl_state(int id,int key,int force_blend_a,int force_blend_b,int additive_blend)
{
  
  if (g_sgl_material_used[id] == 0) {
    return 0;
  }
  glColor4fv(g_sgl_materials[id].diffuse + key * 4);
  glMaterialfv(0x404,0x1200,g_sgl_materials[id].ambient + key * 4);
  glMaterialfv(0x404,0x1201,g_sgl_materials[id].diffuse + key * 4);
  glMaterialfv(0x404,0x1202,g_sgl_materials[id].specular + key * 4);
  glMaterialfv(0x404,0x1600,g_sgl_materials[id].emission + key * 4);
  glMaterialf(0x404,0x1601,g_sgl_materials[id].shininess[key]);
  if ((g_sgl_materials[id].flags & 4) != 0) {
    glLineWidth(g_sgl_materials[id].line_width);
  }
  if (((g_sgl_materials[id].flags & 0x10) == 0) && (additive_blend == 0)) {
    if (((((g_sgl_materials[id].flags & 0x20) == 0) && (force_blend_b == 0)) &&
        !(g_sgl_materials[id].diffuse[key * 4 + 3] < 0.99f)) && (force_blend_a == 0)) {
      glBlendFunc(1,0);
      glDisable(0xbe2);
      goto set_texture_parameters;
    }
    glEnable(0xbe2);
    glBlendFunc(0x302,0x303);
  }
  else {
    glEnable(0xbe2);
    glBlendFunc(1,1);
  }
set_texture_parameters:
  if ((g_sgl_materials[id].flags & 0x400) != 0) {
    glTexParameteri(0xde1,0x2802,0x2900);
  }
  else {
    glTexParameteri(0xde1,0x2802,0x2901);
  }
  if ((g_sgl_materials[id].flags & 0x800) != 0) {
    glTexParameteri(0xde1,0x2803,0x2900);
  }
  else {
    glTexParameteri(0xde1,0x2803,0x2901);
  }
  return 1;
}

/* 0x00401960 */
int sgl_get_material_diffuse(int id,int key,float *out_rgba)
{
  int i;

  if (g_sgl_material_used[id] == 0) {
    return 0;
  }
  for (i = 0; i < 4; i++) {
    out_rgba[i] = ((float *)g_sgl_materials[id].diffuse)[key * 4 + i];
  }
  return 1;
}

/* 0x004019b0 */
int sgl_find_material_lowercase(char *name)
{
  int id;
  
  str_to_lower_inplace(name);
  id = sgl_find_material(name);
  return id;
}

/* 0x004019d0 */
SglMaterial * SglMaterial::material_init_keys()
{
  this->key_count = 0;
  this->ambient = (float *)0x0;
  this->diffuse = (float *)0x0;
  this->specular = (float *)0x0;
  this->emission = (float *)0x0;
  this->shininess = (float *)0x0;
  return this;
}

/* 0x004019f0 */
void SglMaterial::material_reset_keys()
{
  this->key_count = 0;
  this->ambient = (float *)0x0;
  this->diffuse = (float *)0x0;
  this->specular = (float *)0x0;
  this->emission = (float *)0x0;
  this->shininess = (float *)0x0;
  return;
}

/* 0x00401a10 */
int SglMaterial::material_alloc_keys(int key_count)
{
  float *key_array;
  uint size;
  
  (this)->material_free_keys();
  this->key_count = key_count;
  size = key_count << 4;
  key_array = (float *)malloc(size);
  this->ambient = key_array;
  if (key_array == (float *)0x0) {
    return 0;
  }
  key_array = (float *)malloc(size);
  this->diffuse = key_array;
  if (key_array == (float *)0x0) {
    return 0;
  }
  key_array = (float *)malloc(size);
  this->specular = key_array;
  if (key_array == (float *)0x0) {
    return 0;
  }
  key_array = (float *)malloc(size);
  this->emission = key_array;
  if (key_array == (float *)0x0) {
    return 0;
  }
  key_array = (float *)malloc(key_count * 4);
  this->shininess = key_array;
  return (uint)(key_array != (float *)0x0);
}

/* 0x00401aa0 */
void SglMaterial::material_free_keys()
{
  this->key_count = 0;
  if (this->ambient != (float *)0x0) {
    free(this->ambient);
    this->ambient = (float *)0x0;
  }
  if (this->diffuse != (float *)0x0) {
    free(this->diffuse);
    this->diffuse = (float *)0x0;
  }
  if (this->specular != (float *)0x0) {
    free(this->specular);
    this->specular = (float *)0x0;
  }
  if (this->emission != (float *)0x0) {
    free(this->emission);
    this->emission = (float *)0x0;
  }
  if (this->shininess != (float *)0x0) {
    free(this->shininess);
    this->shininess = (float *)0x0;
  }
  return;
}
