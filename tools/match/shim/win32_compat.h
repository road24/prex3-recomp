#include <stdint.h>
#include <stddef.h>
/* match harness: the original build saw the real Windows headers, not src/platform/win32_compat.h */
#include <windows.h>
#include <mmsystem.h>
#include <direct.h>
#include <io.h>
#include <GL/glu.h>
#include <dsound.h>
#include <control.h>
#include <strmif.h>
#include <GL/gl.h>

/* C11 names the generated header uses; VC6 has none of them. The static assert becomes a typedef with a negative
   array size when false, so layout checks stay active. */
#define UINTPTR_MAX 0xffffffffU
#define _Alignof(t) 4
#define MATCH_CAT2(a, b) a##b
#define MATCH_CAT(a, b) MATCH_CAT2(a, b)
#define _Static_assert(c, m) typedef char MATCH_CAT(match_sa_, __LINE__)[(c) ? 1 : -1]
