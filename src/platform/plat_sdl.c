/* plat_sdl.c: the platform layer (plat.h) on SDL2: window, OpenGL context,
   events, keyboard, the 1 ms timer.

   OpenGL stays the game's own fixed-function GL 1.x and GLU: SDL only creates
   a compatibility context (no version requested) with a 16-bit depth buffer,
   as the original's pixel format asked for. */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_syswm.h>

#include "plat.h"

#ifdef _WIN32
#include <windows.h>   /* GetVersion */
#endif

static SDL_Window *g_window;
static SDL_GLContext g_context;
static int g_quit_posted;
static Uint32 g_inject_event = (Uint32)-1;

/* ---- keyboard ---- */

/* Windows virtual-key code -> set-1 scan code and unshifted character, the
   values MapVirtualKeyA(vk, 0) / (vk, 2) give for a US keyboard. */
static const struct { unsigned char vk, scancode, ch; } g_vk_table[] = {
  {0x08,0x0e,8}, {0x09,0x0f,9}, {0x0c,0x4c,0}, {0x0d,0x1c,13}, {0x10,0x2a,0}, {0x11,0x1d,0},
  {0x12,0x38,0}, {0x14,0x3a,0}, {0x1b,0x01,27}, {0x20,0x39,' '}, {0x21,0x49,0}, {0x22,0x51,0},
  {0x23,0x4f,0}, {0x24,0x47,0}, {0x25,0x4b,0}, {0x26,0x48,0}, {0x27,0x4d,0}, {0x28,0x50,0},
  {0x2d,0x52,0}, {0x2e,0x53,0},
  {'0',0x0b,'0'}, {'1',0x02,'1'}, {'2',0x03,'2'}, {'3',0x04,'3'}, {'4',0x05,'4'},
  {'5',0x06,'5'}, {'6',0x07,'6'}, {'7',0x08,'7'}, {'8',0x09,'8'}, {'9',0x0a,'9'},
  {'A',0x1e,'A'}, {'B',0x30,'B'}, {'C',0x2e,'C'}, {'D',0x20,'D'}, {'E',0x12,'E'}, {'F',0x21,'F'},
  {'G',0x22,'G'}, {'H',0x23,'H'}, {'I',0x17,'I'}, {'J',0x24,'J'}, {'K',0x25,'K'}, {'L',0x26,'L'},
  {'M',0x32,'M'}, {'N',0x31,'N'}, {'O',0x18,'O'}, {'P',0x19,'P'}, {'Q',0x10,'Q'}, {'R',0x13,'R'},
  {'S',0x1f,'S'}, {'T',0x14,'T'}, {'U',0x16,'U'}, {'V',0x2f,'V'}, {'W',0x11,'W'}, {'X',0x2d,'X'},
  {'Y',0x15,'Y'}, {'Z',0x2c,'Z'},
  {0x60,0x52,'0'}, {0x61,0x4f,'1'}, {0x62,0x50,'2'}, {0x63,0x51,'3'}, {0x64,0x4b,'4'},
  {0x65,0x4c,'5'}, {0x66,0x4d,'6'}, {0x67,0x47,'7'}, {0x68,0x48,'8'}, {0x69,0x49,'9'},
  {0x6a,0x37,'*'}, {0x6b,0x4e,'+'}, {0x6d,0x4a,'-'}, {0x6e,0x53,'.'}, {0x6f,0x35,'/'},
  {0x70,0x3b,0}, {0x71,0x3c,0}, {0x72,0x3d,0}, {0x73,0x3e,0}, {0x74,0x3f,0}, {0x75,0x40,0},
  {0x76,0x41,0}, {0x77,0x42,0}, {0x78,0x43,0}, {0x79,0x44,0}, {0x7a,0x57,0}, {0x7b,0x58,0},
  {0xba,0x27,';'}, {0xbb,0x0d,'='}, {0xbc,0x33,','}, {0xbd,0x0c,'-'}, {0xbe,0x34,'.'},
  {0xbf,0x35,'/'}, {0xc0,0x29,'`'}, {0xdb,0x1a,'['}, {0xdc,0x2b,'\\'}, {0xdd,0x1b,']'},
  {0xde,0x28,'\''},
};

