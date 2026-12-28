/* vsl_model.c: VSL model and mesh loading/drawing
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

#ifdef PIU_ORIGINAL
/* the original allocates these arrays with operator new and releases them with operator delete (calls to 0x00429d4d
   and 0x00429d5b, not to malloc/free) */
#define malloc(n) operator new(n)
#define free(p) operator delete(p)
#endif

/* 0x00401b10 */
int VslFrameMatrix::vsl_read_matrix_4x3(int file)
{
  float m[12];  /* was m[0]..m[11], adjacent on the original stack */
  
  ex_fread(m,4,0xc,file);
  this->m[0] = m[0];
  this->m[4] = m[3];
  this->m[8] = m[6];
  this->m[0xc] = m[9];
  this->m[1] = m[1];
  this->m[5] = m[4];
  this->m[9] = m[7];
  this->m[0xd] = m[10];
  this->m[2] = m[2];
  this->m[6] = m[5];
  this->m[10] = m[8];
  this->m[0xe] = m[11];
  this->m[3] = 0.0;
  this->m[7] = 0.0;
  this->m[0xb] = 0.0;
  this->m[0xf] = 1.0;
  return 1;
}

/* 0x00401ba0 */
/* 0x00401ba0 */
int VslModel::vsl_model_load(char *path)
{
  int handle;
  int i;
  
  handle = ex_fopen(path,g_str_rb);
  if (handle == 0) {
    return 0;
  }
  ex_fread(&this->material_count,4,1,handle);
  this->materials = (int *)malloc(this->material_count << 2);
  if (this->materials == (int *)0x0) {
    return 0;
  }
  for (i = 0; i < this->material_count; i++) {
    this->materials[i] = vsl_load_material(handle);
    if (this->materials[i] < 0) {
      return 0;
    }
  }
  ex_fread(&this->unread_10,4,1,handle);
  ex_fread(&this->unread_14,4,1,handle);
  ex_fread(this,4,1,handle);
  this->meshes = (VslMesh *)malloc(this->mesh_count * sizeof(VslMesh));
  if (this->meshes == (VslMesh *)0x0) {
    return 0;
  }
  for (i = 0; i < this->mesh_count; i++) {
    if (this->meshes[i].vsl_mesh_load(handle) == 0) {
      ex_fclose(handle);
      return 0;
    }
  }
  ex_fclose(handle);
  return 1;
}

/* 0x00401cb0 */
void VslModel::vsl_model_free()
{
  int mesh_offset;
  int i;
  
  i = 0;
  if (0 < this->material_count) {
    do {
      vsl_free_material(this->materials[i]);
      i = i + 1;
    } while (i < this->material_count);
  }
  i = 0;
  if (0 < this->mesh_count) {
    mesh_offset = 0;
    do {
      (this->meshes + i)->vsl_mesh_free();   /* rebuild: was a 0x18-byte stride */
      i = i + 1;
      mesh_offset = mesh_offset + 0x18;
    } while (i < this->mesh_count);
  }
  if (this->meshes != (VslMesh *)0x0) {
    free(this->meshes);
    this->meshes = (VslMesh *)0x0;
  }
  if (this->materials != (int *)0x0) {
    free(this->materials);
    this->materials = (int *)0x0;
  }
  this->material_count = 0;
  this->mesh_count = 0;
  return;
}

/* 0x00401d30 */
void VslModel::vsl_model_draw(int frame)
{
  int mesh_offset;
  int i;
  
  i = 0;
  if (0 < this->mesh_count) {
    mesh_offset = 0;
    do {
      (this->meshes + i)->vsl_mesh_draw(frame);   /* rebuild: was a 0x18-byte stride */
      i = i + 1;
      mesh_offset = mesh_offset + 0x18;
    } while (i < this->mesh_count);
  }
  return;
}

/* 0x00401d60 */
/* 0x00401d60 */
int VslMesh::vsl_mesh_load(int file)
{
  int i;
  int total;
  char material_name [32];
  
  ex_fread(this,4,1,file);
  this->group_materials = (int *)malloc(this->group_count << 2);
  if (this->group_materials == (int *)0x0) {
    return 0;
  }
  for (i = 0; i < this->group_count; i++) {
    ex_fread(material_name,0x20,1,file);
    this->group_materials[i] = vsl_find_material(material_name);
    if (this->group_materials[i] < 0) {
      return 0;
    }
  }
  this->group_vertex_counts = (int *)malloc(this->group_count << 2);
  if (this->group_vertex_counts == (int *)0x0) {
    return 0;
  }
  ex_fread(this->group_vertex_counts,4,this->group_count,file);
  total = 0;
  for (i = 0; i < this->group_count; i++) {
    total += this->group_vertex_counts[i];
  }
  this->vertices_xyzuv = (float *)malloc(total * 0x14);
  if (this->vertices_xyzuv == (float *)0x0) {
    return 0;
  }
  ex_fread(this->vertices_xyzuv,0x14,total,file);
  ex_fread(&this->frame_count,4,1,file);
  this->frame_matrices = (VslFrameMatrix *)malloc(this->frame_count << 6);
  if (this->frame_matrices == (VslFrameMatrix *)0x0) {
    return 0;
  }
  for (i = 0; i < this->frame_count; i++) {
    this->frame_matrices[i].vsl_read_matrix_4x3(file);
  }
  return 1;
}

/* 0x00401ed0 */
void VslMesh::vsl_mesh_free()
{
  if (this->group_materials != (int *)0x0) {
    free(this->group_materials);
    this->group_materials = (int *)0x0;
  }
  if (this->group_vertex_counts != (int *)0x0) {
    free(this->group_vertex_counts);
    this->group_vertex_counts = (int *)0x0;
  }
  if (this->vertices_xyzuv != (float *)0x0) {
    free(this->vertices_xyzuv);
    this->vertices_xyzuv = (float *)0x0;
  }
  if (this->frame_matrices != (VslFrameMatrix *)0x0) {
    free(this->frame_matrices);
    this->frame_matrices = (VslFrameMatrix *)0x0;
  }
  return;
}

/* 0x00401f30 */
int VslMesh::vsl_mesh_draw(int frame)
{
  int group;
  int vertex_index;
  float *vertex;
  float rgba [4];
  
  vertex = this->vertices_xyzuv;
  glPushMatrix();
  glMultMatrixf(this->frame_matrices[frame].m);
  group = 0;
  if (0 < this->group_count) {
    do {
      vsl_apply_material(this->group_materials[group],frame,0,0,0);
      vsl_get_material_color(this->group_materials[group],frame,rgba);
      glColor4fv(rgba);
      glBegin(4);
      vertex_index = 0;
      if (0 < this->group_vertex_counts[group]) {
        do {
          glTexCoord2f(vertex[3],vertex[4]);
          glVertex3f(*vertex,vertex[1],vertex[2]);
          vertex = vertex + 5;
          vertex_index = vertex_index + 1;
        } while (vertex_index < this->group_vertex_counts[group]);
      }
      glEnd();
      group = group + 1;
    } while (group < this->group_count);
  }
  glPopMatrix();
  return 1;
}
