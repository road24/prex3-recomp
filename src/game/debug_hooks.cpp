/* debug_hooks.c: development aids for the rebuild; not part of the original.

   PIU_LOG=<file>       write the game's log messages (log_printf_noop, empty in
                        the original) to file, flushed per message.
                        Also logs the address and EBP call chain of a crash.
   PIU_AUTOCAPTURE=<n>  save a screenshot every n frames through the game's
                        own F9 path (save_screenshot_tga, .\cap\pr_NNN.TGA;
                        the cap directory must exist). For checking the
                        rebuild where keys cannot be sent to the window.
   PIU_AUDIO_TRACE=1    during each stage, compare every frame how far the
                        music position and the game's media tick moved with
                        how far a high-precision clock (plat_perf_counter) moved, and log the
                        differences as histograms when the stage ends
                        (debug_audio_trace_frame). Uses only the game's own
                        media_get_current_position, so the same code measures
                        any music backend.
   PIU_AUDIO_OFFSET_MS=<ms>  audio offset (plat_music_set_offset_ms); without
                        it the value saved in audio_offset.cfg is used, and
                        without that the platform default.
   (Options come from plat_getenv: the environment or /dev/.env. eeprom.bin
   is on /save; captures, autotest.result, calibration.log and
   audio_offset.cfg on /dev. PIU_LOG and PIU_SCRIPT are VFS paths, or native
   paths on desktop builds.)
   PIU_CALIBRATE=1      calibrate that offset by playing: every step judged
                        perfect, great, good or bad in a stage played by a
                        person records how early (+) or late (-) it was, in
                        ms. At the end of the stage the statistics go to the
                        log and to calibration.log, and the offset for the
                        next stage becomes the old one plus the median timing
                        (saved in audio_offset.cfg). PIU_CALIBRATE=2 also
                        records autoplay, whose steps are exact: a check of
                        the recorder itself (median 0). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "piu32.h"
#include "debug_hooks.h"
#include "plat.h"
#include "vfs.h"

int debug_autocapture_due(void)
{
  static int interval = -1;
  static int frames;
  const char *value;

  if (interval < 0) {
    value = plat_getenv("PIU_AUTOCAPTURE");
    interval = (value != NULL) ? atoi(value) : 0;
  }
  if (interval <= 0) {
    return 0;
  }
  frames = frames + 1;
  if (frames < interval) {
    return 0;
  }
  frames = 0;
  return 1;
}

void debug_log_vprintf(const char *fmt,va_list args)
{
  static VfsFile *vfs_out;
  static FILE *out;
  static int opened;
  const char *path;
  char line[4096];

  if (!opened && vfs_is_mounted("dev")) {
    opened = 1;
    path = plat_getenv("PIU_LOG");
    if (path != NULL) {
      /* a VFS path (/dev/piu.log); on desktop builds also a native path */
      vfs_out = vfs_open(path,"w");
      if (vfs_out == NULL) out = fopen(path,"w");
    }
  }
  if (vfs_out != NULL) {
    vsnprintf(line,sizeof(line),fmt,args);
    vfs_write(line,1,strlen(line),vfs_out);
    vfs_flush(vfs_out);
  }
  else if (out != NULL) {
    vfprintf(out,fmt,args);
    fflush(out);
  }
}

void debug_log_printf(const char *fmt,...)
{
  va_list args;

  va_start(args,fmt);
  debug_log_vprintf(fmt,args);
  va_end(args);
}

/* Crash report for PIU_LOG (plat_crash.c) */
__attribute__((constructor))
static void debug_install_crash_filter(void)
{
  if (plat_getenv("PIU_LOG") != NULL) {
    plat_install_crash_report(debug_log_printf);
  }
}

/* ---- PIU_AUDIO_TRACE ---- */

#define TRACE_BINS 200   /* bin i = difference of i - 100 ms; the ends hold everything beyond */

static void trace_bin(long *hist,double ms)
{
  long i = (long)(ms < 0 ? ms - 0.5 : ms + 0.5) + 100;

  hist[i < 0 ? 0 : i >= TRACE_BINS ? TRACE_BINS - 1 : i]++;
}

