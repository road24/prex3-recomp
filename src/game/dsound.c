/* dsound.c: DirectSound and WAVE sound effects
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_InitDSound_____Cannot_set_cooper[44] = "InitDSound() : Cannot set cooperative level";  /* 0x00441310 string */
static char g_str_InitDSound_____Cannot_create_Dso[36] = "InitDSound() : Cannot create Dsound";  /* 0x0044133c string */
static IDirectSound *g_direct_sound;
/* used by other files too: declared in piu32.h */
IDirectSoundBuffer *g_wave_sound_buffers[35];  /* 0x00f3ee80 */
#ifdef PIU_ORIGINAL
/* The matching build: the original code, which is the DirectX SDK sample dsutil.c (DSLoadSoundBuffer,
   DSGetWaveResource with an fopen fallback added, DSFillSoundBuffer, DSParseWaveResource) plus the game's
   init/release. Byte-identical to PIU32.EXE with VC6 SP5 PP /O2. */

/* DSBUFFERDESC of the DirectX 7 SDK (0x24 bytes, with guid3DAlgorithm); VC6's own dsound.h has the 0x14-byte one. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
  LPWAVEFORMATEX lpwfxFormat;
  GUID guid3DAlgorithm;
} DSBUFFERDESC_DX7;

/* 0x0041b970 */
void release_direct_sound(void)
{
  int i;

  for (i = 0; i < 35; i++) {
    if (g_wave_sound_buffers[i] != NULL) {
      IDirectSoundBuffer_Release(g_wave_sound_buffers[i]);
      g_wave_sound_buffers[i] = NULL;
    }
  }
  if (g_direct_sound != NULL) {
    IDirectSound_Release(g_direct_sound);
    g_direct_sound = NULL;
  }
  return;
}
#else
#include "vfs.h"   /* rebuild: file access through the VFS */
#include "plat.h"
#include "wave_resources.h"

/* rebuild: the sound effects play through the platform mixer
   (plat_sound_*, SDL). The game still holds IDirectSoundBuffer pointers and
   calls Play/Stop/SetCurrentPosition/Release through lpVtbl in many places;
   each pointer is a SoundBuffer whose vtable forwards to the mixer. Only the
   methods the game calls are filled in. */
typedef struct {
  IDirectSoundBufferVtbl *lpVtbl;
  int sound;   /* plat_sound_create id */
} SoundBuffer;

static ULONG STDMETHODCALLTYPE sound_buffer_release(IDirectSoundBuffer *self)
{
  plat_sound_destroy(((SoundBuffer *)self)->sound);
  free(self);
  return 0;
}

static HRESULT STDMETHODCALLTYPE sound_buffer_play(IDirectSoundBuffer *self,DWORD reserved1,
                                                   DWORD reserved2,DWORD flags)
{
  (void)reserved1;
  (void)reserved2;
  plat_sound_play(((SoundBuffer *)self)->sound,(flags & DSBPLAY_LOOPING) != 0);
  return 0;
}

static HRESULT STDMETHODCALLTYPE sound_buffer_set_current_position(IDirectSoundBuffer *self,
                                                                   DWORD position)
{
  plat_sound_set_position(((SoundBuffer *)self)->sound,position);
  return 0;
}

static HRESULT STDMETHODCALLTYPE sound_buffer_stop(IDirectSoundBuffer *self)
{
  plat_sound_stop(((SoundBuffer *)self)->sound);
  return 0;
}

static IDirectSoundBufferVtbl g_sound_buffer_vtbl = {
  .Release = sound_buffer_release,
  .Play = sound_buffer_play,
  .SetCurrentPosition = sound_buffer_set_current_position,
  .Stop = sound_buffer_stop,
};

/* 0x0041b970 */
void release_direct_sound(void)
{
  IDirectSoundBuffer *buffer;
  IDirectSoundBuffer **slot;
  
  slot = g_wave_sound_buffers;
  do {
    buffer = *slot;
    if (buffer != (IDirectSoundBuffer *)0x0) {
      buffer->lpVtbl->Release(buffer);
      *slot = (IDirectSoundBuffer *)0x0;
    }
    slot = slot + 1;
  } while (slot < g_wave_sound_buffers + 35);   /* rebuild: was a 32-bit byte bound */
  /* rebuild: the original released the IDirectSound object here */
  plat_audio_shutdown();
  return;
}
#endif

