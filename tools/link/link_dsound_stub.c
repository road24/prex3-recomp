/* link_dsound_stub.c (tools/link, link flavor only; used ONLY while src/game/dsound.c does not compile with VC6).
   No sound: init_direct_sound reports success and creates nothing. Code that plays a sound buffer will find NULL. */
#include "piu32.h"

void __cdecl release_direct_sound(void)
{
}

int __cdecl init_direct_sound(HWND hwnd)
{
  return 1;
}