static void trace_dump(const char *name,const long *hist,long frames)
{
  char line[2048];
  int i, n = 0;

  n += snprintf(line + n,sizeof(line) - n,"AUDIOTRACE %s (ms: frames):",name);
  for (i = 0; i < TRACE_BINS && n < (int)sizeof(line) - 32; i++) {
    if (hist[i] != 0) {
      n += snprintf(line + n,sizeof(line) - n," %s%d:%ld",i == 0 ? "<=" : i == TRACE_BINS - 1 ? ">=" : "",
                    i - 100,hist[i]);
    }
  }
  debug_log_printf("%s (of %ld)\n",line,frames);
}

void debug_audio_trace_frame(void)
{
  static int enabled = -1;
  static int active;
  static long hist_pos[TRACE_BINS], hist_tick[TRACE_BINS];
  static long frames, stalls;
  static double freq, prev_t, prev_pos, off0, off_min, off_max, worst_jump;
  static int prev_tick;
  double t, pos, d_wall, d_pos, off;
  int tick;

  if (enabled < 0) {
    const char *value = plat_getenv("PIU_AUDIO_TRACE");
    enabled = value != NULL && atoi(value) != 0;
    freq = (double)plat_perf_frequency();
  }
  if (!enabled) {
    return;
  }
  if (g_scene_state == 0xf && g_media_player != NULL && (g_media_player)->media_is_playing() == 1) {
    t = (double)plat_perf_counter() * 1000.0 / freq;
    pos = (g_media_player)->media_get_current_position() * 1000.0;
    tick = get_media_tick();
    if (!active) {
      active = 1;
      frames = stalls = 0;
      memset(hist_pos,0,sizeof(hist_pos));
      memset(hist_tick,0,sizeof(hist_tick));
      off0 = pos - t;
      off_min = off_max = worst_jump = 0;
    }
    else {
      d_wall = t - prev_t;
      d_pos = pos - prev_pos;
      trace_bin(hist_pos,d_pos - d_wall);
      trace_bin(hist_tick,(tick - prev_tick) * 1000.0 / 240.0 - d_wall);
      if (d_pos == 0) stalls++;
      if (fabs(d_pos - d_wall) > fabs(worst_jump)) worst_jump = d_pos - d_wall;
      off = (pos - t) - off0;
      if (off < off_min) off_min = off;
      if (off > off_max) off_max = off;
      frames++;
    }
    prev_t = t;
    prev_pos = pos;
    prev_tick = tick;
  }
  else if (active) {
    active = 0;
    debug_log_printf("AUDIOTRACE stage end: %ld frames, position unchanged in %ld, worst frame %+.1f ms, "
                     "drift of position - clock %+.1f..%+.1f ms\n",frames,stalls,worst_jump,off_min,off_max);
    trace_dump("position step - clock step",hist_pos,frames);
    trace_dump("media tick step - clock step",hist_tick,frames);
  }
}

/* ---- PIU_CALIBRATE ---- */

#define CAL_MAX 4096
#define OFFSET_FILE "/dev/audio_offset.cfg"

static int g_cal_enabled = -1;
static int g_cal_count;
static float g_cal_ms[CAL_MAX];
static int g_cal_judgments[5];

static void calibrate_init(void)
{
  const char *value;
  char *text;
  const char *source = "platform default";

  if (g_cal_enabled >= 0) {
    return;
  }
  value = plat_getenv("PIU_CALIBRATE");
  g_cal_enabled = value != NULL ? atoi(value) : 0;   /* 2: also autoplay (checks the recorder) */
  value = plat_getenv("PIU_AUDIO_OFFSET_MS");
  if (value != NULL) {
    plat_music_set_offset_ms(atof(value));
    source = "PIU_AUDIO_OFFSET_MS";
  }
  else if ((text = vfs_load(OFFSET_FILE,NULL)) != NULL) {
    plat_music_set_offset_ms(atof(text));
    source = OFFSET_FILE;
    free(text);
  }
  debug_log_printf("AUDIO offset %+.1f ms (%s)%s\n",plat_music_offset_ms(),source,
                   g_cal_enabled ? ", calibrating" : "");
}

/* judge_player_steps: a step judged 1 perfect .. 4 bad. timer_units is the
   row timer (1 unit = 1000 / bpm ms; positive = the note was still above the
   line, so the step was early). */
void debug_judge_record(int judgment,int timer_units,float bpm)
{
  calibrate_init();
  if (!g_cal_enabled || (g_autoplay != 0 && g_cal_enabled != 2) || (g_game_flags & 0x100000) != 0 ||
      bpm <= 0) {
    return;
  }
  if (judgment >= 1 && judgment <= 4) g_cal_judgments[judgment]++;
  if (g_cal_count < CAL_MAX) {
    g_cal_ms[g_cal_count++] = (float)timer_units * 1000.0f / bpm;
  }
}

