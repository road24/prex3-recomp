/* hook_main.c: DllMain, the port trap and the import hooks.

   What is installed when the DLL is loaded into PIU32.EXE (see README.md):

   1. A vectored exception handler that catches EXCEPTION_PRIV_INSTRUCTION on x86 in/out
      instructions, emulates them against the I/O board model (io_board.c) and resumes
      after the instruction. This is andamiro_mk5's ioport_windows.c technique; here it is
      a vectored handler (it must run before the frame handlers: WinMain's __try filter
      and the CRT's would otherwise see the exception first), it decodes every in/out
      form, and it only changes the part of EAX the instruction writes.

   2. Hooks in the EXE's import table, found by DLL and function NAME (no addresses of
      the EXE are used, so the same DLL works with a relinked EXE):
        CreateFileA      \\.\giveio opens a dummy handle; FILE_FLAG_OVERLAPPED is removed
                         from every open (the .AUD/pack reader hangs with it on current
                         Windows; mk5-loader patched the flag byte at 0x41D6E7 instead)
        OpenSCManagerA, CreateServiceA, OpenServiceA, StartServiceA, CopyFileA
                         the GIVEIO.SYS install path fails without touching the system
        MessageBoxA      logged; not shown when a script runs
        SwapBuffers      frame counter, scenario scripts, screenshots
        FindWindowA      "Shell_TrayWnd" is not found, so the taskbar is not hidden
        CreateWindowExA, GetSystemMetrics, SetWindowPos, ShowCursor, ChangeDisplaySettingsA
                         window mode (PIU_WINDOWED) */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hook.h"

volatile LONG g_frames;
HWND g_game_hwnd;

static HMODULE g_self;
static int g_installed;
static DWORD g_start_tick;
static char g_exe_dir[MAX_PATH];

/* ---- configuration ---- */

#define CFG_MAX 32
static struct { char name[40]; char value[MAX_PATH]; } g_cfg[CFG_MAX];
static int g_cfg_count;
static char g_env_values[CFG_MAX][MAX_PATH];
static char g_env_names[CFG_MAX][40];
static int g_env_count;

void cfg_exe_path(char *out,size_t size,const char *file)
{
  snprintf(out,size,"%s\\%s",g_exe_dir,file);
}

static void cfg_load(void)
{
  char path[MAX_PATH + 32];
  char line[MAX_PATH + 64];
  char *eq, *end;
  FILE *f;

  GetModuleFileNameA(NULL,g_exe_dir,sizeof(g_exe_dir));
  end = strrchr(g_exe_dir,'\\');
  if (end != NULL) *end = '\0';
  cfg_exe_path(path,sizeof(path),"piuhook.cfg");
  f = fopen(path,"r");
  if (f == NULL) {
    return;
  }
  while (g_cfg_count < CFG_MAX && fgets(line,sizeof(line),f) != NULL) {
    end = line + strcspn(line,"\r\n");
    *end = '\0';
    if (line[0] == '#' || (eq = strchr(line,'=')) == NULL) {
      continue;
    }
    *eq = '\0';
    while (eq > line && (eq[-1] == ' ' || eq[-1] == '\t')) *--eq = '\0';
    eq = eq + strlen(eq) + 1;
    while (*eq == ' ' || *eq == '\t') eq++;
    lstrcpynA(g_cfg[g_cfg_count].name,line + strspn(line," \t"),sizeof(g_cfg[0].name));
    lstrcpynA(g_cfg[g_cfg_count].value,eq,sizeof(g_cfg[0].value));
    g_cfg_count++;
  }
  fclose(f);
}

const char *cfg_get(const char *name)
{
  int i;
  DWORD n;

  for (i = 0; i < g_env_count; i++) {
    if (strcmp(g_env_names[i],name) == 0) {
      return g_env_values[i];
    }
  }
  if (g_env_count < CFG_MAX) {
    n = GetEnvironmentVariableA(name,g_env_values[g_env_count],MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
      lstrcpynA(g_env_names[g_env_count],name,sizeof(g_env_names[0]));
      return g_env_values[g_env_count++];
    }
  }
  for (i = 0; i < g_cfg_count; i++) {
    if (strcmp(g_cfg[i].name,name) == 0) {
      return g_cfg[i].value[0] != '\0' ? g_cfg[i].value : NULL;
    }
  }
  return NULL;
}

