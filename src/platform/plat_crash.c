/* plat_crash.c: crash report for the rebuild's PIU_LOG (plat.h). On Windows
   an unhandled-exception filter logs the faulting address and the return
   addresses on the EBP frame chain (map them with addr2line -e
   build/piu32.exe). Elsewhere it does nothing yet. */
#include "plat.h"

#ifdef _WIN32
#include <windows.h>

static void (*g_crash_log)(const char *fmt,...);

static LONG WINAPI crash_filter(EXCEPTION_POINTERS *info)
{
  CONTEXT *ctx = info->ContextRecord;
  DWORD *frame = (DWORD *)ctx->Ebp;
  int depth;

  g_crash_log("CRASH code %08lx at %08lx (access %08lx), esp %08lx\n",
              info->ExceptionRecord->ExceptionCode,(unsigned long)ctx->Eip,
              (unsigned long)info->ExceptionRecord->ExceptionInformation[1],
              (unsigned long)ctx->Esp);
  g_crash_log("  [esp] %08lx\n",(unsigned long)*(DWORD *)ctx->Esp);
  for (depth = 0; depth < 32 && frame != NULL; depth++) {
    if (IsBadReadPtr(frame,8)) {
      break;
    }
    g_crash_log("  from %08lx\n",(unsigned long)frame[1]);
    frame = (DWORD *)frame[0];
  }
  return EXCEPTION_CONTINUE_SEARCH;
}

void plat_install_crash_report(void (*log)(const char *fmt,...))
{
  g_crash_log = log;
  SetUnhandledExceptionFilter(crash_filter);
}

#else

void plat_install_crash_report(void (*log)(const char *fmt,...))
{
  (void)log;
}

#endif
