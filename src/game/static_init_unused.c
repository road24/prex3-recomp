/* static_init_unused.c: the C++ dynamic initializers of PIU32.EXE that the port does not need (crt_init.c), as the
   original code: 23 pairs that store 30 or 4096.0f in a per-file copy of a header global nothing reads, and the `jmp`
   entries of the two array initializers (static_init_anim_textures_500, static_init_materials_500).
   Only built with PIU_ORIGINAL (tools/match, tools/link); the port has no use for them.
   In the original these are compiler-made functions ($E1/$E2) of a C++ definition such as `int x = inline_function();`:
   VC6 /O2 gives exactly `$E2: jmp $E1` and `$E1: mov dword ptr [x],30; ret` for that. They are written here as plain
   functions because their place in the code (between ordinary functions of eleven source files) and the order of their
   entries in the CRT table do not follow from the repository's modules; tools/link places each at its address. */
#include "piu32.h"

#ifdef PIU_ORIGINAL
#include "static_init_unused.h"

#define X(fn,var) \
  extern int g_unused_int30_##var; \
  void __cdecl static_init_unused_int30_##fn(void) { g_unused_int30_##var = 30; } \
  void __cdecl thunk_static_init_unused_int30_##fn(void) { static_init_unused_int30_##fn(); }
STATIC_INIT_UNUSED_INT30(X)
#undef X

#define X(fn,var) \
  extern float g_unused_f4096_##var; \
  void __cdecl static_init_unused_f4096_##fn(void) { g_unused_f4096_##var = 4096.0f; } \
  void __cdecl thunk_static_init_unused_f4096_##fn(void) { static_init_unused_f4096_##fn(); }
STATIC_INIT_UNUSED_F4096(X)
#undef X

/* 0x00401040 and 0x004014b0: the CRT table entries of the two array initializers */
void __cdecl thunk_static_init_anim_textures_500(void) { static_init_anim_textures_500(); }
void __cdecl thunk_static_init_materials_500(void) { static_init_materials_500(); }
#endif
