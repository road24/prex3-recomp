/* winmain.c: window procedure, timer callback, WinMain
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "io_emu.h"
#include "plat.h"
#include "vfs.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_PUMP_IT_UP_v_s__s____s___Windows[43] = "PUMP IT UP v%s  %s / %s / Windows %d.%d.%d";  /* 0x00442538 string */
static char g_str_0_1[4] = "0.1";  /* 0x00442564 char[4] */
static char g_str_Aug_14_2003[12] = "Aug 14 2003";  /* 0x00442568 string */
static char g_str_08_34_18[9] = "08:34:18";  /* 0x00442574 string */
static char g_str_Illegal_use_or_copy_of_this_game[89] = "Illegal use or copy of this game is prohibited.\nDO NOT MAKE ILLEGAL COPY OF THIS DISC!!!";  /* 0x00442580 string */
static char g_str_PUMP_IT_UP[11] = "PUMP IT UP";  /* 0x004425dc string */
static char g_str_CurrentDirectory____s[23] = "CurrentDirectory : %s\n";  /* 0x004425e8 string */
static uint g_mm_timer_last_tick240;
static char lpPathName_013146a8[260];
static uint g_mm_timer_id;
static byte g_kb_p1_step_held[10];
static byte g_kb_p2_step_held[10];
static int g_window_active;
static uint g_mm_timer_ms_count;
/* used by other files too: declared in piu32.h */
uint g_key_char;  /* 0x0093cc9c */
byte g_work_buffer[PIU_WORK_BUFFER_SIZE];  /* 0x00f3f7c0 */
HINSTANCE g_main_hinstance;  /* 0x01314590 */
char g_window_title[260];  /* 0x01314598 */
HWND g_main_hwnd;  /* 0x0131469c */
int g_kb_p1_step_pressed[10];  /* 0x013147ac */
int g_kb_p2_step_pressed[10];  /* 0x013147d4 */