/* 0x0041b9b0 */
int init_direct_sound(HWND hwnd)
{
#ifdef PIU_ORIGINAL
  if (DirectSoundCreate(NULL,&g_direct_sound,NULL) != DS_OK) {
    log_printf_noop(&g_log_object,g_str_InitDSound_____Cannot_create_Dso);
    return 0;
  }
  if (IDirectSound_SetCooperativeLevel(g_direct_sound,hwnd,DSSCL_NORMAL) != DS_OK) {
    log_printf_noop(&g_log_object,g_str_InitDSound_____Cannot_set_cooper);
    return 0;
  }
  memset(g_wave_sound_buffers,0,sizeof(g_wave_sound_buffers));
#else
  int remaining;
  IDirectSoundBuffer **slot;
  
  /* rebuild: the original created the IDirectSound object
     (DirectSoundCreate) and set its cooperative level for hwnd (DSSCL_NORMAL),
     logging each failure; the platform mixer replaces both. */
  (void)hwnd;
  g_direct_sound = (IDirectSound *)0x0;
  if (plat_audio_init() == 0) {
    log_printf_noop(&g_log_object,g_str_InitDSound_____Cannot_create_Dso);
    return 0;
  }
  slot = g_wave_sound_buffers;
  for (remaining = 0x23; remaining != 0; remaining = remaining + -1) {
    *slot = (IDirectSoundBuffer *)0x0;
    slot = slot + 1;
  }
#endif
  g_wave_sound_buffers[0] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x94);
  g_wave_sound_buffers[1] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x95);
  g_wave_sound_buffers[2] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9b);
  g_wave_sound_buffers[3] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9c);
  g_wave_sound_buffers[4] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9d);
  g_wave_sound_buffers[5] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9e);
  g_wave_sound_buffers[6] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9f);
  g_wave_sound_buffers[7] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa0);
  g_wave_sound_buffers[8] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa1);
  g_wave_sound_buffers[9] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa2);
  g_wave_sound_buffers[10] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa3);
  g_wave_sound_buffers[0xb] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa4);
  g_wave_sound_buffers[0xc] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa5);
  g_wave_sound_buffers[0xd] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa6);
  g_wave_sound_buffers[0xe] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa7);
  g_wave_sound_buffers[0xf] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x96);
  g_wave_sound_buffers[0x10] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x97);
  g_wave_sound_buffers[0x11] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x99);
  g_wave_sound_buffers[0x12] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x98);
  g_wave_sound_buffers[0x13] = create_sound_buffer_from_wave(g_direct_sound,(char *)0x9a);
  g_wave_sound_buffers[0x14] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xad);
  g_wave_sound_buffers[0x15] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xac);
  g_wave_sound_buffers[0x16] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xab);
  g_wave_sound_buffers[0x17] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb2);
  g_wave_sound_buffers[0x18] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xaf);
  g_wave_sound_buffers[0x19] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb0);
  g_wave_sound_buffers[0x1a] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb1);
  g_wave_sound_buffers[0x1b] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xae);
  g_wave_sound_buffers[0x1c] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb6);
  g_wave_sound_buffers[0x1d] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb4);
  g_wave_sound_buffers[0x1e] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb5);
  g_wave_sound_buffers[0x1f] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xb3);
  g_wave_sound_buffers[0x20] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa8);
  g_wave_sound_buffers[0x21] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xa9);
  g_wave_sound_buffers[0x22] = create_sound_buffer_from_wave(g_direct_sound,(char *)0xaa);
  return 1;
}

#ifdef PIU_ORIGINAL
/* 0x0041bd20 */
IDirectSoundBuffer * create_sound_buffer_from_wave(IDirectSound *direct_sound,char *name)
{
  IDirectSoundBuffer *buffer = NULL;
  DSBUFFERDESC_DX7 desc = {0};
  BYTE *data;

  /* the original pushes a sixth argument (0) that load_wave_resource_or_file does not read */
  if (((int (*)(HMODULE,char *,WAVEFORMATEX **,byte **,uint *,int))load_wave_resource_or_file)
        (NULL,name,&desc.lpwfxFormat,&data,(uint *)&desc.dwBufferBytes,0)) {
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLDEFAULT | DSBCAPS_GLOBALFOCUS | DSBCAPS_GETCURRENTPOSITION2;
    if (SUCCEEDED(IDirectSound_CreateSoundBuffer(direct_sound,(LPDSBUFFERDESC)&desc,&buffer,NULL))) {
      if (!fill_sound_buffer(buffer,data,desc.dwBufferBytes)) {
        IDirectSoundBuffer_Release(buffer);
        buffer = NULL;
      }
    }
    else {
      buffer = NULL;
    }
  }
  return buffer;
}