unsigned plat_vk_to_scancode(unsigned vk)
{
  size_t i;

  for (i = 0; i < SDL_arraysize(g_vk_table); i++) {
    if (g_vk_table[i].vk == vk) return g_vk_table[i].scancode;
  }
  return 0;
}

unsigned plat_vk_to_char(unsigned vk)
{
  size_t i;

  for (i = 0; i < SDL_arraysize(g_vk_table); i++) {
    if (g_vk_table[i].vk == vk) return g_vk_table[i].ch;
  }
  return 0;
}

/* SDL scan code (key position, US layout) -> Windows virtual-key code */
static unsigned sdl_to_vk(SDL_Scancode sc)
{
  int numlock = (SDL_GetModState() & KMOD_NUM) != 0;

  if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return 'A' + (sc - SDL_SCANCODE_A);
  if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return '1' + (sc - SDL_SCANCODE_1);
  if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return 0x70 + (sc - SDL_SCANCODE_F1);
  if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) {
    /* NumLock on: VK_NUMPAD1-9; off: End Down PgDn Left Clear Right Home Up PgUp */
    static const unsigned char nav[9] = {0x23,0x28,0x22,0x25,0x0c,0x27,0x24,0x26,0x21};
    return numlock ? 0x61 + (sc - SDL_SCANCODE_KP_1) : nav[sc - SDL_SCANCODE_KP_1];
  }
  switch (sc) {
  case SDL_SCANCODE_0: return '0';
  case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x0d;
  case SDL_SCANCODE_ESCAPE: return 0x1b;
  case SDL_SCANCODE_BACKSPACE: return 0x08;
  case SDL_SCANCODE_TAB: return 0x09;
  case SDL_SCANCODE_SPACE: return 0x20;
  case SDL_SCANCODE_MINUS: return 0xbd;
  case SDL_SCANCODE_EQUALS: return 0xbb;
  case SDL_SCANCODE_LEFTBRACKET: return 0xdb;
  case SDL_SCANCODE_RIGHTBRACKET: return 0xdd;
  case SDL_SCANCODE_BACKSLASH: return 0xdc;
  case SDL_SCANCODE_SEMICOLON: return 0xba;
  case SDL_SCANCODE_APOSTROPHE: return 0xde;
  case SDL_SCANCODE_GRAVE: return 0xc0;
  case SDL_SCANCODE_COMMA: return 0xbc;
  case SDL_SCANCODE_PERIOD: return 0xbe;
  case SDL_SCANCODE_SLASH: return 0xbf;
  case SDL_SCANCODE_CAPSLOCK: return 0x14;
  case SDL_SCANCODE_INSERT: return 0x2d;
  case SDL_SCANCODE_DELETE: return 0x2e;
  case SDL_SCANCODE_HOME: return 0x24;
  case SDL_SCANCODE_END: return 0x23;
  case SDL_SCANCODE_PAGEUP: return 0x21;
  case SDL_SCANCODE_PAGEDOWN: return 0x22;
  case SDL_SCANCODE_LEFT: return 0x25;
  case SDL_SCANCODE_RIGHT: return 0x27;
  case SDL_SCANCODE_UP: return 0x26;
  case SDL_SCANCODE_DOWN: return 0x28;
  case SDL_SCANCODE_KP_0: return numlock ? 0x60 : 0x2d;
  case SDL_SCANCODE_KP_PERIOD: return numlock ? 0x6e : 0x2e;
  case SDL_SCANCODE_KP_DIVIDE: return 0x6f;
  case SDL_SCANCODE_KP_MULTIPLY: return 0x6a;
  case SDL_SCANCODE_KP_MINUS: return 0x6d;
  case SDL_SCANCODE_KP_PLUS: return 0x6b;
  case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return 0x10;
  case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return 0x11;
  case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return 0x12;
  default: return 0;
  }
}

void plat_inject_key(unsigned vk,int down)
{
  SDL_Event e;

  if (g_inject_event == (Uint32)-1) {
    g_inject_event = SDL_RegisterEvents(1);
  }
  SDL_zero(e);
  e.type = g_inject_event;
  e.user.code = (Sint32)vk;
  e.user.data1 = (void *)(size_t)(down != 0);
  SDL_PushEvent(&e);
}

