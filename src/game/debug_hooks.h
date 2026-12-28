/* debug_hooks.h: development aids for the rebuild, see debug_hooks.c */
#ifndef DEBUG_HOOKS_H
#define DEBUG_HOOKS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdarg.h>

int debug_autocapture_due(void);
void debug_log_vprintf(const char *fmt,va_list args);
void debug_log_printf(const char *fmt,...);
void debug_audio_trace_frame(void);
void debug_judge_record(int judgment,int timer_units,float bpm);
void debug_calibrate_frame(void);

#ifdef __cplusplus
}
#endif

#endif
