/* link_crt_init.c (tools/link, link flavor only; used when src/game/crt_init.c does not compile with VC6).
   The original ran its C++ dynamic initializers from the CRT's _initterm table (0x0043a004-0x0043a068). The three that do
   real work are registered here in the same table (.CRT$XCU), in the original order; the 23 static_init_unused_* setters
   write globals nothing reads (src/game/crt_init.c) and are left out. */
#include "piu32.h"

static void __cdecl link_run_static_initializers(void)
{
  static_init_anim_textures_500();
  static_init_materials_500();
  static_init_log_object();
}

#pragma data_seg(".CRT$XCU")
static void (__cdecl *link_static_init_entry)(void) = link_run_static_initializers;
#pragma data_seg()
