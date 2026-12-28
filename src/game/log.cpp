/* log.c: compiled-out logging object
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "debug_hooks.h"

/* placement new: g_log_object lives in the static data block */
inline void *operator new(size_t, void *where) { return where; }

/* 0x00403d70 */
void __cdecl static_init_log_object(void)
{
  static_init_construct_log_object();
  static_init_register_log_object_dtor();
  return;
}

/* 0x00403d80 */
void __cdecl static_init_construct_log_object(void)
{
  new (&g_log_object) LogObject;
  return;
}

/* 0x00403d90 */
void __cdecl static_init_register_log_object_dtor(void)
{
  atexit(static_dtor_log_object);
  return;
}

/* 0x00403da0 */
void __cdecl static_dtor_log_object(void)
{
  (&g_log_object)->~LogObject();
  return;
}

/* 0x00406120 (constructor), 0x00406130 (scalar deleting destructor: made by the compiler), 0x00406150 (destructor) */
LogObject::LogObject()
{
}

LogObject::~LogObject()
{
}

/* 0x00406160 */
#ifdef PIU_ORIGINAL
void __cdecl log_printf_noop(void *first,...)
{
  return;
}
#else
void __cdecl log_printf_noop(void *first,...)
{
  /* The original is a bare `ret`: its callers push either (&g_log_object, fmt, args...) or
     (fmt, args...) and the function ignores them. The rebuild can write the messages out
     (PIU_LOG), so it accepts both shapes. */
  va_list args;
  char *fmt;

  va_start(args,first);
  if (first == (void *)&g_log_object) {
    fmt = va_arg(args,char *);
  }
  else {
    fmt = (char *)first;
  }
  debug_log_vprintf(fmt,args);
  va_end(args);
  return;
}
#endif