static int compare_float(const void *a,const void *b)
{
  float x = *(const float *)a, y = *(const float *)b;
  return (x > y) - (x < y);
}

static void calibrate_report(void)
{
  PlayerState *p = &g_players[(g_game_flags & 1) ? 0 : 1];
  long hist[50];
  char line[1024];
  int i, n, total;
  double sum = 0, median, offset, next;
  VfsFile *f;

  total = p->perfect + p->great + p->good + p->bad + p->miss;
  if (g_cal_count < 20 || total == 0) {
    debug_log_printf("CALIBRATE stage skipped: %d recorded steps\n",g_cal_count);
    return;
  }
  qsort(g_cal_ms,(size_t)g_cal_count,sizeof(float),compare_float);
  median = g_cal_count % 2 ? g_cal_ms[g_cal_count / 2]
                           : (g_cal_ms[g_cal_count / 2 - 1] + g_cal_ms[g_cal_count / 2]) / 2;
  for (i = 0; i < g_cal_count; i++) sum += g_cal_ms[i];
  memset(hist,0,sizeof(hist));
  for (i = 0; i < g_cal_count; i++) {
    n = (int)floor(g_cal_ms[i] / 10.0) + 25;
    hist[n < 0 ? 0 : n > 49 ? 49 : n]++;
  }
  offset = plat_music_offset_ms();
  next = offset + median;
  for (i = 0; i < 2; i++) {
    f = i == 0 ? NULL : vfs_open("/dev/calibration.log","a");
    if (i == 1 && f == NULL) break;
#define CAL_OUT(...) do { if (f) vfs_printf(f,__VA_ARGS__); else debug_log_printf(__VA_ARGS__); } while (0)
    CAL_OUT("CALIBRATE stage: song %d, offset used %+.1f ms\n",g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode])].song_number,offset);
    CAL_OUT("CALIBRATE judgments: perfect %d (%.1f%%) great %d (%.1f%%) good %d bad %d miss %d\n",
            p->perfect,100.0 * p->perfect / total,p->great,100.0 * p->great / total,
            p->good,p->bad,p->miss);
    CAL_OUT("CALIBRATE timing of %d judged steps (+ early, - late): median %+.1f ms, mean %+.1f ms, "
            "range %+.1f..%+.1f ms\n",g_cal_count,median,sum / g_cal_count,g_cal_ms[0],
            g_cal_ms[g_cal_count - 1]);
    n = snprintf(line,sizeof(line),"CALIBRATE histogram (10 ms bins, from ms: steps):");
    for (int b = 0; b < 50 && n < (int)sizeof(line) - 24; b++) {
      if (hist[b]) n += snprintf(line + n,sizeof(line) - n," %s%d:%ld",b == 0 ? "<=" : b == 49 ? ">=" : "",
                                 (b - 25) * 10,hist[b]);
    }
    CAL_OUT("%s\n",line);
    if (100.0 * p->perfect / total > 90.0 && 100.0 * p->great / total < 5.0) {
      CAL_OUT("CALIBRATE result: perfect > 90%% and great < 5%%: offset %+.1f ms is calibrated\n",offset);
    }
    else {
      CAL_OUT("CALIBRATE next offset: %+.1f ms (saved in " OFFSET_FILE ")\n",next);
    }
#undef CAL_OUT
    if (f) vfs_close(f);
  }
  if (!(100.0 * p->perfect / total > 90.0 && 100.0 * p->great / total < 5.0)) {
    plat_music_set_offset_ms(next);
    if ((f = vfs_open(OFFSET_FILE,"w")) != NULL) {
      vfs_printf(f,"%.1f\n",next);
      vfs_close(f);
    }
  }
}

void debug_calibrate_frame(void)
{
  static int in_stage;

  calibrate_init();
  if (!g_cal_enabled) {
    return;
  }
  if (g_scene_state == 0xf && (g_game_flags & 0x100000) == 0) {
    if (!in_stage) {
      in_stage = 1;
      g_cal_count = 0;
      memset(g_cal_judgments,0,sizeof(g_cal_judgments));
    }
  }
  else if (in_stage) {
    in_stage = 0;
    calibrate_report();
  }
}