int cfg_int(const char *name,int def)
{
  const char *v = cfg_get(name);

  return (v != NULL) ? (int)strtol(v,NULL,0) : def;
}

/* ---- log ---- */

static FILE *g_log;
static CRITICAL_SECTION g_log_lock;

DWORD hook_ms(void)
{
  return GetTickCount() - g_start_tick;
}

void hook_log(const char *fmt,...)
{
  va_list args;

  if (g_log == NULL) {
    return;
  }
  EnterCriticalSection(&g_log_lock);
  fprintf(g_log,"[%7lu] ",(unsigned long)hook_ms());
  va_start(args,fmt);
  vfprintf(g_log,fmt,args);
  va_end(args);
  fflush(g_log);
  LeaveCriticalSection(&g_log_lock);
}

static void log_open(void)
{
  const char *path = cfg_get("PIU_HOOK_LOG");
  char def[MAX_PATH + 32];

  InitializeCriticalSection(&g_log_lock);
  if (path == NULL) {
    cfg_exe_path(def,sizeof(def),"piuhook.log");
    path = def;
  }
  if (strcmp(path,"0") == 0 || strcmp(path,"off") == 0) {
    return;
  }
  g_log = fopen(path,"w");
}

/* The game is often ended by killing it, so the port statistics are written while it
   runs: every PIU_HOOK_STATS_MS (default 2000), as long as something changed. */
static DWORD WINAPI stats_thread(LPVOID arg)
{
  DWORD period = (DWORD)cfg_int("PIU_HOOK_STATS_MS",2000);

  (void)arg;
  if (period == 0) {
    return 0;
  }
  for (;;) {
    Sleep(period);
    io_board_log_stats("periodic");
  }
}

/* ---- the port trap ---- */

static volatile LONG g_trap_count;
static volatile LONG g_trap_logged;

static LONG CALLBACK port_trap(EXCEPTION_POINTERS *info)
{
  CONTEXT *ctx = info->ContextRecord;
  const uint8_t *ip;
  int width = 4;      /* operand size in bytes */
  int length = 0;
  uint16_t port;
  uint32_t value;
  uint8_t op;
  int is_out;

  if (info->ExceptionRecord->ExceptionCode != EXCEPTION_PRIV_INSTRUCTION) {
    return EXCEPTION_CONTINUE_SEARCH;
  }
  ip = (const uint8_t *)ctx->Eip;
  if (ip[0] == 0x66) {   /* operand-size prefix: 16-bit */
    width = 2;
    ip++;
    length = 1;
  }
  op = ip[0];
  switch (op) {
  case 0xe4: case 0xe5: case 0xe6: case 0xe7:   /* in/out with an 8-bit immediate port */
    port = ip[1];
    length += 2;
    break;
  case 0xec: case 0xed: case 0xee: case 0xef:   /* in/out with the port in DX */
    port = (uint16_t)ctx->Edx;
    length += 1;
    break;
  default:
    /* some other privileged instruction (hlt, cli, ...): not ours */
    if (InterlockedIncrement(&g_trap_logged) <= 8) {
      hook_log("trap: privileged instruction %02x %02x at %08lx is not in/out, passed on\n",
               ip[0],ip[1],(unsigned long)ctx->Eip);
    }
    return EXCEPTION_CONTINUE_SEARCH;
  }
  if ((op & 1) == 0) {
    width = 1;   /* e4 e6 ec ee: AL */
  }
  is_out = (op & 2) != 0;   /* e6 e7 ee ef */
  if (InterlockedIncrement(&g_trap_count) == 1) {
    hook_log("trap: first in/out trapped at %08lx (thread %lu): the port trap works\n",
             (unsigned long)ctx->Eip,(unsigned long)GetCurrentThreadId());
  }
  if (is_out) {
    value = ctx->Eax;
    if (width == 1) value &= 0xff;
    else if (width == 2) value &= 0xffff;
    io_board_out(port,value,width);
  }
  else {
    value = io_board_in(port,width);
    if (width == 1) ctx->Eax = (ctx->Eax & 0xffffff00) | (value & 0xff);
    else if (width == 2) ctx->Eax = (ctx->Eax & 0xffff0000) | (value & 0xffff);
    else ctx->Eax = value;
  }
  ctx->Eip += length;
  return EXCEPTION_CONTINUE_EXECUTION;
}

/* ---- import table hooks ---- */

/* Replaces the EXE's import of dll!name with hook. Returns the original pointer, or NULL
   when the EXE does not import it. */
