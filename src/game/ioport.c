/* ioport.c: GIVEIO.SYS driver and port I/O primitives
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "io_emu.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_Cannot_Install_GIVEIO_SYS_Driver[58] = "Cannot Install GIVEIO.SYS Drivers\nPlease Check Your Code.";  /* 0x004415dc string */
static char lpCaption_00441618[4] = "PIU";  /* 0x00441618 char[4] */
static char g_str_giveio[7] = "giveio";  /* 0x0044161c string */
static char g_str_GIVEIO_SYS[11] = "GIVEIO.SYS";  /* 0x00441624 string */
static char g_str__GIVEIO_SYS[12] = "\\GIVEIO.SYS";  /* 0x00441630 string */
static char g_str_____giveio[11] = "\\\\.\\giveio";  /* 0x0044163c string */
static HANDLE g_giveio_handle;

/* 0x0041c9e0 install_giveio_driver, 0x0041cab0 start_giveio_service: rebuild:
   not needed, the port I/O is emulated (io_emu.c) and open_giveio_device
   loads no driver. The original copied GIVEIO.SYS into the system directory
   (GetSystemDirectoryA + "\\GIVEIO.SYS", CopyFileA when _access says it is
   missing), created the "giveio" kernel service with CreateServiceA (a
   message box "Cannot Install GIVEIO.SYS Driver" on failure, except when it
   already exists), and started it with OpenServiceA/StartServiceA, installing
   it first when the service did not exist. */

/* PIU_ORIGINAL is defined by the matching build (tools/match/build.sh): the functions below then have the original bodies, written from
   the decompilation and checked byte for byte against PIU32.EXE. The port build (without it) keeps the rebuild's versions, which cannot
   run the original: it has no GIVEIO driver and x86 in/out is a privileged instruction outside the arcade hardware. */
#ifdef PIU_ORIGINAL
#include <conio.h>
#pragma intrinsic(_outp,_outpw,_inpw)

#include <io.h>

/* 0x0041c9e0 */
int install_giveio_driver(void)
{
  UINT path_len;
  int access_result;
  BOOL copied;
  SC_HANDLE sc_handle;
  DWORD last_error;
  CHAR driver_path [80];
  
  path_len = GetSystemDirectoryA(driver_path,0x37);
  if (path_len == 0) {
    return 0;
  }
  lstrcatA(driver_path,g_str__GIVEIO_SYS);
  access_result = access(driver_path,0);
  if ((access_result != 0) && (copied = CopyFileA(g_str_GIVEIO_SYS,driver_path,0), copied == 0)) {
    return 0;
  }
  sc_handle = OpenSCManagerA((LPCSTR)0x0,(LPCSTR)0x0,0xf003f);
  sc_handle = CreateServiceA(sc_handle,g_str_giveio,g_str_giveio,0xf01ff,1,3,1,driver_path,
                          (LPCSTR)0x0,(LPDWORD)0x0,(LPCSTR)0x0,(LPCSTR)0x0,(LPCSTR)0x0);
  if (sc_handle == (SC_HANDLE)0x0) {
    last_error = GetLastError();
    if (last_error == 0x431) {
      return 1;
    }
    MessageBoxA((HWND)0x0,g_str_Cannot_Install_GIVEIO_SYS_Driver,lpCaption_00441618,0);
  }
  CloseServiceHandle(sc_handle);
  return 1;
}

/* 0x0041cab0 */
int start_giveio_service(void)
{
  SC_HANDLE hSCManager;
  SC_HANDLE hService;
  DWORD e;

  hSCManager = OpenSCManagerA((LPCSTR)0x0,(LPCSTR)0x0,0xf003f);
  if (hSCManager == (SC_HANDLE)0x0 && GetLastError() == 5) return 0;
retry:
  hService = OpenServiceA(hSCManager,g_str_giveio,0xf01ff);
  if (hService == (SC_HANDLE)0x0) {
    e = GetLastError();
    if (e == 5 || e == 0x7b) return 0;
    if (e != 0x424) goto retry;
    if (install_giveio_driver()) goto retry;
    return;   /* no value: the original leaves install_giveio_driver's result (0) in eax */
  }
  if (StartServiceA(hService,0,(LPCSTR *)0x0) == 0 && GetLastError() != 0x420) return 0;
  CloseServiceHandle(hService);
  return 1;
}

/* 0x0041cb50 */
int open_giveio_device(void)
{
  g_giveio_handle =
       CreateFileA(g_str_____giveio,0x80000000,0,(LPSECURITY_ATTRIBUTES)0x0,3,0x80,(HANDLE)0x0);
  if (g_giveio_handle == (HANDLE)0xffffffff) {
    start_giveio_service();
    g_giveio_handle =
         CreateFileA(g_str_____giveio,0x80000000,0,(LPSECURITY_ATTRIBUTES)0x0,3,0x80,
                     (HANDLE)0x0);
    if (g_giveio_handle == (HANDLE)0xffffffff) {
      return 0;
    }
  }
  return 1;
}

/* 0x0041cbb0 */
void port_out_byte(ushort port,byte value)
{
  _outp(port,value);
  return;
}

/* 0x0041cbc0 */
ushort port_in_word(ushort port)
{
  ushort port_value;
  
  __asm {
    mov dx,port
    in ax,dx
    mov port_value,ax
  }
  return port_value;
}

/* 0x0041cbe0 */
void port_out_word(ushort port,ushort value)
{
  _outpw(port,value);
  return;
}
#else
/* 0x0041cb50 */
/* The original opens \\.\giveio (installing and starting the GIVEIO.SYS
   kernel driver if needed) to get user-mode port access; WinMain refuses to
   start without it. The rebuild has no port hardware (see port_in_word), so it
   reports success and loads no driver. */
int open_giveio_device(void)
{
  return 1;
}

/* Port I/O. The original executes x86 in/out on the arcade I/O board (ports
   0x2a0-0x2ae, POST display 0x80; see FINDINGS.md). The rebuild routes them
   to io_emu.c, which models the board: pad sensors and buttons, the EEPROM,
   lamps and coin counters. */
/* 0x0041cbb0 */
void port_out_byte(ushort port,byte value)
{
  io_emu_out(port,value);
  return;
}

/* 0x0041cbc0 */
ushort port_in_word(ushort port)
{
  return io_emu_in(port);
}

/* 0x0041cbe0 */
void port_out_word(ushort port,ushort value)
{
  io_emu_out(port,value);
  return;
}
#endif
