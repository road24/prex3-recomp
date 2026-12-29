/* vsl_scene.c: main.vsl 3D background scene
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_error___Can_t_Load__s_[26] = "error : Can't Load  %s! \n";  /* 0x0043a4c8 string */
static char g_str_error___Can_t_find__s_[25] = "error : Can't find %s! \n";  /* 0x0043a4e4 string */
static VslModel g_vsl_models[99];
static int g_vsl_scene_frame_count;
static VslSceneFrame g_vsl_scene_frames[36000];
static int g_vsl_model_count;

/* 0x00403240 */
int load_vsl_scene(char *path)
{
  int handle;
  int loaded;
  int i;
  VslModel *model;
  char model_path [32];
  
  handle = ex_fopen(path,g_str_rb);
  if (handle == 0) {
    /* The original passes only the format (0x0040325e); its log function is
       empty. The rebuild passes the path so its PIU_LOG output stays valid. */
#ifdef PIU_ORIGINAL
    log_printf_noop((void *)g_str_error___Can_t_find__s_);
#else
    log_printf_noop(&g_log_object,g_str_error___Can_t_find__s_,path);
#endif
    return 0;
  }
  ex_fread(&g_vsl_model_count,4,1,handle);
  if (g_vsl_model_count >= 100) {
    g_vsl_model_count = 99;
  }
  i = 0;
  if (0 < g_vsl_model_count) {
    model = g_vsl_models;
    do {
      ex_fread(model_path,0x20,1,handle);
      loaded = (model)->vsl_model_load(model_path);
      if (loaded == 0) {
#ifdef PIU_ORIGINAL
        log_printf_noop((void *)g_str_error___Can_t_Load__s_,model_path);
#else
        log_printf_noop(&g_log_object,g_str_error___Can_t_Load__s_,model_path);
#endif
        return 0;
      }
      i = i + 1;
      model = model + 1;
    } while (i < g_vsl_model_count);
  }
  ex_fread(&g_vsl_scene_frame_count,4,1,handle);
  ex_fread(g_vsl_scene_frames,0xc,g_vsl_scene_frame_count,handle);
  ex_fclose(handle);
  return 1;
}

/* 0x00403330 */
void draw_vsl_scene(int frame)
{
  
  glDisable(0xb71);
  glEnable(0xb44);
  glCullFace(0x405);
  glMatrixMode(0x1701);
  glPushMatrix();
  glLoadIdentity();
  gluPerspective(73.74,1.333299994468689,0.009999999776482582,15.0);
  glMatrixMode(0x1700);
  glPushMatrix();
  glLoadIdentity();
  gluLookAt(0.0,0.0,3.200000047683716,0.0,0.0,-1.0,0.0,1.0,0.0);
  if (frame < g_vsl_scene_frame_count) {
    VslSceneFrame *scene_frame = &g_vsl_scene_frames[frame];
    int i;
    for (i = 0; i < 3; i++) {
      if (scene_frame->model[i] >= 0) {
        (g_vsl_models + scene_frame->model[i])->vsl_model_draw((int)scene_frame->model_frame[i]);
      }
    }
  }
  glMatrixMode(0x1700);
  glPopMatrix();
  glMatrixMode(0x1701);
  glPopMatrix();
  glDisable(0xb71);
  glDisable(0xb44);
  glEnable(0xbe2);
  glBlendFunc(0x302,0x303);
  return;
}

/* 0x00403470 */
void unload_vsl_scene(void)
{
  int i;
  VslModel *model;
  
  i = 0;
  if (0 < g_vsl_model_count) {
    model = g_vsl_models;
    do {
      (model)->vsl_model_free();
      i = i + 1;
      model = model + 1;
    } while (i < g_vsl_model_count);
  }
  sgl_free_materials_and_textures();
  g_vsl_model_count = 0;
  return;
}