static void *hook_import(const char *dll,const char *name,void *hook)
{
  uint8_t *base = (uint8_t *)GetModuleHandleA(NULL);
  IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
  IMAGE_DATA_DIRECTORY *dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  IMAGE_IMPORT_DESCRIPTOR *desc;
  HMODULE module = GetModuleHandleA(dll);
  void *resolved = (module != NULL) ? (void *)GetProcAddress(module,name) : NULL;
  void *original = NULL;
  DWORD old;

  if (dir->VirtualAddress == 0) {
    return NULL;
  }
  for (desc = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir->VirtualAddress); desc->Name != 0; desc++) {
    IMAGE_THUNK_DATA *iat = (IMAGE_THUNK_DATA *)(base + desc->FirstThunk);
    IMAGE_THUNK_DATA *names = (desc->OriginalFirstThunk != 0)
                                ? (IMAGE_THUNK_DATA *)(base + desc->OriginalFirstThunk) : NULL;
    int i;

    if (lstrcmpiA((const char *)(base + desc->Name),dll) != 0) {
      continue;
    }
    for (i = 0; iat[i].u1.Function != 0; i++) {
      int match = 0;

      if (names != NULL && names[i].u1.AddressOfData != 0 &&
          !(names[i].u1.Ordinal & IMAGE_ORDINAL_FLAG32)) {
        IMAGE_IMPORT_BY_NAME *by_name = (IMAGE_IMPORT_BY_NAME *)(base + names[i].u1.AddressOfData);
        match = strcmp((const char *)by_name->Name,name) == 0;
      }
      else if (names == NULL) {
        /* no name table (bound-style imports): compare what the loader resolved */
        match = resolved != NULL && (void *)iat[i].u1.Function == resolved;
      }
      if (match && VirtualProtect(&iat[i],sizeof(iat[i]),PAGE_READWRITE,&old)) {
        original = (void *)iat[i].u1.Function;
        iat[i].u1.Function = (DWORD)hook;
        VirtualProtect(&iat[i],sizeof(iat[i]),old,&old);
      }
    }
  }
  hook_log("hook: %s!%s %s\n",dll,name,original != NULL ? "hooked" : "not imported by the EXE");
  return original;
}

/* -- files -- */

static HANDLE (WINAPI *real_CreateFileA)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
static volatile LONG g_open_fail_logged;
static volatile LONG g_overlapped_logged;
static int g_trace;

static int ends_with_nocase(const char *s,const char *tail)
{
  size_t a = strlen(s), b = strlen(tail);

  return a >= b && lstrcmpiA(s + a - b,tail) == 0;
}

static HANDLE WINAPI hook_CreateFileA(LPCSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
                                      DWORD disposition,DWORD flags,HANDLE template_file)
{
  HANDLE h;
  DWORD err;

  if (name != NULL && ends_with_nocase(name,"\\giveio")) {
    /* The game only keeps this handle as proof that GIVEIO.SYS granted port access, and
       closes it on exit: any valid handle will do. */
    h = real_CreateFileA("NUL",GENERIC_READ,FILE_SHARE_READ | FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL,NULL);
    hook_log("giveio: CreateFileA(\"%s\") -> dummy handle %p (no driver needed)\n",name,(void *)h);
    return h;
  }
  if (flags & FILE_FLAG_OVERLAPPED) {
    /* The game's file reader (packs and AUDIO\*.AUD) opens with FILE_FLAG_OVERLAPPED |
       READONLY (0x40000001) and waits on the OVERLAPPED event; on current Windows a read
       at the end of an .AUD never completes. Without the flag the same ReadFile calls,
       still given the OVERLAPPED structure for the offset, finish synchronously. */
    flags &= ~FILE_FLAG_OVERLAPPED;
    if (InterlockedIncrement(&g_overlapped_logged) <= 4) {
      hook_log("file: FILE_FLAG_OVERLAPPED removed from the open of %s\n",name);
    }
  }
  h = real_CreateFileA(name,access,share,sa,disposition,flags,template_file);
  if (h == INVALID_HANDLE_VALUE) {
    err = GetLastError();
    if (InterlockedIncrement(&g_open_fail_logged) <= 200) {
      hook_log("file: cannot open %s (error %lu)\n",name != NULL ? name : "(null)",(unsigned long)err);
    }
    SetLastError(err);
  }
  else if (g_trace) {
    hook_log("file: open %s\n",name);
  }
  return h;
}

