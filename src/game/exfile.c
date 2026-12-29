/* exfile.c: ExFile archives
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_ExFileOpen_[35] = "ExFileOpen: \xb9\xad\xc0\xbd \xc6\xc4\xc0\xcf\xc0\xbb \xbf\xad\xc1\xf6 \xb8\xf8\xc7\xd4\n";  /* 0x004424e0 char[35] */
static char g_str_ExFileOpen___[49] = "ExFileOpen: \xc7\xf6\xc0\xe7 \xbb\xe7\xbf\xeb\xc1\xdf\xc0\xce \xc6\xc4\xc0\xcf \xb9\xad\xc0\xbd\xc0\xcc \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9.\n";  /* 0x00442504 char[49] */
static ExFileHeader g_ex_file_header;
static ExFileHandle g_ex_file_handles[10];
static ExFileEntry g_ex_file_entries[1000];
static intptr_t g_ex_file_handle;  /* rebuild: holds a pointer */

/* 0x0041db80 */
void init_ex_file(void)
{
  int i;
  
  g_ex_file_handle = 0;
  /* rebuild: indexed; the original walked &position with a 32-bit byte bound */
  for (i = 0; i < 10; i++) {
    g_ex_file_handles[i].entry = -1;
    g_ex_file_handles[i].position = -1;
  }
  return;
}

/* 0x0041dbb0 */
int ex_file_open(char *path)
{
  int retries;

  retries = 0;
  if (g_ex_file_handle != 0) {
    log_printf_noop(&g_log_object,g_str_ExFileOpen___);
    return 0;
  }
  init_ex_file();
  g_ex_file_handle = (intptr_t)ovr_fopen(path);
  if ((HANDLE)g_ex_file_handle == (HANDLE)0xffffffff) {
    g_ex_file_handle = 0;
    log_printf_noop(&g_log_object,g_str_ExFileOpen_);
    return 0;
  }
  ovr_fclose((HANDLE)g_ex_file_handle);
  g_ex_file_handle = 0;
  /* The original retries while the handle is 0 and also -1, which never holds: the loop runs once.
     The condition is kept because it is what the original compiled. */
  do {
    pump_set_dir(0);
    g_ex_file_handle = (intptr_t)ovr_fopen(path);
  } while (g_ex_file_handle == 0 && retries++ < 2 && g_ex_file_handle == -1);
  ovr_fread(&g_ex_file_header,0x4c,(HANDLE)g_ex_file_handle);
  if (strcmp(g_ex_file_header.magic,"fa!^`;_}<= ~..~") != 0) {
    ovr_fclose((HANDLE)g_ex_file_handle);
    g_ex_file_handle = 0;
    return 0;
  }
  ovr_fread(g_ex_file_entries,g_ex_file_header.entry_count * 0x28,(HANDLE)g_ex_file_handle);
  return 1;
}

/* 0x0041dcc0 */
int ex_fopen(char *name,char *mode)
{
  int entry;
  int handle;

  entry = 0;
  if (g_ex_file_header.entry_count > 0) {
    do {
      if (strcmp(strlwr(name),strlwr(g_ex_file_entries[entry].name)) == 0) break;
      entry = entry + 1;
    } while (entry < g_ex_file_header.entry_count);
  }
  if (entry == g_ex_file_header.entry_count) {
    return 0;
  }
  handle = 1;
  do {
    if (g_ex_file_handles[handle].position == -1) break;
    handle = handle + 1;
  } while (handle < 10);
  if (handle == 9) {
    return 0;
  }
  g_ex_file_handles[handle].entry = entry;
  g_ex_file_handles[handle].position = g_ex_file_entries[entry].offset;
  return handle;
}

/* 0x0041dd80 */
DWORD ex_fread(void *buf,int size,int count,int handle)
{
  DWORD bytes_read;
  DWORD position;

  position = g_ex_file_handles[handle].position;
  if (position == 0xffffffff) {
    return 0;
  }
  g_ovr_overlapped.Internal = 0;
  g_ovr_overlapped.InternalHigh = 0;
  g_ovr_overlapped.OffsetHigh = 0;
  g_ovr_overlapped.Offset = position;
  bytes_read = ovr_fread(buf,size * count,(HANDLE)g_ex_file_handle);
  g_ex_file_handles[handle].position = g_ovr_overlapped.Offset;
  return bytes_read;
}

/* 0x0041dde0 */
void ex_fclose(int handle)
{
  g_ex_file_handles[handle].entry = -1;
  g_ex_file_handles[handle].position = -1;
  return;
}

/* 0x0041de00 */
int ex_feof(int handle)
{
  return (uint)(g_ex_file_handles[handle].position >=
                g_ex_file_entries[g_ex_file_handles[handle].entry].size +
                g_ex_file_entries[g_ex_file_handles[handle].entry].offset);
}

/* 0x0041de30 */
void ex_file_close(void)
{
  int i;
  
  /* rebuild: indexed; the original walked &position with a 32-bit byte bound */
  for (i = 0; i < 10; i++) {
    g_ex_file_handles[i].entry = -1;
    g_ex_file_handles[i].position = -1;
  }
  ovr_fclose((HANDLE)g_ex_file_handle);
  g_ex_file_handle = 0;
  return;
}
