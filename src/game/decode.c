/* decode.c: lockchip decryption of files
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_Decode_File_Error____s__Cannot_L[38] = "Decode_File Error : %s (Cannot Load)\n";  /* 0x00442404 string */
static byte g_decode_key_stream[1024];
static byte g_decode_key_block[1024];

/* 0x0041d1f0 */
byte inv_bits(byte value)
{
  byte result = 0;
  byte mask = 0x80;
  byte bit = 1;
  int i;

  for (i = 8; i != 0; i--) {
    if ((value & mask) != 0) {
      result |= bit;
    }
    mask >>= 1;
    bit <<= 1;
  }
  return result;
}

/* 0x0041d220 */
int lockchip_decrypt_buffer(int file_offset,byte *data,int size)
{
  int i;
  
  i = 0;
  do {
    lockchip_dec_chunk(0x10,g_decode_key_block + i,g_decode_key_stream + i);
    i = i + 0x10;
  } while (i < 0x400);
  /* rebuild: the key stream index is the byte's position in the file, mod
     0x400; the original computed it as (data + file_offset - data0) & 0x3ff */
  for (i = 0; i < size; i++) {
    data[i] = inv_bits(data[i]);
    data[i] ^= g_decode_key_stream[(file_offset + i) & 0x3ff];
  }
  return 1;
}

/* 0x0041d290 */
int decode_file(char *path,byte *dest)
{
  char *log_path;
  byte *data;
  HANDLE file;
  DWORD size;
  int32_t file_offset;
  
  log_path = path;
  g_file_load_count = g_file_load_count + 1;
  file = ovr_fopen(path);
  if (file == (HANDLE)0xffffffff) {
    log_printf_noop(&g_log_object,g_str_Decode_File_Error____s__Cannot_L,log_path);
    g_file_load_error_count = g_file_load_error_count + 1;
    return 0;
  }
  ovr_fread(&file_offset,4,file);   /* rebuild: the original read it into the path argument */
  ovr_fread(g_decode_key_block,0x400,file);
  data = dest;
  size = ovr_fread(dest,PIU_WORK_BUFFER_SIZE,file);
  ovr_fclose(file);
  lockchip_decrypt_buffer(file_offset,data,size);
  return size;
}