/* -- the GIVEIO.SYS service install: never needed, and never allowed to change the system -- */

static BOOL (WINAPI *real_CopyFileA)(LPCSTR,LPCSTR,BOOL);

static SC_HANDLE WINAPI hook_OpenSCManagerA(LPCSTR machine,LPCSTR database,DWORD access)
{
  (void)machine; (void)database; (void)access;
  hook_log("giveio: OpenSCManagerA refused (the driver is not installed by the hook)\n");
  SetLastError(ERROR_ACCESS_DENIED);
  return NULL;
}

static SC_HANDLE WINAPI hook_CreateServiceA(SC_HANDLE scm,LPCSTR name,LPCSTR display,DWORD access,
                                            DWORD type,DWORD start,DWORD error,LPCSTR path,LPCSTR group,
                                            LPDWORD tag,LPCSTR deps,LPCSTR user,LPCSTR password)
{
  (void)scm; (void)display; (void)access; (void)type; (void)start; (void)error; (void)group;
  (void)tag; (void)deps; (void)user; (void)password;
  hook_log("giveio: CreateServiceA(%s, %s) refused\n",name != NULL ? name : "",path != NULL ? path : "");
  SetLastError(ERROR_ACCESS_DENIED);
  return NULL;
}

static SC_HANDLE WINAPI hook_OpenServiceA(SC_HANDLE scm,LPCSTR name,DWORD access)
{
  (void)scm; (void)access;
  hook_log("giveio: OpenServiceA(%s) refused\n",name != NULL ? name : "");
  SetLastError(ERROR_ACCESS_DENIED);
  return NULL;
}

static BOOL WINAPI hook_StartServiceA(SC_HANDLE service,DWORD argc,LPCSTR *argv)
{
  (void)service; (void)argc; (void)argv;
  hook_log("giveio: StartServiceA refused\n");
  SetLastError(ERROR_ACCESS_DENIED);
  return FALSE;
}

static BOOL WINAPI hook_CopyFileA(LPCSTR from,LPCSTR to,BOOL fail_if_exists)
{
  if ((from != NULL && ends_with_nocase(from,"GIVEIO.SYS")) ||
      (to != NULL && ends_with_nocase(to,"GIVEIO.SYS"))) {
    hook_log("giveio: CopyFileA(%s -> %s) refused\n",from != NULL ? from : "",to != NULL ? to : "");
    SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
  }
  return real_CopyFileA(from,to,fail_if_exists);
}

/* -- message boxes -- */

static int (WINAPI *real_MessageBoxA)(HWND,LPCSTR,LPCSTR,UINT);

static int WINAPI hook_MessageBoxA(HWND hwnd,LPCSTR text,LPCSTR caption,UINT type)
{
  hook_log("MessageBoxA: [%s] %s\n",caption != NULL ? caption : "",text != NULL ? text : "");
  if (script_active() || cfg_int("PIU_HOOK_NO_MSGBOX",0)) {
    return IDOK;
  }
  return real_MessageBoxA(hwnd,text,caption,type);
}

/* -- frames -- */

static BOOL (WINAPI *real_SwapBuffers)(HDC);

static BOOL WINAPI hook_SwapBuffers(HDC dc)
{
  LONG frame = InterlockedIncrement(&g_frames);

  if (frame == 1) {
    hook_log("frame: first SwapBuffers (the game is drawing)\n");
  }
  script_frame(dc);
  return real_SwapBuffers(dc);
}

/* -- window -- */

static HWND (WINAPI *real_FindWindowA)(LPCSTR,LPCSTR);
static HWND (WINAPI *real_CreateWindowExA)(DWORD,LPCSTR,LPCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID);
static int (WINAPI *real_GetSystemMetrics)(int);
static BOOL (WINAPI *real_SetWindowPos)(HWND,HWND,int,int,int,int,UINT);
static int (WINAPI *real_ShowCursor)(BOOL);
static LONG (WINAPI *real_ChangeDisplaySettingsA)(DEVMODEA *,DWORD);
static BOOL (WINAPI *real_SetForegroundWindow)(HWND);
static HWND (WINAPI *real_SetFocus)(HWND);
static BOOL (WINAPI *real_ShowWindow)(HWND,int);

static int g_windowed, g_window_w = 640, g_window_h = 480;
static int g_hide_taskbar;
static int g_no_focus;

