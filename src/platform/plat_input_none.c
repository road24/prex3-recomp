/* plat_input_none.c: no controller mapping (desktop builds play with the
   keyboard, plat_sdl.c and io_emu_key). */
#include "plat.h"

void plat_input_event(const void *event,int player)
{
  (void)event;
  (void)player;
}

void plat_input_set_context(int context)
{
  (void)context;
}

void plat_input_sync(plat_event_handler handler)
{
  (void)handler;
}
