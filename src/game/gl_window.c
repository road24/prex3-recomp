/* gl_window.c: window, display mode, GL context
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "plat.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_KillGLWindow_____Could_Not_Unreg[46] = "KillGLWindow() : Could Not Unregister Class.\n";  /* 0x00441390 string */
static char g_str_OpenGL[7] = "OpenGL";  /* 0x004413c0 string */
static char g_str_KillGLWindow_____Could_Not_Relea[42] = "KillGLWindow() : Could Not Release hWnd.\n";  /* 0x004413c8 string */
static char g_str_KillGLWindow_____Release_Device_C[49] = "KillGLWindow() : Release Device Context Failed.\n";  /* 0x004413f4 string */
static char g_str_KillGLWindow_____Release_Renderi[52] = "KillGLWindow() : Release Rendering Context Failed.\n";  /* 0x00441428 string */
static char g_str_KillGLWindow_____Release_Of_DC_A[47] = "KillGLWindow() : Release Of DC And RC Failed.\n";  /* 0x0044145c string */
static char g_str_Shell_TrayWnd[14] = "Shell_TrayWnd";  /* 0x0044148c string */
static char g_str_InitGLWindow_____Can_t_Activate_T[59] = "InitGLWindow() : Can't Activate The GL Rendering Context.\n";  /* 0x0044149c string */
static char g_str_InitGLWindow_____Can_t_Create_A_G[55] = "InitGLWindow() : Can't Create A GL Rendering Context.\n";  /* 0x004414d8 string */
static char g_str_InitGLWindow_____Can_t_Set_The_P[45] = "InitGLWindow() : Can't Set The PixelFormat.\n";  /* 0x00441510 string */
static char g_str_InitGLWindow_____Can_t_Find_A_Su[53] = "InitGLWindow() : Can't Find A Suitable PixelFormat.\n";  /* 0x00441540 string */
static char g_str_InitGLWindow_____Window_Creation[41] = "InitGLWindow() : Window Creation Error.\n";  /* 0x00441578 string */
static char g_str_InitGLWindow_____Failed_To_Regis[55] = "InitGLWindow() : Failed To Register The Window Class.\n";  /* 0x004415a4 string */
static HGLRC g_gl_render_context;
static byte g_pixel_format_template_init_guard;
/* used by other files too: declared in piu32.h */
int g_window_width;  /* 0x00f3ef10 */
int g_window_height;  /* 0x00f3ef14 */
HDC g_main_hdc;  /* 0x00f3ef18 */

/* 0x0041c3f0 */
void create_main_window_640x480(void)
{
  init_gl_window(g_window_title,0x280,0x1e0,0x10,g_window_mode);
  return;
}

/* 0x0041c410 */
void resize_gl_viewport(int width,int height)
{
  if (height == 0) {
    height = 1;
  }
  glViewport(0,0,width,height);
  glMatrixMode(0x1701);
  glLoadIdentity();
  glOrtho(0.0,640.0,0.0,480.0,0.0,1.0);
  glMatrixMode(0x1700);
  glLoadIdentity();
  return;
}

#ifdef PIU_ORIGINAL
/* The original window code (tools/match/build.sh defines PIU_ORIGINAL), written from the decompilation and checked byte for byte
   against PIU32.EXE. The port build below it uses the platform layer instead. */

/* 0x0041c480 */
int set_fullscreen_display_mode(DWORD width,DWORD height,DWORD bits_per_pixel)
{
  LONG change_result;
  DWORD mode_index;
  DWORD first_rejected_mode;
  DEVMODEA dm;
  
  first_rejected_mode = 0;
  mode_index = 0;
  do {
    EnumDisplaySettingsA((LPCSTR)0x0,mode_index,&dm);
    if (((dm.dmBitsPerPel == bits_per_pixel) && (dm.dmPelsWidth == width)) && (dm.dmPelsHeight == height)) {
      change_result = ChangeDisplaySettingsA(&dm,4);
      if (change_result == 0) {
        return 1;
      }
      if (first_rejected_mode == 0) {
        first_rejected_mode = mode_index;
      }
    }
    mode_index = mode_index + 1;
  } while (1);
}