static HWND WINAPI hook_FindWindowA(LPCSTR class_name,LPCSTR title)
{
  /* The game hides the taskbar (ShowWindow(FindWindowA("Shell_TrayWnd"),SW_HIDE)) and
     shows it again on a clean exit only: a killed or crashed game would leave the desktop
     without one. ShowWindow(NULL,...) does nothing. */
  if (!g_hide_taskbar && class_name != NULL && !IS_INTRESOURCE(class_name) &&
      strcmp(class_name,"Shell_TrayWnd") == 0) {
    return NULL;
  }
  return real_FindWindowA(class_name,title);
}

static HWND WINAPI hook_CreateWindowExA(DWORD ex_style,LPCSTR class_name,LPCSTR title,DWORD style,
                                        int x,int y,int w,int h,HWND parent,HMENU menu,
                                        HINSTANCE instance,LPVOID param)
{
  HWND hwnd;
  int top_level = (parent == NULL) && !(style & WS_CHILD);

  if (g_windowed && top_level && g_game_hwnd == NULL) {
    RECT r = {0,0,g_window_w,g_window_h};

    style = (style & ~WS_POPUP) | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    ex_style = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
    AdjustWindowRectEx(&r,style,FALSE,ex_style);
    x = 40;
    y = 40;
    w = r.right - r.left;
    h = r.bottom - r.top;
  }
  if (g_no_focus && top_level) {
    ex_style |= WS_EX_NOACTIVATE;
  }
  hwnd = real_CreateWindowExA(ex_style,class_name,title,style,x,y,w,h,parent,menu,instance,param);
  if (top_level && g_game_hwnd == NULL && hwnd != NULL) {
    g_game_hwnd = hwnd;
    hook_log("window: created %p \"%s\" %dx%d style %08lx%s\n",(void *)hwnd,title != NULL ? title : "",
             w,h,(unsigned long)style,g_windowed ? " (PIU_WINDOWED)" : "");
  }
  return hwnd;
}

static int WINAPI hook_GetSystemMetrics(int index)
{
  /* in its default borderless mode the game sizes the window from the screen size */
  if (g_windowed && index == SM_CXSCREEN) return g_window_w;
  if (g_windowed && index == SM_CYSCREEN) return g_window_h;
  return real_GetSystemMetrics(index);
}

static BOOL WINAPI hook_SetWindowPos(HWND hwnd,HWND after,int x,int y,int w,int h,UINT flags)
{
  if ((g_windowed || g_no_focus) && after == HWND_TOPMOST) {
    return TRUE;   /* SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE) */
  }
  return real_SetWindowPos(hwnd,after,x,y,w,h,flags);
}

static int WINAPI hook_ShowCursor(BOOL show)
{
  if (g_windowed) {
    return show ? 0 : -1;
  }
  return real_ShowCursor(show);
}

static LONG WINAPI hook_ChangeDisplaySettingsA(DEVMODEA *mode,DWORD flags)
{
  if (g_windowed) {
    return DISP_CHANGE_SUCCESSFUL;
  }
  return real_ChangeDisplaySettingsA(mode,flags);
}

static BOOL WINAPI hook_SetForegroundWindow(HWND hwnd)
{
  if (g_no_focus) {
    return TRUE;
  }
  return real_SetForegroundWindow(hwnd);
}

static HWND WINAPI hook_SetFocus(HWND hwnd)
{
  if (g_no_focus) {
    return NULL;
  }
  return real_SetFocus(hwnd);
}

static BOOL WINAPI hook_ShowWindow(HWND hwnd,int cmd)
{
  if (g_no_focus && hwnd != NULL && hwnd == g_game_hwnd && cmd == SW_SHOW) {
    cmd = SW_SHOWNA;
  }
  return real_ShowWindow(hwnd,cmd);
}

/* ---- start ---- */

/* andamiro_mk5 exported this name so a game could be bound against the library */
void andamiro_mk5(void) {}