/* 0x0041bdd0 */
int load_wave_resource_or_file(HMODULE module,char *name,WAVEFORMATEX **format,byte **data,uint *size)
{
  HRSRC info;
  HGLOBAL res;
  void *riff;
  FILE *stream;
  long length;

  if (((info = FindResourceA(module,name,"WAVE")) != NULL) &&
      ((res = LoadResource(module,info)) != NULL) &&
      ((riff = LockResource(res)) != NULL) &&
      parse_wave_riff(riff,format,data,size)) {
    return 1;
  }
  stream = fopen(name,g_str_rb);
  if (stream == NULL) {
    return 0;
  }
  fseek(stream,0,SEEK_END);
  length = ftell(stream);
  fseek(stream,0,SEEK_SET);
  riff = malloc(length);
  fread(riff,1,length,stream);
  parse_wave_riff(riff,format,data,size);
  fclose(stream);
  return 1;
}

/* 0x0041be90 */
int fill_sound_buffer(IDirectSoundBuffer *sound_buffer,byte *data,uint size)
{
  if (sound_buffer && data && size) {
    LPVOID mem1,mem2;
    DWORD size1,size2;

    if (SUCCEEDED(IDirectSoundBuffer_Lock(sound_buffer,0,size,&mem1,&size1,&mem2,&size2,0))) {
      CopyMemory(mem1,data,size1);
      if (0 != size2) {
        CopyMemory(mem2,data + size1,size2);
      }
      IDirectSoundBuffer_Unlock(sound_buffer,mem1,size1,mem2,size2);
      return 1;
    }
  }
  return 0;
}

/* 0x0041bf50 */
int parse_wave_riff(void *riff,WAVEFORMATEX **format,byte **data,uint *size)
{
  DWORD *pdw;
  DWORD *pdwEnd;
  DWORD dwRiff;
  DWORD dwType;
  DWORD dwLength;

  if (format) {
    *format = 0;
  }
  if (data) {
    *data = 0;
  }
  if (size) {
    *size = 0;
  }
  pdw = (DWORD *)riff;
  dwRiff = *pdw++;
  dwLength = *pdw++;
  dwType = *pdw++;
  if (dwRiff != mmioFOURCC('R','I','F','F')) {
    goto exit;
  }
  if (dwType != mmioFOURCC('W','A','V','E')) {
    goto exit;
  }
  pdwEnd = (DWORD *)((BYTE *)pdw + dwLength - 4);
  while (pdw < pdwEnd) {
    dwType = *pdw++;
    dwLength = *pdw++;
    switch (dwType) {
    case mmioFOURCC('f','m','t',' '):
      if (format && !*format) {
        if (dwLength < sizeof(WAVEFORMAT)) {
          goto exit;
        }
        *format = (WAVEFORMATEX *)pdw;
        if ((!data || *data) && (!size || *size)) {
          return 1;
        }
      }
      break;
    case mmioFOURCC('d','a','t','a'):
      if ((data && !*data) || (size && !*size)) {
        if (data) {
          *data = (byte *)pdw;
        }
        if (size) {
          *size = dwLength;
        }
        if (!format || *format) {
          return 1;
        }
      }
      break;
    }
    pdw = (DWORD *)((BYTE *)pdw + ((dwLength + 1) & ~1));
  }
exit:
  return 0;
}
#else
/* 0x0041bd20 */
/* rebuild: the wave's PCM goes to the platform mixer. The original filled a
   DSBUFFERDESC (flags 0x180e2: static, volume/pan/frequency control, global
   focus, GetCurrentPosition2) with the wave's format and size, created the
   buffer with CreateSoundBuffer and copied the data with fill_sound_buffer. */
