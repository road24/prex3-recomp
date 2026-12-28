/* Port-only file: there is no code in the original binary for it.
   The classes (LogObject, Han, MediaPlayer) are real C++ classes with virtual destructors; the compiler makes their vtables
   (0x004372f8, 0x00437304, 0x00437588), constructors and destructors. This file only supplies new/delete for the port build,
   which does not link libstdc++ (MediaPlayer is created with `new`). The matching build (tools/match) skips it. The link build (tools/link) still compiles it, an empty object under
   PIU_ORIGINAL: without it the linker writes a Rich header of another length and patch_pe_header.py refuses to copy the
   original's (observed 2026-12-27, cause not examined). */
#include "piu32.h"

#ifndef PIU_ORIGINAL
void *operator new(size_t n) { return malloc(n); }
void operator delete(void *p) { free(p); }
#endif