/* ---- window ---- */

int plat_create_window(const char *title,int mode,int *width,int *height)
{
  Uint32 flags = SDL_WINDOW_OPENGL;
  SDL_DisplayMode desktop;

  const char *forced = plat_getenv("PIU_WINDOW_MODE");

  SDL_SetMainReady();
  if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER |
                        SDL_INIT_GAMECONTROLLER) != 0) {
    return 0;
  }
  if (forced != NULL && forced[0] >= '0' && forced[0] <= '2') {
    mode = forced[0] - '0';   /* rebuild: PIU_WINDOW_MODE overrides the game's mode */
  }
  if (mode == 0) {
    flags |= SDL_WINDOW_FULLSCREEN;
  }
  else if (mode == 2) {
    flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (SDL_GetDesktopDisplayMode(0,&desktop) == 0) {
      *width = desktop.w;
      *height = desktop.h;
    }
  }
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
#ifdef __SWITCH__
  /* the Switch's SDL creates an OpenGL ES context by default; the game draws
     with OpenGL 1.x (mesa's compatibility profile) */
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
#endif
  g_window = SDL_CreateWindow(title,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,*width,*height,
                              flags);
  if (g_window == NULL) {
    return 0;
  }
  g_context = SDL_GL_CreateContext(g_window);
  if (g_context == NULL) {
    SDL_DestroyWindow(g_window);
    g_window = NULL;
    return 0;
  }
  if (mode == 2) {
    SDL_ShowCursor(SDL_DISABLE);
  }
  SDL_RaiseWindow(g_window);
  SDL_GL_GetDrawableSize(g_window,width,height);
  plat_gl_init(width,height);
  return 1;
}

void plat_destroy_window(void)
{
  if (g_context != NULL) {
    SDL_GL_DeleteContext(g_context);
    g_context = NULL;
  }
  if (g_window != NULL) {
    SDL_DestroyWindow(g_window);
    g_window = NULL;
  }
  SDL_ShowCursor(SDL_ENABLE);
}

void plat_swap_buffers(void)
{
  SDL_GL_SwapWindow(g_window);
}

void *plat_native_window(void)
{
#ifdef _WIN32
  SDL_SysWMinfo info;

  SDL_VERSION(&info.version);
  if (g_window != NULL && SDL_GetWindowWMInfo(g_window,&info)) {
    return info.info.win.window;
  }
#endif
  return NULL;
}

const char *plat_base_path(void)
{
  static char *path;

  if (path == NULL) {
    path = SDL_GetBasePath();
    if (path == NULL) {
      path = SDL_strdup("./");
    }
  }
  return path;
}

unsigned plat_ticks_ms(void)
{
  return (unsigned)SDL_GetTicks();
}

void plat_sleep_ms(unsigned ms)
{
  SDL_Delay(ms);
}

unsigned long long plat_perf_counter(void)
{
  return SDL_GetPerformanceCounter();
}

unsigned long long plat_perf_frequency(void)
{
  return SDL_GetPerformanceFrequency();
}

void plat_message_box(const char *caption,const char *text)
{
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,caption,text,g_window);
}

void plat_os_version(unsigned *major,unsigned *minor,unsigned *build)
{
#ifdef _WIN32
  /* the version Windows reports to this program, as GetVersionExA did */
  DWORD version = GetVersion();

  *major = LOBYTE(LOWORD(version));
  *minor = HIBYTE(LOWORD(version));
  *build = version < 0x80000000 ? HIWORD(version) : 0;
#else
  *major = 0;
  *minor = 0;
  *build = 0;
#endif
}

void *plat_gl_proc_address(const char *name)
{
  return SDL_GL_GetProcAddress(name);
}

/* ---- events ---- */

void plat_request_quit(void)
{
  SDL_Event e;

  SDL_zero(e);
  e.type = SDL_QUIT;
  SDL_PushEvent(&e);
}

void plat_post_quit(void)
{
  g_quit_posted = 1;
}

