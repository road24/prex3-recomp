/* win32_compat.h: the Win32, DirectX and MSVC CRT names the decompiled game
   code uses (rebuild), so it builds without windows.h on any platform.
   piu32.h includes it in place of windows.h, mmsystem.h, direct.h, io.h,
   dsound.h and the DirectShow headers.

   Only what the game code and piu32.h use is here, with the layouts of
   32-bit Windows (the static asserts in piu32.h check the game's own
   structures). The COM interfaces are reduced to what the rebuild calls:
   IDirectSoundBuffer has only the methods the game uses, and dsound.c fills
   its vtable (the platform mixer); the DirectShow interfaces are opaque. */
#ifndef WIN32_COMPAT_H
#define WIN32_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

/* ---- calling conventions ---- */
#if !defined(_WIN32)
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#endif
#define WINAPI __stdcall
#define CALLBACK __stdcall
#define STDMETHODCALLTYPE __stdcall
#ifdef _WIN32
/* GL/gl.h and GL/glu.h of MinGW expect these from windows.h */
#ifndef APIENTRY
#define APIENTRY __stdcall
#endif
#ifndef WINGDIAPI
#define WINGDIAPI __declspec(dllimport)
#endif
#endif

/* ---- basic types (32-bit Windows sizes) ---- */
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef int32_t BOOL;
typedef uint32_t UINT;
typedef int32_t INT;
typedef int16_t SHORT;
typedef uint16_t USHORT;
typedef char CHAR;
typedef uint16_t WCHAR;
typedef float FLOAT;
typedef int32_t HRESULT;
typedef intptr_t LONG_PTR;
typedef uintptr_t ULONG_PTR;
typedef uintptr_t UINT_PTR;
typedef intptr_t LRESULT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef DWORD *LPDWORD;
typedef double REFTIME;

typedef void *HANDLE;
typedef void *HWND;
typedef void *HDC;
typedef void *HGLRC;
typedef void *HINSTANCE;
typedef void *HMODULE;

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

typedef struct tagRECT {
  LONG left;
  LONG top;
  LONG right;
  LONG bottom;
} RECT, tagRECT;

typedef struct _OVERLAPPED {
  ULONG_PTR Internal;
  ULONG_PTR InternalHigh;
  DWORD Offset;
  DWORD OffsetHigh;
  HANDLE hEvent;
} OVERLAPPED, _OVERLAPPED;

/* g_pixel_format_template (the original's pixel format request; kept as data) */
typedef struct tagPIXELFORMATDESCRIPTOR {
  WORD nSize;
  WORD nVersion;
  DWORD dwFlags;
  BYTE iPixelType;
  BYTE cColorBits;
  BYTE cRedBits;
  BYTE cRedShift;
  BYTE cGreenBits;
  BYTE cGreenShift;
  BYTE cBlueBits;
  BYTE cBlueShift;
  BYTE cAlphaBits;
  BYTE cAlphaShift;
  BYTE cAccumBits;
  BYTE cAccumRedBits;
  BYTE cAccumGreenBits;
  BYTE cAccumBlueBits;
  BYTE cAccumAlphaBits;
  BYTE cDepthBits;
  BYTE cStencilBits;
  BYTE cAuxBuffers;
  BYTE iLayerType;
  BYTE bReserved;
  DWORD dwLayerMask;
  DWORD dwVisibleMask;
  DWORD dwDamageMask;
} PIXELFORMATDESCRIPTOR;

typedef struct tWAVEFORMATEX {
  WORD wFormatTag;
  WORD nChannels;
  DWORD nSamplesPerSec;
  DWORD nAvgBytesPerSec;
  WORD nBlockAlign;
  WORD wBitsPerSample;
  WORD cbSize;
} WAVEFORMATEX;

/* ---- DirectSound: what the game calls on its sound buffers ---- */
#define DSBPLAY_LOOPING 0x00000001

typedef struct IDirectSound IDirectSound;   /* opaque: the platform mixer replaces it */
typedef struct IDirectSoundBuffer IDirectSoundBuffer;
typedef struct IDirectSoundBufferVtbl {
  ULONG (STDMETHODCALLTYPE *Release)(IDirectSoundBuffer *self);
  HRESULT (STDMETHODCALLTYPE *Play)(IDirectSoundBuffer *self,DWORD reserved1,DWORD reserved2,
                                    DWORD flags);
  HRESULT (STDMETHODCALLTYPE *SetCurrentPosition)(IDirectSoundBuffer *self,DWORD position);
  HRESULT (STDMETHODCALLTYPE *Stop)(IDirectSoundBuffer *self);
} IDirectSoundBufferVtbl;
struct IDirectSoundBuffer {
  IDirectSoundBufferVtbl *lpVtbl;
};

/* ---- DirectShow: opaque (MediaPlayer members, unused by the rebuild) ---- */
typedef struct IGraphBuilder IGraphBuilder;
typedef struct IMediaControl IMediaControl;
typedef struct IMediaEvent IMediaEvent;

/* ---- MSVC C runtime names ---- */
#ifndef _WIN32
/* the game calls strcmpi, strlwr, chdir, getcwd, access and unlink by their old names (oldnames.lib): the place of
   their C runtime members in PIU32.EXE shows it (tools/link/README.md, "Library order") */
#define strcmpi strcasecmp
#define _strcmpi strcasecmp
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define _strdup strdup
/* our own name: newlib (Switch) declares strlwr itself */
#define strlwr piu_strlwr
static inline char *piu_strlwr(char *s)
{
  char *p;
  for (p = s; *p != '\0'; p++) {
    if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
  }
  return s;
}
#endif

#endif
