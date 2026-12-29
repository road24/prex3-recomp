/* stx.c: STX step chart loading
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "vfs.h"   /* rebuild: file access through the VFS */

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_STEP__s_STX[12] = "STEP\\%s.STX";  /* 0x0044116c string */
static int g_stx_light_block_counts[50];
static STXHeader g_stx_header;
static byte g_stx_chart_first4[4];  /* load_stx_step_file 0x419207: fread(,1,4,) at the start of a chart section; never read */
static int g_stx_block_counts[50];
static int g_stx_packed_size;
static uint g_stx_unpacked_size;  /* load_stx_step_file: set to 0x200000 and passed by address as uncompress's destLen (push 0xefca8c at 0x419287, 0x41948a) */
/* used by other files too: declared in piu32.h */
STXBlock g_stx_light_blocks[50][10];  /* 0x00edb490 */
STXBlock g_stx_blocks[50][10];  /* 0x00eec020 */

/* 0x00419050 */
int read_stx_header(char *path,void *header)
{
  void *stream;
  int file_pos;
  
  stream = vfs_open(path,g_str_rb);
  if (stream == NULL) {
    return 0;
  }
  vfs_read(header,1,0x120,stream);
  file_pos = (long)vfs_tell(stream);
  vfs_close(stream);
  return file_pos;
}

/* 0x004190a0 */
int load_step_by_name(char *name,int chart)
{
  int loaded;
  char path [64];
  
  sprintf(path,g_str_STEP__s_STX,name);
  loaded = load_stx_step_file(path,chart);
  return loaded;
}

