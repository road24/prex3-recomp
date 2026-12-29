/* respack.c: resource packs and overlay files
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#ifdef PIU_ORIGINAL
/* the original res_descramble_directory returns its running key (it is kept in al); piu32.h declares it void */
#define res_descramble_directory res_descramble_directory_void_decl
#endif
#include "piu32.h"
#ifdef PIU_ORIGINAL
#undef res_descramble_directory
byte res_descramble_directory(byte *data,int size);
#endif
#include "game_tables.h"
#include "vfs.h"   /* rebuild: file access through the VFS */

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_ovr_fread_____Timeout_Error___[32] = "ovr_fread() : Timeout Error...\n";  /* 0x00442458 string */
static char g_str_Res_load_Error____s__Check_sum_e[39] = "Res_load Error : %s (Check sum error)\n";  /* 0x00442478 string */
static char g_str_Res_load_Error____s__Resource_fi[47] = "Res_load Error : %s (Resource file not found)\n";  /* 0x004424a0 string */
static ResHandle g_res_handles[4];
static ResPack g_res_pack;
/* used by other files too: declared in piu32.h */
int g_file_read_timeout_count;  /* 0x0093cc98 */
_OVERLAPPED g_ovr_overlapped;  /* 0x012ff874 */

/* Order: adler32_buffer is defined BEFORE piu_adler32 here; the EXE has piu_adler32 first (0x0041d560).
   Measured with VC6 SP5 PP /O2: when piu_adler32's body precedes adler32_buffer in the same file, res_load keeps
   g_res_pack.data in ebx across its calls and is 355 bytes instead of the original's 350; with piu_adler32 after
   adler32_buffer, or in another file, res_load is identical. So the original compiler had not seen piu_adler32's
   body when it compiled adler32_buffer and res_load: piu_adler32 most likely sat in another source file. A link that
   wants the original function order has to move piu_adler32 to its own module. */

/* 0x0041d5c0 */
uint adler32_buffer(void *data,int size)
{
  uint adler;
  
  adler = piu_adler32(1,data,size);
  return adler;
}

/* 0x0041d560 */
uint piu_adler32(uint adler,byte *data,int size)
{
  uint low_sum;
  int i;
  uint high_sum;
  
  i = 0;
  low_sum = adler & 0xffff;
  high_sum = adler >> 0x10;
  if (0 < size) {
    do {
      low_sum = (data[i] + low_sum) % 0xfff1;
      high_sum = (high_sum + low_sum) % 0xfff1;
      i = i + 1;
    } while (i < size);
  }
  return high_sum * 0x10000 + low_sum;
}

/* 0x0041d5e0 */
#ifdef PIU_ORIGINAL
byte res_descramble_directory(byte *data,int size)
#else
void res_descramble_directory(byte *data,int size)
#endif
{
  int i;
  byte key = 0x5c;

  for (i = 0; i < size; i++) {
    data[i] ^= key;
    key -= 0x3f;
  }
#ifdef PIU_ORIGINAL
  return key;   /* nothing uses it */
#endif
}

/* 0x0041d610 */
byte res_decrypt_entry(byte *data,int size,byte *key16)
{
  byte key[16];
  int i;

  lockchip_dec_chunk(0x10,key16,key);
  for (i = 0; i < size; i++) {
    data[i] ^= key[i % 16];
    key[i % 16] += 0x54;
  }
  return key[0];
}

/* 0x0041d670 */
void ovr_init(void)
{
  /* one 0xb020-byte clear in the original: sizeof(ResPack) with 4-byte pointers */
  memset(&g_res_pack,0,sizeof(g_res_pack));
  memset(g_res_handles,0,sizeof(g_res_handles));
#ifdef PIU_ORIGINAL
  memset(&g_ovr_overlapped,0,sizeof(g_ovr_overlapped));
  g_ovr_overlapped.hEvent = CreateEventA((LPSECURITY_ATTRIBUTES)0x0,0,1,(LPCSTR)0x0);
#else
  g_ovr_overlapped.Internal = 0;
  g_ovr_overlapped.InternalHigh = 0;
  g_ovr_overlapped.Offset = 0;
  g_ovr_overlapped.OffsetHigh = 0;
  g_ovr_overlapped.hEvent = (HANDLE)0x0;
  /* rebuild: the original created the read-completion event here
     (CreateEventA); VFS reads are synchronous */
#endif
  return;
}