#ifdef PIU_ORIGINAL
/* the original code, for the matching build (tools/match/build.sh): see ioport.c */
/* 0x0041de60 */
LRESULT __stdcall main_window_proc(HWND hwnd,uint msg,uint wparam,int lparam)
{
  LRESULT def_result;
  
  switch (msg) {
  case 0x100:
    {
      g_key_char = MapVirtualKeyA(wparam,2);
      g_key_scancode = MapVirtualKeyA(wparam,0);
      switch(wparam) {
      case 0x25:
        g_key_char = 0;
        g_key_scancode = 0x69;
        break;
      case 0x27:
        g_key_char = 0;
        g_key_scancode = 0x6a;
        break;
      case 0x26:
        g_key_char = 0;
        g_key_scancode = 0x67;
        break;
      case 0x28:
        g_key_char = 0;
        g_key_scancode = 0x6c;
        break;
      case 0x2d:
        g_key_char = 0;
        g_key_scancode = 0x6e;
        break;
      case 0x2e:
        g_key_char = 0;
        g_key_scancode = 0x6f;
      case 0x51:
        g_kb_p1_step_pressed[7] = (int)(g_kb_p1_step_held[7] != 1);
        g_kb_p1_step_held[7] = 1;
        break;
      case 0x45:
        g_kb_p1_step_pressed[9] = (int)(g_kb_p1_step_held[9] != 1);
        g_kb_p1_step_held[9] = 1;
        break;
      case 0x53:
        g_kb_p1_step_pressed[5] = (int)(g_kb_p1_step_held[5] == 0);
        g_kb_p1_step_held[5] = 1;
        break;
      case 0x5a:
        g_kb_p1_step_pressed[1] = (int)(g_kb_p1_step_held[1] == 0);
        g_kb_p1_step_held[1] = 1;
        break;
      case 0x43:
        g_kb_p1_step_pressed[3] = (int)(g_kb_p1_step_held[3] == 0);
        g_kb_p1_step_held[3] = 1;
        break;
      case 0x24:
        g_key_char = 0;
        g_key_scancode = 0x66;
        g_kb_p2_step_pressed[7] = (int)(g_kb_p2_step_held[7] == 0);
        g_kb_p2_step_held[7] = 1;
        break;
      case 0x21:
        g_kb_p2_step_pressed[9] = (int)(g_kb_p2_step_held[9] == 0);
        g_kb_p2_step_held[9] = 1;
        break;
      case 0xc:
        g_kb_p2_step_pressed[5] = (int)(g_kb_p2_step_held[5] == 0);
        g_kb_p2_step_held[5] = 1;
        break;
      case 0x23:
        g_key_char = 0;
        g_key_scancode = 0x6b;
        g_kb_p2_step_pressed[1] = (int)(g_kb_p2_step_held[1] == 0);
        g_kb_p2_step_held[1] = 1;
        break;
      case 0x22:
        g_kb_p2_step_pressed[3] = (int)(g_kb_p2_step_held[3] == 0);
        g_kb_p2_step_held[3] = 1;
        break;
      }
    }
    break;
  case 2:
    {
      if (g_mm_timer_id != 0) {
        timeKillEvent(g_mm_timer_id);
      }
      music_stop();
      release_direct_sound();
      shutdown_io_and_textures();
      kill_gl_window();
      PostQuitMessage(0);
    }
    break;
  case 5:
    {
      resize_gl_viewport(lparam & 0xffff,(uint)lparam >> 0x10);
    }
    break;
  case 6:
    {
      /* HIWORD(wparam): the (WORD) cast gives the original's shr/jne instead of a test with 0xffff0000 */
      if (!((ushort)(((uint)(wparam) >> 16) & 0xFFFF))) {
        g_window_active = 1;
      }
      else {
        PostMessageA(hwnd,0x10,wparam,lparam);
        g_window_active = 0;
      }
      return 0;
    }
  case 0x101:
    switch(wparam) {
    /* the case blocks are in the order of the original code (the order of the WM_KEYDOWN cases above) */
    case 0x51:
      g_kb_p1_step_pressed[7] = 0;
      g_kb_p1_step_held[7] = 0;
      break;
    case 0x45:
      g_kb_p1_step_pressed[9] = 0;
      g_kb_p1_step_held[9] = 0;
      break;
    case 0x53:
      g_kb_p1_step_pressed[5] = 0;
      g_kb_p1_step_held[5] = 0;
      break;
    case 0x5a:
      g_kb_p1_step_pressed[1] = 0;
      g_kb_p1_step_held[1] = 0;
      break;
    case 0x43:
      g_kb_p1_step_pressed[3] = 0;
      g_kb_p1_step_held[3] = 0;
      break;
    case 0x24:
      g_kb_p2_step_pressed[7] = 0;
      g_kb_p2_step_held[7] = 0;
      break;
    case 0x21:
      g_kb_p2_step_pressed[9] = 0;
      g_kb_p2_step_held[9] = 0;
      break;
    case 0xc:
      g_kb_p2_step_pressed[5] = 0;
      g_kb_p2_step_held[5] = 0;
      break;
    case 0x23:
      g_kb_p2_step_pressed[1] = 0;
      g_kb_p2_step_held[1] = 0;
      break;
    case 0x22:
      g_kb_p2_step_pressed[3] = 0;
      g_kb_p2_step_held[3] = 0;
    }
    break;
  case 0x112:
    switch (wparam) {
    case 0xf140:
    case 0xf170:
      return 0;
    }
    break;
  }
  def_result = DefWindowProcA(hwnd,msg,wparam,lparam);
  return def_result;
}
#else
/* 0x0041de60 */
/* rebuild: no longer a Win32 window procedure. plat_pump_events (SDL) calls
   it through game_event below with the same message numbers (plat.h), so the
   original key, focus and shutdown handling is kept. OS calls inside go
   through the platform layer: MapVirtualKeyA, the WM_CLOSE posted on
   minimize, timeKillEvent and PostQuitMessage; DefWindowProcA and the
   WM_SYSCOMMAND screen-saver/monitor-power filter are gone with the Win32
   window. */
