/* hook.h: shared declarations of the MK5 hook DLL (tools/hooks).
   See README.md for what the DLL does and where the code comes from. */
#ifndef PIU_HOOK_H
#define PIU_HOOK_H

#include <stdint.h>
#include <windows.h>

/* ---- configuration: environment variable, else NAME=value in piuhook.cfg ---- */
const char *cfg_get(const char *name);            /* NULL when not set */
int cfg_int(const char *name,int def);
void cfg_exe_path(char *out,size_t size,const char *file);   /* <EXE folder>\file */

/* ---- log ---- */
void hook_log(const char *fmt,...) __attribute__((format(printf,1,2)));
DWORD hook_ms(void);                               /* ms since the DLL loaded */
extern volatile LONG g_frames;                     /* SwapBuffers calls */
extern HWND g_game_hwnd;                           /* first window the EXE created */

/* ---- emulated I/O board (io_board.c) ---- */
enum { IO_PANEL_UL, IO_PANEL_UR, IO_PANEL_CN, IO_PANEL_DL, IO_PANEL_DR, IO_PANEL_COUNT };
enum { IO_BUTTON_TEST, IO_BUTTON_SERVICE, IO_BUTTON_CLEAR, IO_BUTTON_COIN1, IO_BUTTON_COIN2,
       IO_BUTTON_COUNT };

void io_board_init(void);
uint32_t io_board_in(uint16_t port,int width);              /* width in bytes: 1, 2, 4 */
void io_board_out(uint16_t port,uint32_t value,int width);
uint16_t io_board_latch(uint16_t port);
void io_board_set_panel(int player,int panel,unsigned sensors);
void io_board_set_button(int button,int down);
void io_board_release_all(void);
void io_board_log_stats(const char *why);

/* ---- keyboard (keys.c) ---- */
void keys_init(void);
void keys_script_set(unsigned vk,int down);
void keys_poll(uint8_t panels[2][IO_PANEL_COUNT],uint8_t buttons[IO_BUTTON_COUNT]);

/* ---- scenario scripts (script.c) ---- */
void script_init(void);
void script_frame(HDC dc);                         /* from the SwapBuffers hook, before the swap */
int script_active(void);

/* ---- dsound proxy (dsound_proxy.c) ---- */
void dsound_proxy_init(void);

#endif
