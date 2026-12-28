/* version.c: build number and version string
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* 0x0041aa90 */
int __cdecl get_build_number(void)
{
  return 0x7d3;
}

/* 0x0041aaa0 */
char * __cdecl get_version_string(void)
{
  return g_str_X3_1_MK5;
}