/* 0x0041c500 */
void kill_gl_window(void)
{
  HWND tray_hwnd;
  int ok;
  BOOL window_ok;
  
  if (g_window_mode == 0) {
    ChangeDisplaySettingsA((DEVMODEA *)0x0,0);
    if (g_window_mode != 0) goto check_window_mode_2;
  }
  else {
check_window_mode_2:
    if (g_window_mode != 2) goto release_gl_context;
  }
  tray_hwnd = FindWindowA(g_str_Shell_TrayWnd,(LPCSTR)0x0);
  ShowWindow(tray_hwnd,5);
  ShowCursor(1);
release_gl_context:
  if (g_gl_render_context != (HGLRC)0x0) {
    ok = wglMakeCurrent((HDC)0x0,(HGLRC)0x0);
    if (ok == 0) {
      log_printf_noop(&g_log_object,g_str_KillGLWindow_____Release_Of_DC_A);
    }
    ok = wglDeleteContext(g_gl_render_context);
    if (ok == 0) {
      log_printf_noop(&g_log_object,g_str_KillGLWindow_____Release_Renderi);
    }
    g_gl_render_context = (HGLRC)0x0;
  }
  if (g_main_hdc != (HDC)0x0) {
    ok = ReleaseDC(g_main_hwnd,g_main_hdc);
    if (ok == 0) {
      log_printf_noop(&g_log_object,g_str_KillGLWindow_____Release_Device_C);
      g_main_hdc = (HDC)0x0;
    }
  }
  if (g_main_hwnd != (HWND)0x0) {
    window_ok = DestroyWindow(g_main_hwnd);
    if (window_ok == 0) {
      log_printf_noop(&g_log_object,g_str_KillGLWindow_____Could_Not_Relea);
      g_main_hwnd = (HWND)0x0;
    }
  }
  window_ok = UnregisterClassA(g_str_OpenGL,g_main_hinstance);
  if (window_ok == 0) {
    log_printf_noop(&g_log_object,g_str_KillGLWindow_____Could_Not_Unreg);
    g_main_hinstance = (HINSTANCE)0x0;
  }
  return;
}

/* 0x0041c620 */
int init_gl_window(char *title,int width,int height,DWORD bits_per_pixel,int window_mode)
{
  ATOM class_atom;
  int menu_height;
  int pixel_format;
  int made_current;
  HWND tray_hwnd;
  BOOL format_set;
  DWORD window_style;
  DWORD window_ex_style;
  RECT window_rect;
  WNDCLASSA window_class;
  
  g_window_mode = window_mode;
  g_main_hinstance = GetModuleHandleA((LPCSTR)0x0);
  window_class.style = 0x23;
  window_class.lpfnWndProc = main_window_proc;
  window_class.cbClsExtra = 0;
  window_class.cbWndExtra = 0;
  window_class.hInstance = g_main_hinstance;
  window_class.hIcon = (HICON)0x0;
  window_class.hCursor = LoadCursorA((HINSTANCE)0x0,(LPCSTR)0x7f00);
  window_class.hbrBackground = (HBRUSH)0x0;
  window_class.lpszMenuName = (LPCSTR)0x0;
  window_class.lpszClassName = g_str_OpenGL;
  g_window_width = width;
  g_window_height = height;
  class_atom = RegisterClassA(&window_class);
  if (class_atom == 0) {
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Failed_To_Regis);
    return 0;
  }
  if (g_window_mode == 0) {
    set_fullscreen_display_mode(g_window_width,g_window_height,bits_per_pixel);
    if (g_window_mode != 0) goto check_window_mode_2;
  }
  else {
check_window_mode_2:
    if (g_window_mode != 2) {
      window_ex_style = 0x40100;
      window_style = 0xcf0000;
      goto init_window_rect;
    }
  }
  g_window_width = GetSystemMetrics(0);
  g_window_height = GetSystemMetrics(1);
  window_ex_style = 0x40000;
  window_style = 0x80000000;
  ShowCursor(0);
