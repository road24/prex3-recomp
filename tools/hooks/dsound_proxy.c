/* dsound_proxy.c: the exports of dsound.dll, passed on to the system's dsound.dll.

   PIU32.EXE imports DSOUND.dll by ordinal only (ordinal 1, DirectSoundCreate), so a DLL
   with this name next to the EXE is loaded before WinMain runs; that is how the hooks get
   in (same idea as mk5-loader, which renames an ASI loader to dsound.dll). Every export
   of the real DLL is passed on, because other system components in the process (quartz,
   the DirectShow sound renderer) find this module by name too.

   The real DLL is loaded on the first call, not in DllMain (no LoadLibrary under the
   loader lock). */
#include "hook.h"

#define PROXY_COUNT 12

static const char *const g_names[PROXY_COUNT] = {
  "DirectSoundCreate", "DirectSoundEnumerateA", "DirectSoundEnumerateW", "DllCanUnloadNow",
  "DllGetClassObject", "DirectSoundCaptureCreate", "DirectSoundCaptureEnumerateA",
  "DirectSoundCaptureEnumerateW", "GetDeviceID", "DirectSoundFullDuplexCreate",
  "DirectSoundCreate8", "DirectSoundCaptureCreate8"};

/* what a call returns when the system DLL or the export is missing: an error HRESULT,
   with the callee-cleans-stack size of each function */
#define DSERR_NODRIVER 0x88780078
static HRESULT __stdcall fail0(void) { return S_FALSE; }
static HRESULT __stdcall fail8(void *a,void *b) { (void)a; (void)b; return DSERR_NODRIVER; }
static HRESULT __stdcall fail12(void *a,void *b,void *c) { (void)a; (void)b; (void)c; return DSERR_NODRIVER; }
static HRESULT __stdcall fail40(void *a,void *b,void *c,void *d,void *e,void *f,void *g,void *h,void *i,void *j)
{ (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i; (void)j; return DSERR_NODRIVER; }

static void *const g_fallback[PROXY_COUNT] = {
  fail12, fail8, fail8, fail0, fail12, fail12, fail8, fail8, fail8, fail40, fail12, fail12};

static void *g_target[PROXY_COUNT];
static HMODULE g_real;
static CRITICAL_SECTION g_lock;

void dsound_proxy_init(void)
{
  InitializeCriticalSection(&g_lock);
}

/* called by the stubs below; returns the address to jump to */
void *__cdecl proxy_resolve(unsigned index)
{
  void *target;
  char path[MAX_PATH + 16];
  UINT n;

  target = g_target[index];
  if (target != NULL) {
    return target;
  }
  EnterCriticalSection(&g_lock);
  if (g_real == NULL) {
    /* a 32-bit process gets SysWOW64 here on 64-bit Windows */
    n = GetSystemDirectoryA(path,MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
      lstrcatA(path,"\\dsound.dll");
      g_real = LoadLibraryA(path);
      hook_log("dsound proxy: %s %s\n",path,g_real != NULL ? "loaded" : "NOT loaded");
    }
  }
  target = (g_real != NULL) ? (void *)GetProcAddress(g_real,g_names[index]) : NULL;
  if (target == NULL) {
    hook_log("dsound proxy: %s is not available, calls fail\n",g_names[index]);
    target = g_fallback[index];
  }
  else {
    hook_log("dsound proxy: %s -> system dsound.dll\n",g_names[index]);
  }
  g_target[index] = target;
  LeaveCriticalSection(&g_lock);
  return target;
}

/* One stub per export: the arguments stay where the caller put them and the real
   function returns straight to the caller. */
#define STUB(n) \
  __asm__(".text\n.globl _proxy_stub_" #n "\n_proxy_stub_" #n ":\n" \
          "  pushl $" #n "\n  call _proxy_resolve\n  addl $4,%esp\n  jmp *%eax\n");
STUB(0) STUB(1) STUB(2) STUB(3) STUB(4) STUB(5) STUB(6) STUB(7) STUB(8) STUB(9) STUB(10) STUB(11)
