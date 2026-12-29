/* anim_texture.c: animated material textures (VSL)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
/* used by other files too: declared in piu32.h */
int g_sgl_registry_color_count;  /* 0x004d9364 */

#ifdef PIU_ORIGINAL
/* the original allocates these arrays with operator new and releases them with operator delete (calls to 0x00429d4d
   and 0x00429d5b, not to malloc/free) */
#define malloc(n) operator new(n)
#define free(p) operator delete(p)
#endif

/* 0x00401050 */
void static_init_anim_textures_500(void)
{
  AnimTexture *anim_texture;
  int remaining;
  
  anim_texture = &g_vsl_material_slots[0].anim;
  remaining = 500;
  do {
    (anim_texture)->anim_texture_init();
    anim_texture = anim_texture + 2;
    remaining = remaining + -1;
  } while (remaining != 0);
  return;
}

/* 0x00402020 */
int anim_texture_load(AnimTexture *anim,char *color_files,char *alpha_files)
{
  int i;

  str_to_lower_inplace(color_files);
  str_to_lower_inplace(alpha_files);
  if (sgl_registry_file_name(color_files,alpha_files) == 0) {
    return 0;
  }
  (anim)->anim_texture_alloc(g_sgl_registry_color_count);
  for (i = 0; i < g_sgl_registry_color_count; i++) {
    anim->textures[i] = sgl_mix_image(g_sgl_registry_color_files[i],g_sgl_registry_alpha_files[i]);
    anim->frame_flags[i] = (uint)(strlen(g_sgl_registry_alpha_files[i]) > 2);
  }
  return 1;
}

/* 0x004020c0 */
int anim_texture_free(AnimTexture *anim)
{
  int i;
  
  i = 0;
  if (0 < anim->frame_count) {
    do {
      sgl_delete_one_texture(anim->textures[i]);
      i = i + 1;
    } while (i < anim->frame_count);
  }
  (anim)->anim_texture_release_arrays();
  return 1;
}

/* 0x00402100 */
int anim_texture_bind_frame(AnimTexture *anim,int frame)
{
  int bound;
  
  bound = sgl_bind_texture(anim->textures[frame]);
  return bound;
}

/* 0x00402f30 */
AnimTexture * AnimTexture::anim_texture_init()
{
  this->textures = (int *)0x0;
  this->frame_flags = (uint *)0x0;
  return this;
}

/* 0x00402f40 */
int AnimTexture::anim_texture_alloc(int frame_count)
{
  int *textures;
  uint *frame_flags;
  
  (this)->anim_texture_release_arrays();
  this->frame_count = frame_count;
  textures = (int *)malloc(frame_count * 4);
  this->textures = textures;
  if (textures == (int *)0x0) {
    return 0;
  }
  frame_flags = (uint *)malloc(frame_count * 4);
  this->frame_flags = frame_flags;
  return frame_flags != (uint *)0x0;
}

/* 0x00402f90 */
void AnimTexture::anim_texture_release_arrays()
{
  if (this->textures != (int *)0x0) {
    free(this->textures);
    this->textures = (int *)0x0;
  }
  if (this->frame_flags != (uint *)0x0) {
    free(this->frame_flags);
    this->frame_flags = (uint *)0x0;
  }
  return;
}
