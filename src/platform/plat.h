/* plat.h: platform layer (rebuild). The game calls these instead of the OS;
   plat_sdl.c implements them with SDL2. Nothing here exposes SDL types.

   Events reach the game as the Win32 messages its window procedure already
   handles (main_window_proc), so the original key, focus and shutdown logic
   runs unchanged:
     PLAT_MSG_KEYDOWN/KEYUP  wparam = Windows virtual-key code
     PLAT_MSG_ACTIVATE       wparam low word 1 active / 0 inactive, high word 1 minimized
     PLAT_MSG_SIZE           lparam = width | height << 16 (drawable pixels)
     PLAT_MSG_DESTROY        the window is closing
   and two rebuild messages from game controllers (plat_input_*.c), which the
   game side passes to the emulated I/O board:
     PLAT_MSG_PAD            wparam = player << 8 | panel (PLAT_PANEL_*), lparam = 1 down / 0 up
     PLAT_MSG_BUTTON         wparam = PLAT_BUTTON_*, lparam = 1 down / 0 up */
#ifndef PLAT_H
#define PLAT_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
  PLAT_MSG_DESTROY = 0x0002,
  PLAT_MSG_SIZE = 0x0005,
  PLAT_MSG_ACTIVATE = 0x0006,
  PLAT_MSG_KEYDOWN = 0x0100,
  PLAT_MSG_KEYUP = 0x0101,
  PLAT_MSG_PAD = 0x8001,
  PLAT_MSG_BUTTON = 0x8002
};

enum { PLAT_PANEL_UL, PLAT_PANEL_UR, PLAT_PANEL_CN, PLAT_PANEL_DL, PLAT_PANEL_DR };
enum { PLAT_BUTTON_TEST, PLAT_BUTTON_SERVICE, PLAT_BUTTON_CLEAR, PLAT_BUTTON_COIN1, PLAT_BUTTON_COIN2 };

typedef void (*plat_event_handler)(unsigned msg,unsigned wparam,long lparam);

/* Window and GL context. mode as the game's g_window_mode: 0 fullscreen at
   width x height, 1 a window of width x height, 2 borderless over the whole
   desktop (cursor hidden). PIU_WINDOW_MODE=0/1/2 overrides mode (a native
   build otherwise covers the whole desktop). On return *width and *height
   hold the drawable size. Returns 1 on success. */
int plat_create_window(const char *title,int mode,int *width,int *height);
void plat_destroy_window(void);
void plat_swap_buffers(void);
void *plat_native_window(void);   /* HWND on Windows (DirectSound), else NULL */

/* The VFS mounts of this platform (/data, /save, /dev; multiplatform-support.md
   section 3), with the current directory set to /data. data_dir receives the
   native folder of /data (for the log). Returns 1 on success. */
int plat_mount_filesystems(char *data_dir,unsigned long size);

/* A developer option (multiplatform-support.md section 5): the real
   environment where there is one, then /dev/.env. NULL if unset. */
const char *plat_getenv(const char *name);

/* The directory of the executable, with a trailing separator. */
const char *plat_base_path(void);

/* Time: milliseconds since an arbitrary start (as timeGetTime/GetTickCount,
   wrapping at 2^32), a sleep, and a high-resolution counter. */
unsigned plat_ticks_ms(void);
void plat_sleep_ms(unsigned ms);
unsigned long long plat_perf_counter(void);
unsigned long long plat_perf_frequency(void);

/* A message box with an OK button (MessageBoxA(NULL, text, caption, MB_OK)). */
void plat_message_box(const char *caption,const char *text);

/* The OS version the window title shows (GetVersionExA's major, minor,
   build); zeros where the platform has none. */
void plat_os_version(unsigned *major,unsigned *minor,unsigned *build);

/* Logs a crash report through log when the program crashes (plat_crash.c;
   Windows only so far). */
void plat_install_crash_report(void (*log)(const char *fmt,...));

