/* io_emu.h: emulated MK5 I/O board behind the port functions (see io_emu.c) */
#ifndef IO_EMU_H
#define IO_EMU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

enum {
  IO_PANEL_UL,   /* port bit 0, sensor group 0 */
  IO_PANEL_UR,   /* bit 1 */
  IO_PANEL_CN,   /* bit 2 */
  IO_PANEL_DL,   /* bit 3 */
  IO_PANEL_DR,   /* bit 4 */
  IO_PANEL_COUNT
};

enum {
  IO_BUTTON_TEST,     /* 0x2a4 bit 0x0200 */
  IO_BUTTON_SERVICE,  /* 0x2a4 bit 0x4000 */
  IO_BUTTON_CLEAR,    /* 0x2a4 bit 0x8000 */
  IO_BUTTON_COIN1,    /* 0x2a4 bit 0x0400 */
  IO_BUTTON_COIN2,    /* 0x2a6 bit 0x0400 */
  IO_BUTTON_COUNT
};

/* Inputs (any thread). sensors: which of the panel's 4 sensors are pressed
   (bit n = scan phase n), 0 = released, 0xf = whole panel. */
void io_emu_set_panel(int player,int panel,unsigned sensors);
void io_emu_set_button(int button,int down);
void io_emu_release_all(void);

/* Keyboard play (rebuild only): main_window_proc passes WM_KEYDOWN/WM_KEYUP
   here. The keys are the ones the original's window procedure already
   decodes into its unused g_kb_p1/p2_step_pressed arrays: P1 Q E S Z C, P2
   Home PgUp Clear End PgDn (also the numpad digits 7 9 5 1 3 with NumLock
   on), for UL UR CN DL DR. F5/F6 also press the coin switches. Returns 1
   when the key is one of these. */
int io_emu_key(unsigned vk,int down);
void io_emu_release_keys(void);   /* on focus loss, so no key stays down */

/* Outputs the game drives: the last word written to a port (lamps and coin
   counters on 0x2a0/0x2a2, POST code on 0x80). */
uint16_t io_emu_port_latch(uint16_t port);

/* Port access, called by port_in_word/port_out_byte/port_out_word. */
uint16_t io_emu_in(uint16_t port);
void io_emu_out(uint16_t port,uint16_t value);

#ifdef __cplusplus
}
#endif

#endif
