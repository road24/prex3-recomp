/* plat_gl_desktop.c: graphics hooks of the desktop builds (plat.h). The GL
   functions come from the system's libGL/opengl32 and the game draws in the
   whole drawable area (unchanged so far; 4:3 presentation on desktop screens
   is out of the current scope). */
#include "plat.h"

void plat_gl_init(int *width,int *height)
{
  (void)width;
  (void)height;
}