/* An OpenGL function by name (wglGetProcAddress), after the context exists. */
void *plat_gl_proc_address(const char *name);

/* Graphics hooks of the platform (plat_gl_*.c). plat_gl_init runs right after
   the GL context is created, with the drawable size; it may reduce it to the
   area the game draws in (4:3 presentation, multiplatform-support.md section
   8) and makes the GL 1.x functions the game calls available. */
void plat_gl_init(int *width,int *height);

/* Controller input (plat_input_*.c). The platform keeps the held controls of
   each player's controller; plat_input_event records a controller event (an
   SDL_Event), and plat_input_sync delivers the PLAT_MSG_PAD/PLAT_MSG_BUTTON
   messages for every pad and button whose state changed since the last sync.
   The layout may depend on the game's context (plat_input_set_context, set by
   the game side each loop); a context change takes effect at the next sync,
   also for controls already held. */
enum { PLAT_INPUT_MENU, PLAT_INPUT_GAMEPLAY };
void plat_input_event(const void *event,int player);
void plat_input_set_context(int context);
void plat_input_sync(plat_event_handler handler);

/* Delivers pending events to handler. Returns 0 once the game must exit (after
   PLAT_MSG_DESTROY was delivered and plat_post_quit was called). */
int plat_pump_events(plat_event_handler handler);
void plat_request_quit(void);   /* like closing the window */
void plat_post_quit(void);      /* like PostQuitMessage: end the event loop */

/* Queues a key press or release as if typed (automation driver). */
void plat_inject_key(unsigned vk,int down);

/* MapVirtualKeyA(vk, 0) and MapVirtualKeyA(vk, 2) for a US keyboard: the
   set-1 scan code, and the unshifted character (0 for none). */
unsigned plat_vk_to_scancode(unsigned vk);
unsigned plat_vk_to_char(unsigned vk);

/* Calls callback once per elapsed millisecond from a timer thread, catching
   up after delays, like the original's 1 ms timeSetEvent. Returns a nonzero
   id. */
unsigned plat_timer_start(void (*callback)(void));
void plat_timer_stop(unsigned id);

/* ---- audio (plat_audio_sdl.c) ----
   One output device mixing the sound effects and one music stream. */
int plat_audio_init(void);   /* returns 1 on success */
void plat_audio_shutdown(void);

/* Sound effects: PCM data as described by a WAVE fmt chunk (format_tag 1;
   8 or 16 bits). The data is copied and converted to the device format.
   Returns an id > 0, or 0 on failure. Like a DirectSound buffer, a sound has
   one play position: play continues from it (a playing sound keeps playing),
   stop keeps it, set_position moves it (in bytes of the original data). A
   sound that is not looping stops at its end. */
int plat_sound_create(int format_tag,int channels,int rate,int bits,const void *data,unsigned bytes);
void plat_sound_destroy(int id);
void plat_sound_play(int id,int loop);
void plat_sound_stop(int id);
void plat_sound_set_position(int id,unsigned byte_offset);

/* Music: an MP3 in memory (copied), decoded while it plays. open stops any
   previous music and leaves the new one paused at the start. stop pauses and
   rewinds. position is the playback time in seconds of what is being heard,
   from the samples played (interpolated between device callbacks).
   take_complete returns 1 once after the music played to its end. */
int plat_music_open(const void *mp3,unsigned bytes);
void plat_music_play(void);
void plat_music_stop(void);
double plat_music_position(void);
int plat_music_take_complete(void);

/* Audio offset in milliseconds, added to the music position the game reads:
   positive makes the game's clock run ahead of what is heard (arrows reach
   the line earlier), negative behind. The default is the value calibrated
   for this platform (plat_audio_sdl.c); PIU_CALIBRATE measures it. */
void plat_music_set_offset_ms(double ms);
double plat_music_offset_ms(void);

#ifdef __cplusplus
}
#endif

#endif
