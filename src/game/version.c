/* version.c: build number and version string
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_X3_1_MK5[9] = "X3.1.MK5";  /* 0x00441300 string */

/* 0x0041aa90 */
int get_build_number(void)
{
  return 0x7d3;
}

/* 0x0041aaa0 */
char * get_version_string(void)
{
  return g_str_X3_1_MK5;
}