IDirectSoundBuffer * create_sound_buffer_from_wave(IDirectSound *direct_sound,char *name)
{
  WAVEFORMATEX *format;
  byte *data;
  uint size;
  SoundBuffer *buffer;
  int sound;

  (void)direct_sound;
  if (load_wave_resource_or_file((HMODULE)0x0,name,&format,&data,&size) == 0) {
    return (IDirectSoundBuffer *)0x0;
  }
  sound = plat_sound_create(format->wFormatTag,format->nChannels,(int)format->nSamplesPerSec,
                            format->wBitsPerSample,data,size);
  if (sound == 0) {
    return (IDirectSoundBuffer *)0x0;
  }
  buffer = malloc(sizeof(SoundBuffer));
  if (buffer == NULL) {
    plat_sound_destroy(sound);
    return (IDirectSoundBuffer *)0x0;
  }
  buffer->lpVtbl = &g_sound_buffer_vtbl;
  buffer->sound = sound;
  return (IDirectSoundBuffer *)buffer;
}

/* 0x0041bdd0 */
int load_wave_resource_or_file(HMODULE module,char *name,WAVEFORMATEX **format,byte **data,uint *size)
{
  int *riff;
  int i;
  void *stream;
  uint length;
  
  /* rebuild: the sound effects are compiled in (g_wave_resources,
     tools/gen_waves.py); the original found the "WAVE" resource name (an id,
     MAKEINTRESOURCE) in the EXE with FindResourceA/LoadResource/LockResource */
  for (i = 0; g_wave_resources[i].id != 0; i++) {
    if (g_wave_resources[i].id == (uint)(uintptr_t)name) {
      riff = (int *)g_wave_resources[i].data;
      if (parse_wave_riff(riff,format,data,size) != 0) {
        return 1;
      }
      break;
    }
  }
  if ((uintptr_t)name <= 0xffff) {
    return 0;   /* rebuild: an id is not a file name; the original passed it to fopen */
  }
  stream = vfs_open(name,g_str_rb);
  if (stream != (void *)0x0) {
    vfs_seek(stream,0,2);
    length = (long)vfs_tell(stream);
    vfs_seek(stream,0,0);
    riff = malloc(length);
    vfs_read(riff,1,length,stream);
    parse_wave_riff(riff,format,data,size);
    vfs_close(stream);
    return 1;
  }
  return 0;
}

/* 0x0041be90 fill_sound_buffer: rebuild: not needed, plat_sound_create copies
   the data. The original locked the DirectSound buffer, copied the PCM into
   its one or two regions and unlocked it. */

/* 0x0041bf50 */
int parse_wave_riff(void *riff,WAVEFORMATEX **format,byte **data,uint *size)
{
  int *riff_end;
  uint chunk_length;
  int *chunk_data;
  int *chunk;
  uintptr_t other_found;   /* a size or the format pointer, tested for 0 */
  int *riff_words = (int *)riff;   /* the RIFF file as 32-bit words */
  
  if (format != NULL) {
    *format = NULL;
  }
  if (data != NULL) {
    *data = NULL;
  }
  if (size != (uint *)0x0) {
    *size = 0;
  }
  chunk = riff_words + 3;
  if ((*riff_words == 0x46464952) && (riff_words[2] == 0x45564157)) {
    riff_end = (int *)(riff_words[1] + -4 + (intptr_t)chunk);
    while (chunk < riff_end) {
      chunk_length = chunk[1];
      chunk_data = chunk + 2;
      if (*chunk == 0x20746d66) {
        if ((format != NULL) && (*format == NULL)) {
          if (chunk_length < 0xe) {
            return 0;
          }
          *format = (WAVEFORMATEX *)chunk_data;
          if ((data == NULL) || (*data != NULL)) {
            if (size == (uint *)0x0) {
              return 1;
            }
            other_found = *size;
            goto check_other_found;
          }
        }
      }
      else if ((*chunk == 0x61746164) &&
              (((data != NULL && (*data == NULL)) || ((size != (uint *)0x0 && (*size == 0)))))) {
        if (data != NULL) {
          *data = (byte *)chunk_data;
        }
        if (size != (uint *)0x0) {
          *size = chunk_length;
        }
        if (format == NULL) {
          return 1;
        }
        other_found = (uintptr_t)*format;
check_other_found:
        if (other_found != 0) {
          return 1;
        }
      }
      chunk = (int *)((intptr_t)chunk_data + (chunk_length + 1 & 0xfffffffe));
    }
  }
  return 0;
}
#endif