LRESULT __stdcall main_window_proc(HWND hwnd,uint msg,uint wparam,int lparam)
{
  bool newly_pressed;
  
  /* rebuild: keyboard play through the emulated I/O board (io_emu.c); the
     original only fills the unused g_kb_p*_step_* arrays below */
  if (msg == 0x100 || msg == 0x101) {
    io_emu_key(wparam,msg == 0x100);
  }
  else if (msg == 6 && (wparam & 0xffff) == 0) {
    io_emu_release_keys();
  }
  if (msg < 0x101) {
    if (msg == 0x100) {
      g_key_char = plat_vk_to_char(wparam);
      g_key_scancode = plat_vk_to_scancode(wparam);
      switch(wparam) {
      case 0xc:
        newly_pressed = g_kb_p2_step_held[5] == 0;
        g_kb_p2_step_held[5] = 1;
        g_kb_p2_step_pressed[5] = (int)newly_pressed;
        break;
      case 0x21:
        newly_pressed = g_kb_p2_step_held[9] == 0;
        g_kb_p2_step_held[9] = 1;
        g_kb_p2_step_pressed[9] = (int)newly_pressed;
        break;
      case 0x22:
        newly_pressed = g_kb_p2_step_held[3] == 0;
        g_kb_p2_step_held[3] = 1;
        g_kb_p2_step_pressed[3] = (int)newly_pressed;
        break;
      case 0x23:
        g_key_char = 0;
        g_kb_p2_step_pressed[1] = (int)(g_kb_p2_step_held[1] == 0);
        g_key_scancode = 0x6b;
        g_kb_p2_step_held[1] = 1;
        break;
      case 0x24:
        g_key_char = 0;
        g_kb_p2_step_pressed[7] = (int)(g_kb_p2_step_held[7] == 0);
                    /* Fall-through in the original switch: VK_DELETE (0x2e) has no break, so after
                       setting scancode 0x6f it also runs the 'Q' (0x51) case and sets
                       g_kb_p1_step_pressed[7] (P1 LU) while Q is not already held. */
        g_key_scancode = 0x66;
        g_kb_p2_step_held[7] = 1;
        break;
      case 0x25:
        g_key_char = 0;
        g_key_scancode = 0x69;
        break;
      case 0x26:
        g_key_char = 0;
        g_key_scancode = 0x67;
        break;
      case 0x27:
        g_key_char = 0;
        g_key_scancode = 0x6a;
        break;
      case 0x28:
        g_key_char = 0;
        g_key_scancode = 0x6c;
        break;
      case 0x2d:
        g_key_char = 0;
        g_key_scancode = 0x6e;
        break;
      case 0x2e:
        g_key_char = 0;
        g_key_scancode = 0x6f;
      case 0x51:
        g_kb_p1_step_pressed[7] = (int)(g_kb_p1_step_held[7] != 1);
        g_kb_p1_step_held[7] = 1;
        break;
      case 0x43:
        newly_pressed = g_kb_p1_step_held[3] == 0;
        g_kb_p1_step_held[3] = 1;
        g_kb_p1_step_pressed[3] = (int)newly_pressed;
        break;
      case 0x45:
        g_kb_p1_step_pressed[9] = (int)(g_kb_p1_step_held[9] != 1);
        g_kb_p1_step_held[9] = 1;
        break;
      case 0x53:
        newly_pressed = g_kb_p1_step_held[5] == 0;
        g_kb_p1_step_held[5] = 1;
        g_kb_p1_step_pressed[5] = (int)newly_pressed;
        break;
      case 0x5a:
        newly_pressed = g_kb_p1_step_held[1] == 0;
        g_kb_p1_step_held[1] = 1;
        g_kb_p1_step_pressed[1] = (int)newly_pressed;
      }
    }
    else if (msg == 2) {
      if (g_mm_timer_id != 0) {
        plat_timer_stop(g_mm_timer_id);
      }
      music_stop();
      release_direct_sound();
      shutdown_io_and_textures();
      kill_gl_window();
      plat_post_quit();
    }
    else if (msg == 5) {
      resize_gl_viewport(lparam & 0xffff,(uint)lparam >> 0x10);
    }
    else if (msg == 6) {
      if (wparam >> 0x10 == 0) {
        g_window_active = 1;
        return 0;
      }
      plat_request_quit();   /* the original posts WM_CLOSE: minimizing ends the game */
      g_window_active = 0;
      return 0;
    }
  }
  else if (msg == 0x101) {
    switch(wparam) {
    case 0xc:
      g_kb_p2_step_pressed[5] = 0;
      g_kb_p2_step_held[5] = 0;
      break;
    case 0x21:
      g_kb_p2_step_pressed[9] = 0;
      g_kb_p2_step_held[9] = 0;
      break;
    case 0x22:
      g_kb_p2_step_pressed[3] = 0;
      g_kb_p2_step_held[3] = 0;
      break;
    case 0x23:
      g_kb_p2_step_pressed[1] = 0;
      g_kb_p2_step_held[1] = 0;
      break;
    case 0x24:
      g_kb_p2_step_pressed[7] = 0;
      g_kb_p2_step_held[7] = 0;
      break;
    case 0x43:
      g_kb_p1_step_pressed[3] = 0;
      g_kb_p1_step_held[3] = 0;
      break;
    case 0x45:
      g_kb_p1_step_pressed[9] = 0;
      g_kb_p1_step_held[9] = 0;
      break;
    case 0x51:
      g_kb_p1_step_pressed[7] = 0;
      g_kb_p1_step_held[7] = 0;
      break;
    case 0x53:
      g_kb_p1_step_pressed[5] = 0;
      g_kb_p1_step_held[5] = 0;
      break;
    case 0x5a:
      g_kb_p1_step_pressed[1] = 0;
      g_kb_p1_step_held[1] = 0;
    }
  }
  return 0;
}

