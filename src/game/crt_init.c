/* crt_init.c: the C++ dynamic initializers the original CRT ran from its
   _initterm table (0x0043a004-0x0043a068, see FINDINGS.md) before WinMain.
   Only three do real work; the 23 static_init_unused_* setters write globals
   nothing reads and the port leaves them out (the PIU_ORIGINAL build has them:
   static_init_unused.c). They run here as constructors, in table order. Not
   decompiled code. */
#include "piu32.h"

#ifdef PIU_ORIGINAL
/* VC6 build (tools/match, tools/link): no function here. The 26 initializers are entered in the CRT's own table
   (section .CRT$XCU, between libc.lib's __xc_a and __xc_z), which _cinit walks with _initterm before WinMain, in the
   order of the original's table at 0x0043a004. There the compiler made the entries, one group per C++ source file; here
   the table is written out because the modules are not the original's source files (static_init_unused.c). */
void __cdecl thunk_static_init_anim_textures_500(void);
void __cdecl thunk_static_init_materials_500(void);
void __cdecl thunk_static_init_unused_f4096_00401030(void);
void __cdecl thunk_static_init_unused_f4096_00401320(void);
void __cdecl thunk_static_init_unused_f4096_00401950(void);
void __cdecl thunk_static_init_unused_f4096_00402010(void);
void __cdecl thunk_static_init_unused_f4096_00403230(void);
void __cdecl thunk_static_init_unused_f4096_004034e0(void);
void __cdecl thunk_static_init_unused_f4096_00404b60(void);
void __cdecl thunk_static_init_unused_f4096_004093b0(void);
void __cdecl thunk_static_init_unused_f4096_00409f90(void);
void __cdecl thunk_static_init_unused_f4096_00413b50(void);
void __cdecl thunk_static_init_unused_f4096_004174a0(void);
void __cdecl thunk_static_init_unused_int30_00401010(void);
void __cdecl thunk_static_init_unused_int30_00401300(void);
void __cdecl thunk_static_init_unused_int30_00401930(void);
void __cdecl thunk_static_init_unused_int30_00401ec0(void);
void __cdecl thunk_static_init_unused_int30_00402480(void);
void __cdecl thunk_static_init_unused_int30_00403210(void);
void __cdecl thunk_static_init_unused_int30_004034c0(void);
void __cdecl thunk_static_init_unused_int30_00404b40(void);
void __cdecl thunk_static_init_unused_int30_00409390(void);
void __cdecl thunk_static_init_unused_int30_00409f70(void);
void __cdecl thunk_static_init_unused_int30_00413b30(void);
void __cdecl thunk_static_init_unused_int30_00417480(void);
#pragma data_seg(".CRT$XCU")
static void (__cdecl *g_static_initializers[26])(void) = {
  thunk_static_init_unused_int30_00401010,   /*  1: 0x00401000 */
  thunk_static_init_unused_f4096_00401030,   /*  2: 0x00401020 */
  thunk_static_init_unused_int30_00401300,   /*  3: 0x004012f0 */
  thunk_static_init_unused_f4096_00401320,   /*  4: 0x00401310 */
  thunk_static_init_anim_textures_500,   /*  5: 0x00401040 */
  thunk_static_init_unused_int30_00401930,   /*  6: 0x00401920 */
  thunk_static_init_unused_f4096_00401950,   /*  7: 0x00401940 */
  thunk_static_init_materials_500,   /*  8: 0x004014b0 */
  thunk_static_init_unused_int30_00401ec0,   /*  9: 0x00401eb0 */
  thunk_static_init_unused_int30_00402480,   /* 10: 0x00402470 */
  thunk_static_init_unused_f4096_00402010,   /* 11: 0x00402000 */
  thunk_static_init_unused_int30_00403210,   /* 12: 0x00403200 */
  thunk_static_init_unused_f4096_00403230,   /* 13: 0x00403220 */
  thunk_static_init_unused_int30_004034c0,   /* 14: 0x004034b0 */
  thunk_static_init_unused_f4096_004034e0,   /* 15: 0x004034d0 */
  thunk_static_init_unused_int30_00404b40,   /* 16: 0x00404b30 */
  thunk_static_init_unused_f4096_00404b60,   /* 17: 0x00404b50 */
  static_init_log_object,   /* 18: 0x00403d70 */
  thunk_static_init_unused_int30_00409390,   /* 19: 0x00409380 */
  thunk_static_init_unused_f4096_004093b0,   /* 20: 0x004093a0 */
  thunk_static_init_unused_int30_00409f70,   /* 21: 0x00409f60 */
  thunk_static_init_unused_f4096_00409f90,   /* 22: 0x00409f80 */
  thunk_static_init_unused_int30_00413b30,   /* 23: 0x00413b20 */
  thunk_static_init_unused_f4096_00413b50,   /* 24: 0x00413b40 */
  thunk_static_init_unused_int30_00417480,   /* 25: 0x00417470 */
  thunk_static_init_unused_f4096_004174a0,   /* 26: 0x00417490 */
};
#pragma data_seg()
#else
__attribute__((constructor))
static void run_static_initializers(void)
{
  static_init_anim_textures_500();
  static_init_materials_500();
  static_init_log_object();
}
#endif
