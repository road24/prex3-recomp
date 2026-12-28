/* exfile.c: ExFile archives
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* 0x0041db80 */
void __cdecl init_ex_file(void)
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
int __cdecl ex_file_open(char *path)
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
int __cdecl ex_fopen(char *name,char *mode)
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
DWORD __cdecl ex_fread(void *buf,int size,int count,int handle)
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
void __cdecl ex_fclose(int handle)
{
  g_ex_file_handles[handle].entry = -1;
  g_ex_file_handles[handle].position = -1;
  return;
}

/* 0x0041de00 */
int __cdecl ex_feof(int handle)
{
  return (uint)(g_ex_file_handles[handle].position >=
                g_ex_file_entries[g_ex_file_handles[handle].entry].size +
                g_ex_file_entries[g_ex_file_handles[handle].entry].offset);
}

/* 0x0041de30 */
void __cdecl ex_file_close(void)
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