/* rebuild: plat_pump_events delivers events here */
static void game_event(unsigned msg,unsigned wparam,long lparam)
{
  static const int buttons[] = {IO_BUTTON_TEST,IO_BUTTON_SERVICE,IO_BUTTON_CLEAR,
                                IO_BUTTON_COIN1,IO_BUTTON_COIN2};

  /* controllers press the emulated I/O board's pads and buttons */
  if (msg == PLAT_MSG_PAD) {
    io_emu_set_panel((wparam >> 8) & 1,wparam & 0xff,lparam != 0 ? 0xf : 0);
    return;
  }
  if (msg == PLAT_MSG_BUTTON) {
    if (wparam < sizeof(buttons) / sizeof(buttons[0])) {
      io_emu_set_button(buttons[wparam],lparam != 0);
    }
    return;
  }
  main_window_proc(g_main_hwnd,msg,wparam,(int)lparam);
}

/* rebuild: plat_timer_start's callback, once per millisecond */
static void timer_1ms(void)
{
  mm_timer_callback_1ms(0,0,0,0,0);
}

#endif

/* 0x0041e330 */
/* fptc parameter of timeSetEvent
    */

void __stdcall mm_timer_callback_1ms(uint timer_id,uint msg,DWORD user,DWORD reserved1,DWORD reserved2)
{
  byte tick240;
  
  g_mm_timer_ms_count = g_mm_timer_ms_count + 1;
  tick240 = (byte)((g_mm_timer_ms_count * 0xf0) / 1000);
  if (tick240 != g_mm_timer_last_tick240) {
    timer_tick_240hz();
    g_mm_timer_last_tick240 = tick240;
  }
  return;
}