static void install(void)
{
  char exe[MAX_PATH];
  const char *v;

  g_start_tick = GetTickCount();
  cfg_load();
  log_open();
  GetModuleFileNameA(NULL,exe,sizeof(exe));
  hook_log("piu mk5 hook loaded into %s (built " __DATE__ " " __TIME__ ")\n",exe);
  if (cfg_int("PIU_HOOK_DISABLE",0)) {
    hook_log("PIU_HOOK_DISABLE is set: nothing hooked, dsound proxy only\n");
    return;
  }
  g_trace = cfg_int("PIU_HOOK_TRACE",0);
  g_hide_taskbar = cfg_int("PIU_HIDE_TASKBAR",0);
  g_no_focus = cfg_int("PIU_NO_FOCUS",0);
  v = cfg_get("PIU_WINDOWED");
  if (v != NULL && strcmp(v,"0") != 0) {
    g_windowed = 1;
    if (sscanf(v,"%dx%d",&g_window_w,&g_window_h) != 2 || g_window_w < 64 || g_window_h < 64) {
      g_window_w = 640;
      g_window_h = 480;
    }
  }

  io_board_init();
  keys_init();
  script_init();
  AddVectoredExceptionHandler(1,port_trap);
  hook_log("trap: vectored handler installed for privileged in/out\n");

  real_CreateFileA = hook_import("KERNEL32.dll","CreateFileA",hook_CreateFileA);
  real_CopyFileA = hook_import("KERNEL32.dll","CopyFileA",hook_CopyFileA);
  hook_import("ADVAPI32.dll","OpenSCManagerA",hook_OpenSCManagerA);
  hook_import("ADVAPI32.dll","CreateServiceA",hook_CreateServiceA);
  hook_import("ADVAPI32.dll","OpenServiceA",hook_OpenServiceA);
  hook_import("ADVAPI32.dll","StartServiceA",hook_StartServiceA);
  real_MessageBoxA = hook_import("USER32.dll","MessageBoxA",hook_MessageBoxA);
  real_SwapBuffers = hook_import("GDI32.dll","SwapBuffers",hook_SwapBuffers);
  real_FindWindowA = hook_import("USER32.dll","FindWindowA",hook_FindWindowA);
  real_CreateWindowExA = hook_import("USER32.dll","CreateWindowExA",hook_CreateWindowExA);
  real_GetSystemMetrics = hook_import("USER32.dll","GetSystemMetrics",hook_GetSystemMetrics);
  real_SetWindowPos = hook_import("USER32.dll","SetWindowPos",hook_SetWindowPos);
  real_ShowCursor = hook_import("USER32.dll","ShowCursor",hook_ShowCursor);
  real_ChangeDisplaySettingsA = hook_import("USER32.dll","ChangeDisplaySettingsA",hook_ChangeDisplaySettingsA);
  real_SetForegroundWindow = hook_import("USER32.dll","SetForegroundWindow",hook_SetForegroundWindow);
  real_SetFocus = hook_import("USER32.dll","SetFocus",hook_SetFocus);
  real_ShowWindow = hook_import("USER32.dll","ShowWindow",hook_ShowWindow);
  /* an import the EXE does not have leaves its real_ pointer NULL: point those at the API
     so a hook reached some other way still works */
  if (real_CreateFileA == NULL) real_CreateFileA = CreateFileA;
  if (real_CopyFileA == NULL) real_CopyFileA = CopyFileA;
  if (real_MessageBoxA == NULL) real_MessageBoxA = MessageBoxA;
  if (real_SwapBuffers == NULL) real_SwapBuffers = SwapBuffers;
  if (real_FindWindowA == NULL) real_FindWindowA = FindWindowA;
  if (real_CreateWindowExA == NULL) real_CreateWindowExA = CreateWindowExA;
  if (real_GetSystemMetrics == NULL) real_GetSystemMetrics = GetSystemMetrics;
  if (real_SetWindowPos == NULL) real_SetWindowPos = SetWindowPos;
  if (real_ShowCursor == NULL) real_ShowCursor = ShowCursor;
  if (real_ChangeDisplaySettingsA == NULL) real_ChangeDisplaySettingsA = ChangeDisplaySettingsA;
  if (real_SetForegroundWindow == NULL) real_SetForegroundWindow = SetForegroundWindow;
  if (real_SetFocus == NULL) real_SetFocus = SetFocus;
  if (real_ShowWindow == NULL) real_ShowWindow = ShowWindow;
  g_installed = 1;

  CloseHandle(CreateThread(NULL,0,stats_thread,NULL,0,NULL));
}

BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
  (void)reserved;
  if (reason == DLL_PROCESS_ATTACH) {
    g_self = instance;
    DisableThreadLibraryCalls(instance);
    dsound_proxy_init();
    install();
  }
  else if (reason == DLL_PROCESS_DETACH) {
    if (g_log != NULL) {
      if (g_installed) io_board_log_stats("exit");
      hook_log("process exits\n");
    }
  }
  return TRUE;
}