/* 0x004190d0 */
int load_stx_step_file(char *path,int chart)
{
#ifndef PIU_ORIGINAL
  uLongf unpacked_len;   /* rebuild: see the uncompress calls */
#endif
  void *fp;
  int i;
  int j;
  int l;
  int m;
  int err;
  bool mirror;
  byte *p;
  
  /* 17000 dwords each in the original (the 32-bit size of the 50 x 10 blocks; STXBlock holds a pointer) */
  memset(g_stx_blocks,0,sizeof(g_stx_blocks));
  memset(g_stx_light_blocks,0,sizeof(g_stx_light_blocks));
  memset(g_stx_block_counts,0,sizeof(g_stx_block_counts));
  memset(g_stx_light_block_counts,0,sizeof(g_stx_light_block_counts));
  g_stx_packed_size = 0;
  g_stx_unpacked_size = 0;
  if (read_stx_header(path,&g_stx_header) == 0) {
    return 0;
  }
  pump_set_dir(0);
  fp = vfs_open(path,g_str_rb);
  if (fp == NULL) {
    return 0;
  }
  switch(chart) {
  case 0:
    vfs_seek(fp,g_stx_header.offset_practice,0);
    mirror = true;
    break;
  case 1:
    vfs_seek(fp,g_stx_header.offset_normal,0);
    mirror = true;
    break;
  case 2:
    vfs_seek(fp,g_stx_header.offset_hard,0);
    mirror = true;
    break;
  case 3:
    vfs_seek(fp,g_stx_header.offset_nightmare,0);
    mirror = false;
    break;
  case 4:
    vfs_seek(fp,g_stx_header.offset_crazy,0);
    mirror = true;
    break;
  case 5:
    vfs_seek(fp,g_stx_header.offset_full_double,0);
    mirror = false;
    break;
  case 6:
    vfs_seek(fp,g_stx_header.offset_half_double,0);
    mirror = false;
    break;
  case 7:
    vfs_seek(fp,g_stx_header.offset_division,0);
    mirror = true;
    break;
  case 8:
    vfs_seek(fp,g_stx_header.offset_lightmap,0);
    mirror = false;
    break;
  default:
    return 0;
  }
  vfs_read(g_stx_chart_first4,1,4,fp);
  for (i = 0; i < 50; i++) {
    vfs_read(&g_stx_block_counts[i],4,1,fp);
  }
  /* as in the original, j is bounded by the count read from the file only: a count above 10 writes
     sub-block 10 and up, which is the next block's storage (same in the light-block loop below) */
  for (i = 0; i < 50; i++) {
    for (j = 0; j < g_stx_block_counts[i]; j++) {
      vfs_read(&g_stx_packed_size,4,1,fp);
      vfs_read(g_scratch_buffer,g_stx_packed_size,1,fp);
      g_stx_unpacked_size = 0x200000;
#ifdef PIU_ORIGINAL
      err = uncompress(g_unpack_buffer,&g_stx_unpacked_size,g_scratch_buffer,g_stx_packed_size);
#else
      /* rebuild: zlib's length is a uLongf (8 bytes on 64-bit) */
      unpacked_len = g_stx_unpacked_size;
      err = uncompress(g_unpack_buffer,&unpacked_len,g_scratch_buffer,g_stx_packed_size);
      g_stx_unpacked_size = (uint)unpacked_len;
#endif
      if (err != 0) {
        vfs_close(fp);
        return 0;
      }
      p = g_unpack_buffer;
      memcpy(&g_stx_blocks[i][j].header,p,sizeof(STXBlockHeader));
      p += sizeof(STXBlockHeader);
      g_stx_blocks[i][j].num_lines = *(int *)p;
      p += 4;
      g_stx_blocks[i][j].num_lines++;
      g_stx_blocks[i][j].lines = malloc((g_stx_blocks[i][j].num_lines + 1) * 10);
      memset(g_stx_blocks[i][j].lines,0,(g_stx_blocks[i][j].num_lines + 1) * 10);
      for (l = 0; l < g_stx_blocks[i][j].num_lines - 1; l++) {
        for (m = 0; m < 10; m++) {
          g_stx_blocks[i][j].lines[l * 10 + m] = *p++;
        }
        p += 3;
        if (mirror == true) {
          g_stx_blocks[i][j].lines[l * 10 + 5] = g_stx_blocks[i][j].lines[l * 10];
          g_stx_blocks[i][j].lines[l * 10 + 6] = g_stx_blocks[i][j].lines[l * 10 + 1];
          g_stx_blocks[i][j].lines[l * 10 + 7] = g_stx_blocks[i][j].lines[l * 10 + 2];
          g_stx_blocks[i][j].lines[l * 10 + 8] = g_stx_blocks[i][j].lines[l * 10 + 3];
          g_stx_blocks[i][j].lines[l * 10 + 9] = g_stx_blocks[i][j].lines[l * 10 + 4];
        }
      }
    }
  }
  vfs_close(fp);
  fp = vfs_open(path,g_str_rb);
  if (fp == NULL) {
    return 0;
  }
  {
    /* its own block: the original shares this slot with a temporary of the first half */
    int dummy;
    vfs_seek(fp,g_stx_header.offset_lightmap,0);
    vfs_read(&dummy,1,4,fp);
    for (i = 0; i < 50; i++) {
      vfs_read(&g_stx_light_block_counts[i],4,1,fp);
    }
    for (i = 0; i < 50; i++) {
      for (j = 0; j < g_stx_light_block_counts[i]; j++) {
        vfs_read(&g_stx_packed_size,4,1,fp);
        vfs_read(g_scratch_buffer,g_stx_packed_size,1,fp);
        g_stx_unpacked_size = 0x200000;
#ifdef PIU_ORIGINAL
        err = uncompress(g_unpack_buffer,&g_stx_unpacked_size,g_scratch_buffer,g_stx_packed_size);
#else
        /* rebuild: zlib's length is a uLongf (8 bytes on 64-bit) */
        unpacked_len = g_stx_unpacked_size;
        err = uncompress(g_unpack_buffer,&unpacked_len,g_scratch_buffer,g_stx_packed_size);
        g_stx_unpacked_size = (uint)unpacked_len;
#endif
        if (err != 0) {
          vfs_close(fp);
          return 0;
        }
        p = g_unpack_buffer;
        memcpy(&g_stx_light_blocks[i][j].header,p,sizeof(STXBlockHeader));
        p += sizeof(STXBlockHeader);
        g_stx_light_blocks[i][j].num_lines = *(int *)p;
        p += 4;
        g_stx_light_blocks[i][j].num_lines++;
        g_stx_light_blocks[i][j].lines = malloc((g_stx_light_blocks[i][j].num_lines + 1) * 3);
        memset(g_stx_light_blocks[i][j].lines,0,(g_stx_light_blocks[i][j].num_lines + 1) * 3);
        for (l = 0; l < g_stx_light_blocks[i][j].num_lines - 1; l++) {
          p += 10;
          for (m = 0; m < 3; m++) {
            g_stx_light_blocks[i][j].lines[l * 3 + m] = *p++;
          }
        }
      }
    }
  }
  vfs_close(fp);
  return 1;
}

/* 0x00419600 */
void free_step_data(void)
{
  int i;
  int j;
  STXBlock *block;

  for (i = 0; i < 50; i++) {
    for (j = 0; j < g_stx_block_counts[i]; j++) {
      block = &g_stx_blocks[i][j];
      if (block->lines != NULL && block->num_lines != 0) {
        free(block->lines);
        block->lines = NULL;
      }
    }
  }
  for (i = 0; i < 50; i++) {
    for (j = 0; j < g_stx_light_block_counts[i]; j++) {
      block = &g_stx_light_blocks[i][j];
      if (block->lines != NULL && block->num_lines != 0) {
        free(block->lines);
        block->lines = NULL;
      }
    }
  }
  return;
}
