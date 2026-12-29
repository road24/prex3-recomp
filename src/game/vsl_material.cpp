/* vsl_material.c: VSL material slots
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static int g_vsl_material_used[500];
/* used by other files too: declared in piu32.h */
VslMaterialSlot g_vsl_material_slots[500];  /* 0x004c89a0 */

/* 0x00401070 */
int init_vsl_and_sgl_tables(void)
{
  int remaining;
  int *used_flag;
  
  used_flag = g_vsl_material_used;
  for (remaining = 500; remaining != 0; remaining = remaining + -1) {
    *used_flag = 0;
    used_flag = used_flag + 1;
  }
  memset(g_vsl_material_slots,0,sizeof(g_vsl_material_slots));   /* rebuild: was 4000 dwords */
  sgl_clear_material_table();
  sgl_clear_texture_tables();
  return 1;
}

#ifdef PIU_ORIGINAL
int thunk_sgl_clear_material_table(void);
#endif

/* 0x004010a0 */
int sgl_free_materials_and_textures(void)
{
#ifdef PIU_ORIGINAL
  thunk_sgl_clear_material_table();   /* the original calls the jmp thunk at 0x00401500 */
#else
  sgl_clear_material_table();
#endif
  sgl_delete_all_textures();
  return 1;
}

/* 0x004010b0 */
int vsl_get_blank_material_slot(void)
{
  int i;
  
  i = 0;
  do {
    if (g_vsl_material_used[i] == 0) {
      return i;
    }
    i = i + 1;
  } while (i < 500);
  return -1;
}

/* 0x004010d0 */
int vsl_load_material(int file)
{
  int i;
  int slot_index;
  int sgl_material_id;
  int loaded;
  int anim_frame_count;
  VslMaterialSlot *slot;
  int key_count;
  int has_texture;
  int texture_count;
  byte unused_4_bytes [4];
  SglMaterial material;
  byte unused_8_bytes [8];
  char alpha_file_name [32];
  char color_file_name [32];
  byte unused_texture_names [64];
  
  (&material)->material_init_keys();
  (&material)->material_reset_keys();
  ex_fread(&material,0x20,1,file);
  ex_fread(&has_texture,4,1,file);
  ex_fread(unused_4_bytes,4,1,file);
  if (has_texture != 0) {
    ex_fread(&texture_count,4,1,file);
    i = 0;
    if (0 < texture_count) {
      do {
        if (i == 0) {
          ex_fread(color_file_name,0x20,1,file);
          ex_fread(alpha_file_name,0x20,1,file);
        }
        else {
          ex_fread(unused_texture_names,0x20,2,file);
        }
        i = i + 1;
      } while (i < texture_count);
    }
  }
  ex_fread(&key_count,4,1,file);
  if (key_count <= 0) {
    return -1;
  }
  (&material)->material_alloc_keys(key_count);
  ex_fread(material.diffuse,0x10,key_count,file);
  ex_fread(material.ambient,0x10,key_count,file);
  ex_fread(material.specular,0x10,key_count,file);
  ex_fread(material.emission,0x10,key_count,file);
  ex_fread(material.shininess,4,key_count,file);
  ex_fread(&material.flags,4,1,file);
  ex_fread(&material.unread_28,4,1,file);
  ex_fread(unused_8_bytes,8,1,file);
  slot_index = vsl_get_blank_material_slot();
  slot = &g_vsl_material_slots[slot_index];
  sgl_material_id = sgl_create_material(&material);
  slot->key_count = material.key_count;
  slot->sgl_material = sgl_material_id;
  slot->is_animated = 0;
  (&material)->material_free_keys();
  if (has_texture != 0) {
    loaded = anim_texture_load(&slot->anim,color_file_name,alpha_file_name);
    if (loaded == 0) {
      return -1;
    }
    anim_frame_count = slot->anim.frame_count;
    slot->is_animated = 1;
    slot->anim_frame_count = anim_frame_count;
  }
  g_vsl_material_used[slot_index] = 1;
  return slot_index;
}

/* 0x00401330 */
int vsl_find_material(char *name)
{
  int sgl_index;
  int i;

  str_to_lower_inplace(name);
  sgl_index = sgl_find_material_lowercase(name);
  for (i = 0; i < 500; i++) {
    if (g_vsl_material_used[i] != 0 && g_vsl_material_slots[i].sgl_material == sgl_index) {
      return i;
    }
  }
  return -1;
}

/* 0x00401370 */
int vsl_apply_material(int id,int frame,uint flags,int force_blend_b,int additive_blend)
{
  int key_frame;
  int anim_frame;
  uint apply_flags;

  if (g_vsl_material_used[id] == 0) {
    return 0;
  }
  key_frame = frame % g_vsl_material_slots[id].key_count;
  anim_frame = 0;
  apply_flags = flags;
  if (g_vsl_material_slots[id].is_animated != 0) {
    anim_frame = frame % g_vsl_material_slots[id].anim_frame_count;
    apply_flags = g_vsl_material_slots[id].anim.frame_flags[anim_frame] | flags;
  }
  if (apply_material_gl_state(g_vsl_material_slots[id].sgl_material,key_frame,apply_flags,force_blend_b,additive_blend) == 0) {
    return 0;
  }
  if (g_vsl_material_slots[id].is_animated != 0) {
    if (anim_texture_bind_frame(&g_vsl_material_slots[id].anim,anim_frame) == 0) {
      return 0;
    }
  }
  return 1;
}

/* 0x00401410 */
int vsl_get_material_color(int id,int frame,float *out_rgba)
{
  int ok;
  
  if (g_vsl_material_used[id] == 0) {
    return 0;
  }
  ok = sgl_get_material_diffuse
                    (g_vsl_material_slots[id].sgl_material,
                     frame % g_vsl_material_slots[id].key_count,out_rgba);
  return ok;
}

/* 0x00401450 */
int vsl_free_material(int id)
{
  if (g_vsl_material_used[id] == 0) {
    return 0;
  }
  sgl_delete_material(g_vsl_material_slots[id].sgl_material);
  if (g_vsl_material_slots[id].is_animated != 0) {
    anim_texture_free(&g_vsl_material_slots[id].anim);
  }
  g_vsl_material_used[id] = 0;
  return 1;
}