int plat_pump_events(plat_event_handler handler)
{
  SDL_Event e;
  unsigned vk;
  int w, h;

  while (!g_quit_posted && SDL_PollEvent(&e)) {
    switch (e.type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
      vk = sdl_to_vk(e.key.keysym.scancode);
      if (vk != 0) {
        handler(e.type == SDL_KEYDOWN ? PLAT_MSG_KEYDOWN : PLAT_MSG_KEYUP,vk,0);
      }
      break;
    case SDL_WINDOWEVENT:
      switch (e.window.event) {
      case SDL_WINDOWEVENT_FOCUS_GAINED:
        handler(PLAT_MSG_ACTIVATE,1,0);
        break;
      case SDL_WINDOWEVENT_FOCUS_LOST:
        handler(PLAT_MSG_ACTIVATE,0,0);
        break;
      case SDL_WINDOWEVENT_MINIMIZED:
        handler(PLAT_MSG_ACTIVATE,0x10000,0);
        break;
      case SDL_WINDOWEVENT_SIZE_CHANGED:
        SDL_GL_GetDrawableSize(g_window,&w,&h);
        plat_gl_init(&w,&h);   /* the game's area of the new size (4:3 on the Switch) */
        handler(PLAT_MSG_SIZE,0,(long)((w & 0xffff) | (h << 16)));
        break;
      }
      break;
    case SDL_CONTROLLERDEVICEADDED:
      if (SDL_IsGameController(e.cdevice.which)) {
        SDL_GameControllerOpen(e.cdevice.which);
      }
      break;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
    case SDL_CONTROLLERAXISMOTION:
      {
        /* the player is the controller's index among the open ones */
        SDL_GameController *pad = SDL_GameControllerFromInstanceID(
            e.type == SDL_CONTROLLERAXISMOTION ? e.caxis.which : e.cbutton.which);
        int player = pad != NULL ? SDL_GameControllerGetPlayerIndex(pad) : -1;

        if (player < 0) player = 0;
        plat_input_event(&e,player);
      }
      break;
    case SDL_QUIT:
      handler(PLAT_MSG_DESTROY,0,0);
      break;
    default:
      if (e.type == g_inject_event) {
        handler(e.user.data1 != NULL ? PLAT_MSG_KEYDOWN : PLAT_MSG_KEYUP,(unsigned)e.user.code,0);
      }
      break;
    }
  }
  if (!g_quit_posted) {
    plat_input_sync(handler);
  }
  return !g_quit_posted;
}

/* ---- 1 ms timer ---- */

static SDL_Thread *g_timer_thread;
static SDL_atomic_t g_timer_stop;
static void (*g_timer_callback)(void);

static int SDLCALL timer_thread(void *unused)
{
  Uint64 freq = SDL_GetPerformanceFrequency();
  Uint64 start = SDL_GetPerformanceCounter();
  Uint64 done = 0, due;

  (void)unused;
  SDL_SetThreadPriority(SDL_THREAD_PRIORITY_TIME_CRITICAL);
  while (!SDL_AtomicGet(&g_timer_stop)) {
    due = (SDL_GetPerformanceCounter() - start) * 1000 / freq;
    if (due > done + 1000) {
      done = due - 1000;   /* more than a second behind (a debugger stop): drop the rest */
    }
    while (done < due && !SDL_AtomicGet(&g_timer_stop)) {
      g_timer_callback();
      done++;
    }
    SDL_Delay(1);
  }
  return 0;
}

unsigned plat_timer_start(void (*callback)(void))
{
  if (g_timer_thread != NULL) {
    return 0;
  }
  g_timer_callback = callback;
  SDL_AtomicSet(&g_timer_stop,0);
  g_timer_thread = SDL_CreateThread(timer_thread,"piu_timer",NULL);
  return g_timer_thread != NULL ? 1 : 0;
}

void plat_timer_stop(unsigned id)
{
  (void)id;
  if (g_timer_thread != NULL) {
    SDL_AtomicSet(&g_timer_stop,1);
    SDL_WaitThread(g_timer_thread,NULL);
    g_timer_thread = NULL;
  }
}