/* 0x0041d6c0 */
void res_unload(int pack)
{
  if (g_res_pack.never_set_0 != 0) {
    memset(&g_res_pack,0,sizeof(g_res_pack));
  }
  return;
}

/* 0x0041d6e0 */
/* rebuild: ovr_fopen/ovr_fread/ovr_fclose read through the VFS (vfs.h), so
   packs, ExFile archives and .AUD files come from whatever is mounted. They
   keep the original contract: a HANDLE, (HANDLE)-1 on failure, reads at
   g_ovr_overlapped.Offset (set by ex_fread to seek) that advance it by the
   bytes read. The original opened the file with CreateFileA and read it
   with overlapped ReadFile calls, waiting up to 3 s on the OVERLAPPED event
   and retrying (logging "ovr_fread() : Timeout Error"). Its open flags
   0x40000001 (FILE_FLAG_OVERLAPPED | READONLY) made .AUD reads past the end
   of the file never return under Wine (mk5-loader's AUD_DEADLOCK_FIX). */
#ifdef PIU_ORIGINAL
HANDLE ovr_fopen(char *path)
{
  g_ovr_overlapped.Internal = 0;
  g_ovr_overlapped.InternalHigh = 0;
  g_ovr_overlapped.Offset = 0;
  g_ovr_overlapped.OffsetHigh = 0;
  return CreateFileA(path,0x80000000,0,(LPSECURITY_ATTRIBUTES)0x0,3,0x40000001,(HANDLE)0x0);
}

/* 0x0041d720 */
DWORD ovr_fread(void *buf,DWORD size,HANDLE file)
{
  DWORD total;
  int timeouts;
  char tries;
  DWORD got;

  total = 0;
  tries = 0;
  timeouts = 0;
  do {
    do {
      if (!ReadFile(file,buf,size,&got,&g_ovr_overlapped) && GetLastError() == 0x26) {
        return total;
      }
      switch (WaitForSingleObject(g_ovr_overlapped.hEvent,3000)) {
      case 0:
        total = total + g_ovr_overlapped.InternalHigh;
        g_ovr_overlapped.Offset = g_ovr_overlapped.Offset + total;
        break;
      case 0x102:
        log_printf_noop(&g_log_object,g_str_ovr_fread_____Timeout_Error___);
        g_file_read_timeout_count = g_file_read_timeout_count + 1;
        timeouts = timeouts + 1;
        break;
      }
    } while (total != size && timeouts < 4);
    if (tries++ >= 4) {
      break;
    }
  } while (total != size);
  return total;
}

/* 0x0041d7e0 */
void ovr_fclose(HANDLE file)
{
  CloseHandle(file);
  return;
}
#else
HANDLE ovr_fopen(char *path)
{
  VfsFile *file;

  g_ovr_overlapped.Internal = 0;
  g_ovr_overlapped.InternalHigh = 0;
  g_ovr_overlapped.Offset = 0;
  g_ovr_overlapped.OffsetHigh = 0;
  file = vfs_open(path,"rb");
  return file != NULL ? (HANDLE)file : (HANDLE)0xffffffff;
}

/* 0x0041d720 */
DWORD ovr_fread(void *buf,DWORD size,HANDLE file)
{
  size_t got;

  if (vfs_seek((VfsFile *)file,(vfs_off)g_ovr_overlapped.Offset,SEEK_SET) != 0) {
    return 0;
  }
  got = vfs_read(buf,1,size,(VfsFile *)file);
  g_ovr_overlapped.InternalHigh = (ULONG_PTR)got;
  g_ovr_overlapped.Offset = g_ovr_overlapped.Offset + (DWORD)got;
  return (DWORD)got;
}

/* 0x0041d7e0 */
void ovr_fclose(HANDLE file)
{
  vfs_close((VfsFile *)file);
  return;
}
#endif