init_window_rect:
  window_rect.left = 0;
  window_rect.right = g_window_width;
  window_rect.top = 0;
  window_rect.bottom = g_window_height;
  AdjustWindowRectEx(&window_rect,window_style,0,window_ex_style);
  if (window_class.lpszMenuName != (LPCSTR)0x0) {
    menu_height = GetSystemMetrics(0x37);
  }
  else {
    menu_height = 0;
  }
  g_main_hwnd = CreateWindowExA(window_ex_style,g_str_OpenGL,title,window_style | 0x6000000,0,0,
                                window_rect.right - window_rect.left,
                                (menu_height - window_rect.top) + window_rect.bottom,(HWND)0x0,(HMENU)0x0,
                                g_main_hinstance,(LPVOID)0x0);
  if (g_main_hwnd == (HWND)0x0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Window_Creation);
    return 0;
  }
  if ((g_window_mode == 0) || (g_window_mode == 2)) {
    SetWindowPos(g_main_hwnd,(HWND)0xffffffff,0,0,0,0,3);
    tray_hwnd = FindWindowA(g_str_Shell_TrayWnd,(LPCSTR)0x0);
    ShowWindow(tray_hwnd,0);
  }
  if ((g_pixel_format_template_init_guard & 1) == 0) {
    g_pixel_format_template_init_guard = g_pixel_format_template_init_guard | 1;
    g_pixel_format_template.cRedBits = '\0';
    g_pixel_format_template.cColorBits = (BYTE)bits_per_pixel;
    g_pixel_format_template.cRedShift = '\0';
    g_pixel_format_template.cGreenBits = '\0';
    g_pixel_format_template.cGreenShift = '\0';
    g_pixel_format_template.cBlueBits = '\0';
    g_pixel_format_template.cBlueShift = '\0';
    g_pixel_format_template.cAlphaBits = '\0';
    g_pixel_format_template.cAlphaShift = '\0';
    g_pixel_format_template.cAccumBits = '\0';
    g_pixel_format_template.cAccumRedBits = '\0';
    g_pixel_format_template.cAccumGreenBits = '\0';
    g_pixel_format_template.cAccumBlueBits = '\0';
    g_pixel_format_template.cAccumAlphaBits = '\0';
    g_pixel_format_template.cDepthBits = '\x10';
    g_pixel_format_template.cStencilBits = '\0';
    g_pixel_format_template.cAuxBuffers = '\0';
    g_pixel_format_template.iLayerType = '\0';
    g_pixel_format_template.bReserved = '\0';
    g_pixel_format_template.dwLayerMask = 0;
    g_pixel_format_template.dwVisibleMask = 0;
    g_pixel_format_template.dwDamageMask = 0;
  }
  g_main_hdc = GetDC(g_main_hwnd);
  if (g_main_hdc == (HDC)0x0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Window_Creation);
    return 0;
  }
  pixel_format = ChoosePixelFormat(g_main_hdc,&g_pixel_format_template);
  if (pixel_format == 0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Can_t_Find_A_Su);
    return 0;
  }
  format_set = SetPixelFormat(g_main_hdc,pixel_format,&g_pixel_format_template);
  if (format_set == 0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Can_t_Set_The_P);
    return 0;
  }
  g_gl_render_context = wglCreateContext(g_main_hdc);
  if (g_gl_render_context == (HGLRC)0x0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Can_t_Create_A_G);
    return 0;
  }
  made_current = wglMakeCurrent(g_main_hdc,g_gl_render_context);
  if (made_current == 0) {
    kill_gl_window();
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Can_t_Activate_T);
    return 0;
  }
  ShowWindow(g_main_hwnd,5);
  SetForegroundWindow(g_main_hwnd);
  SetFocus(g_main_hwnd);
  resize_gl_viewport(g_window_width,g_window_height);
  return 1;
}
#else
/* 0x0041c480 set_fullscreen_display_mode: rebuild: not needed, the platform
   layer (plat_create_window) switches the display mode for window mode 0. The
   original walked EnumDisplaySettingsA for width x height x bpp and applied it
   with ChangeDisplaySettingsA(CDS_FULLSCREEN). */

/* 0x0041c500 */
/* rebuild: the platform layer owns the window and the GL context. The
   original restored the display mode (mode 0) or the taskbar and cursor
   (mode 2), then released the GL context, the DC, the window and the
   "OpenGL" window class, logging each failure. */
void kill_gl_window(void)
{
  plat_destroy_window();
  g_gl_render_context = (HGLRC)0x0;
  g_main_hdc = (HDC)0x0;
  g_main_hwnd = (HWND)0x0;
  return;
}

/* 0x0041c620 */
/* rebuild: the window and the GL context come from the platform layer
   (plat_create_window, SDL2) with the same three window modes. The original
   registered the "OpenGL" class with main_window_proc and created: mode 0, a
   fullscreen window after set_fullscreen_display_mode; mode 1, a
   WS_OVERLAPPEDWINDOW of width x height; mode 2 (the default), a topmost
   WS_POPUP the size of the screen, with the taskbar and the cursor hidden. Its
   pixel format asked for bits_per_pixel color and a 16-bit depth buffer
   (g_pixel_format_template), then wglCreateContext/wglMakeCurrent. Window
   messages now come from plat_pump_events (WinMain). */
int init_gl_window(char *title,int width,int height,DWORD bits_per_pixel,int window_mode)
{
  (void)bits_per_pixel;
  g_window_mode = window_mode;
  g_window_width = width;
  g_window_height = height;
  if (!plat_create_window(title,window_mode,&g_window_width,&g_window_height)) {
    log_printf_noop(&g_log_object,g_str_InitGLWindow_____Window_Creation);
    return 0;
  }
  g_main_hwnd = (HWND)plat_native_window();   /* DirectSound's cooperative level */
  resize_gl_viewport(g_window_width,g_window_height);
  return 1;
}
#endif