#ifdef PIU_ORIGINAL
/* 0x0041e380 */
int __stdcall WinMain(HINSTANCE instance,HINSTANCE prev_instance,char *cmd_line,int show_cmd)
{
  char ch;
  char *src;
  uint pos;
  char *dst;
  MSG msg;
  OSVERSIONINFOA os_version;
  
  os_version.dwOSVersionInfoSize = 0x94;
  GetVersionExA(&os_version);
  src = GetCommandLineA();
  dst = lpPathName_013146a8;
  do {
    ch = *src;
    *dst = ch;
    src = src + 1;
    dst = dst + 1;
  } while (ch != '\0');
  for (pos = strlen(lpPathName_013146a8); (int)pos > 0; pos = pos - 1) {
    if (lpPathName_013146a8[pos] == '\\') {
      lpPathName_013146a8[pos] = '\0';
      break;
    }
  }
  SetCurrentDirectoryA(lpPathName_013146a8);
  log_printf_noop(&g_log_object,g_str_CurrentDirectory____s,lpPathName_013146a8);
  __try {
    if (open_giveio_device() == 0) {
      MessageBoxA((HWND)0x0,g_str_Illegal_use_or_copy_of_this_game,g_str_PUMP_IT_UP,0);
      return 1;
    }
    sprintf(g_window_title,g_str_PUMP_IT_UP_v_s__s____s___Windows,g_str_0_1,
            g_str_Aug_14_2003,g_str_08_34_18,os_version.dwMajorVersion,os_version.dwMinorVersion
            ,os_version.dwBuildNumber & 0xffff);
    g_main_hinstance = instance;
    init_subsystems();
    CoInitialize((LPVOID)0x0);
    /* the original calls it with four arguments (hwnd, 44100 Hz, 16 bits, 2 channels) although the function reads only the first */
    if (((int (*)(HWND,int,int,int))init_direct_sound)(g_main_hwnd,0xac44,0x10,2) == 0) {
      return 1;
    }
    create_media_player();
    g_mm_timer_id = timeSetEvent(1,0,(LPTIMECALLBACK)mm_timer_callback_1ms,0,1);
    while( 1 ) {
      if (PeekMessageA(&msg,(HWND)0x0,0,0,0) != 0) {
        if (GetMessageA(&msg,(HWND)0x0,0,0) == 0) {
          return msg.wParam;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
      }
      else {
        idle_frame_update();
      }
    }
  } __except (GetExceptionCode() == 0xc0000005) {
    return 0;
  }
}
#else
/* 0x0041e380 */
int __stdcall WinMain(HINSTANCE instance,HINSTANCE prev_instance,char *cmd_line,int show_cmd)
{
  int ok;
  unsigned os_major, os_minor, os_build;
  
  plat_os_version(&os_major,&os_minor,&os_build);   /* rebuild: the original: GetVersionExA */
  /* rebuild: the game data, the user files and the developer files are VFS
     mount points (/data, /save, /dev; multiplatform-support.md), mounted by
     the platform, with the current directory set to /data; the process
     directory is not used. The original copied GetCommandLineA(), cut it at
     the last backslash and changed to that directory (the EXE's), which failed
     when the command line was quoted. */
  plat_mount_filesystems(lpPathName_013146a8,sizeof(lpPathName_013146a8));
  log_printf_noop(&g_log_object,g_str_CurrentDirectory____s,lpPathName_013146a8);
  /* rebuild: the original wraps the rest in __try/__except (scope table
     0x00437598, filter 0x0041e580, handler 0x0041e594): an access violation
     makes WinMain return 0. Not reproduced (no MSVC target). */
  ok = open_giveio_device();
  if (ok == 0) {
    plat_message_box(g_str_PUMP_IT_UP,g_str_Illegal_use_or_copy_of_this_game);
    return 1;
  }
  sprintf(g_window_title,g_str_PUMP_IT_UP_v_s__s____s___Windows,g_str_0_1,
          g_str_Aug_14_2003,g_str_08_34_18,os_major,os_minor,os_build & 0xffff);
  g_main_hinstance = instance;
  init_subsystems();
  /* the original called CoInitialize here, for DirectShow */
  ok = init_direct_sound(g_main_hwnd);
  if (ok != 0) {
    create_media_player();
    /* rebuild: the original's timeSetEvent(1, 0, mm_timer_callback_1ms, 0,
       TIME_PERIODIC) and PeekMessageA/GetMessageA loop (a frame whenever no
       message is waiting) now go through the platform layer */
    g_mm_timer_id = plat_timer_start(timer_1ms);
    while (plat_pump_events(game_event)) {
      idle_frame_update();
      /* rebuild: controllers may use another layout during gameplay (state
         0x0f, play_stage_frame); the platform owns the layouts */
      plat_input_set_context(g_scene_state == 0x0f ? PLAT_INPUT_GAMEPLAY : PLAT_INPUT_MENU);
    }
    return 0;
  }
  return 1;
}
#endif