/* 0x0041d7f0 */
int res_load(char *path)
{
  HANDLE file;
  int i;
  
  g_file_load_count = g_file_load_count + 1;
  file = ovr_fopen(path);
  if (file == (HANDLE)0xffffffff) {
    g_file_load_error_count = g_file_load_error_count + 1;
    log_printf_noop(&g_log_object,g_str_Res_load_Error____s__Resource_fi,path);
    return -1;
  }
  ovr_fread(&g_res_pack.header,0x18,file);
  ovr_fread(g_res_pack.entries,g_res_pack.header.entry_count * 0x2c,file);
  res_descramble_directory((byte *)g_res_pack.entries,g_res_pack.header.entry_count * 0x2c);
  if (g_res_pack.data == (byte *)0x0) {
    g_res_pack.data = g_scratch_buffer;
  }
  ovr_fread(g_res_pack.data,g_res_pack.header.data_size,file);
  ovr_fclose(file);
  if (g_res_pack.header.checksum != adler32_buffer(g_res_pack.data,g_res_pack.header.data_size)) {
    g_file_load_error_count = g_file_load_error_count + 1;
    log_printf_noop(&g_log_object,g_str_Res_load_Error____s__Check_sum_e,path);
    return -2;
  }
  for (i = 0; i < g_res_pack.header.entry_count; i++) {
    res_decrypt_entry(g_res_pack.data + g_res_pack.entries[i].offset,g_res_pack.entries[i].size,g_res_pack.entries[i].key);
    if (adler32_buffer(g_res_pack.data + g_res_pack.entries[i].offset,g_res_pack.entries[i].size) != g_res_pack.entries[i].checksum) {
      memset(g_res_pack.entries[i].name,0,16);   /* a failed entry loses its name, so res_fopen never finds it */
    }
  }
  return 1;
}

/* 0x0041d950 */
int res_fopen(char *name,int pack)
{
  int entry_offset;
  int name_diff;
  int handle;
  int i;
  ResPackEntry *pack_entry;
  
  i = 0;
  if (0 < g_res_pack.header.entry_count) {
    pack_entry = g_res_pack.entries;
    do {
      name_diff = strcmpi(pack_entry->name,name);
      if (name_diff == 0) {
        handle = res_alloc_handle();
        if (handle == -1) {
          return -1;
        }
        entry_offset = g_res_pack.entries[i].offset;
        g_res_handles[handle].size = g_res_pack.entries[i].size;
        g_res_handles[handle].data = g_res_pack.data + entry_offset;
        g_res_handles[handle].position = 0;
        return handle;
      }
      i = i + 1;
      pack_entry = pack_entry + 1;
    } while (i < g_res_pack.header.entry_count);
  }
  return -1;
}

/* 0x0041d9d0 */
int res_alloc_handle(void)
{
  int i;

  for (i = 0; i < 4; i++) {
    if (g_res_handles[i].in_use == 0) {
      g_res_handles[i].in_use = 1;
      return i;
    }
  }
  return -1;
}

/* 0x0041da00 */
void res_fclose(int handle)
{
  if (g_res_handles[handle].file != NULL) {
    fclose(g_res_handles[handle].file);
  }
  res_free_handle(handle);
  return;
}

/* 0x0041da30 */
void res_free_handle(int handle)
{
  memset(&g_res_handles[handle],0,sizeof(ResHandle));
  return;
}

/* 0x0041da60 */
/* Returns (in EAX) the number of characters stored in buf: the line length, or length+1 when the
   line ended at '\r' (stored as '\n'). Returns 0 at end of data; callers loop while the result is
   nonzero. */

int res_fgets(char *buf,int max,int handle)
{
  int pos;
  uchar *data;
  int i;
  uchar c;

  pos = g_res_handles[handle].position;
  data = g_res_handles[handle].data;
  for (i = 0; i < max; i++) {
    if (pos + i >= g_res_handles[handle].size) break;
    c = data[pos + i];
    if (c == '\0') break;
    if (c == '\r') {
      buf[i] = '\n';
      i++;
      buf[i] = '\0';
      g_res_handles[handle].position += i + 1;
      return i;
    }
    buf[i] = c;
  }
  buf[i] = '\0';
  g_res_handles[handle].position += i;
  return i;
}

/* 0x0041db00 */
int res_fread(void *buf,int size,int count,int handle)
{
  int pos;
  uchar *data;
  int i;

  pos = g_res_handles[handle].position;
  data = g_res_handles[handle].data;
  for (i = 0; i < size * count; i++) {
    if (pos + i >= g_res_handles[handle].size) break;
    ((uchar *)buf)[i] = data[pos + i];
  }
  g_res_handles[handle].position += i;
  return i / size + (i % size != 0);
}
