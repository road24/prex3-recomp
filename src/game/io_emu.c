/* io_emu.c: the MK5 I/O board as the game sees it through ports (rebuild).

   The original reads and writes the board with x86 in/out (ports in
   FINDINGS.md, "Arcade I/O" and "Arcade input and lights"). Here each port
   access sets or clears the bits the board would return:

     0x2a4 in   P1 panel sensors, bits 0-4 = UL UR CN DL DR, for the scan phase
                selected by the low 2 bits last written to 0x2a0; buttons TEST
                0x200, COIN1 0x400, SERVICE 0x4000, CLEAR 0x8000. Active low.
     0x2a6 in   P2 panel sensors (phase from 0x2a2); COIN2 0x400. Active low.
     0x2ac in   bit 0 = EEPROM data out
     0x2aa in   lockchip data: all ones (no chip; see lockchip.c)
     0x2ae out  EEPROM pins: bit 0 chip select, bit 1 clock, bit 2 data in
                (the lockchip pins share this port)
     0x2a0/0x2a2 out  scan phase, panel lamps, coin counters (latched)
     0x80  out  POST code (latched)

   The EEPROM is a 93C86 (16-bit words, 10 address bits) emulated at the pin
   level and kept in eeprom.bin (on the VFS user mount). The state machine follows mk5-loader's iohook
   (c) 2019 ROAD24, MIT license, including its timing of the busy/ready bit
   after a write, which the game polls.

   Inputs come from io_emu_set_panel/io_emu_set_button (the automation driver,
   autotest.c) and io_emu_key (the keyboard, from main_window_proc); a panel
   reads as pressed when either source presses it. */
#include <stdio.h>
#include <string.h>

#include "io_emu.h"
#include "vfs.h"

/* ---- inputs ---- */

static volatile uint8_t g_panel_sensors[2][IO_PANEL_COUNT];
static volatile uint8_t g_buttons[IO_BUTTON_COUNT];
static volatile uint8_t g_key_panels[2][IO_PANEL_COUNT];
static volatile uint8_t g_key_coin[2];   /* F5/F6 */
static uint16_t g_latch[0x400];

static const struct { uint8_t vk, player, panel; } g_key_map[] = {
  {'Q',0,IO_PANEL_UL}, {'E',0,IO_PANEL_UR}, {'S',0,IO_PANEL_CN},
  {'Z',0,IO_PANEL_DL}, {'C',0,IO_PANEL_DR},
  {0x24,1,IO_PANEL_UL}, {0x21,1,IO_PANEL_UR}, {0x0c,1,IO_PANEL_CN},   /* Home PgUp Clear */
  {0x23,1,IO_PANEL_DL}, {0x22,1,IO_PANEL_DR},                         /* End PgDn */
  {0x67,1,IO_PANEL_UL}, {0x69,1,IO_PANEL_UR}, {0x65,1,IO_PANEL_CN},   /* numpad 7 9 5 */
  {0x61,1,IO_PANEL_DL}, {0x63,1,IO_PANEL_DR},                         /* numpad 1 3 */
};

int io_emu_key(unsigned vk,int down)
{
  size_t i;

  /* The original maps F5/F6 to the GI_COIN/GI_COIN2 input bits, which only
     the I/O test screen shows; coins are counted from the coin switches
     (poll_coin1_switch/poll_coin2_switch). Here they also press the switches. */
  if (vk == 0x74 || vk == 0x75) {
    g_key_coin[vk - 0x74] = (uint8_t)(down != 0);
    return 1;
  }
  for (i = 0; i < sizeof(g_key_map) / sizeof(g_key_map[0]); i++) {
    if (g_key_map[i].vk == vk) {
      g_key_panels[g_key_map[i].player][g_key_map[i].panel] = (uint8_t)(down != 0);
      return 1;
    }
  }
  return 0;
}

void io_emu_release_keys(void)
{
  memset((void *)g_key_panels,0,sizeof(g_key_panels));
  memset((void *)g_key_coin,0,sizeof(g_key_coin));
}

void io_emu_set_panel(int player,int panel,unsigned sensors)
{
  if ((player == 0 || player == 1) && panel >= 0 && panel < IO_PANEL_COUNT) {
    g_panel_sensors[player][panel] = (uint8_t)(sensors & 0xf);
  }
}

void io_emu_set_button(int button,int down)
{
  if (button >= 0 && button < IO_BUTTON_COUNT) {
    g_buttons[button] = (uint8_t)(down != 0);
  }
}

void io_emu_release_all(void)
{
  memset((void *)g_panel_sensors,0,sizeof(g_panel_sensors));
  memset((void *)g_buttons,0,sizeof(g_buttons));
}

uint16_t io_emu_port_latch(uint16_t port)
{
  return g_latch[port & 0x3ff];
}

static uint16_t pad_word(int player)
{
  unsigned phase = g_latch[player == 0 ? 0x2a0 : 0x2a2] & 3;
  uint16_t word = 0xffff;
  int panel;

  for (panel = 0; panel < IO_PANEL_COUNT; panel++) {
    if ((g_panel_sensors[player][panel] & (1u << phase)) || g_key_panels[player][panel]) {
      word &= (uint16_t)~(1u << panel);
    }
  }
  return word;
}

/* ---- EEPROM (93C86) ---- */

enum {
  EEPROM_IDLE,
  EEPROM_READING_OPCODE,
  EEPROM_READING_ADDRESS,
  EEPROM_SENDING_DATA,     /* READ: data goes out on dout */
  EEPROM_RECEIVING_DATA,   /* WRITE: data comes in on din */
  EEPROM_WRITING_MEMORY    /* busy, then ready on dout */
};

#define EEPROM_OPCODE_EXTENDED 0
#define EEPROM_OPCODE_WRITE    1
#define EEPROM_OPCODE_READ     2
#define EEPROM_EXT_EWEN 0x300
#define EEPROM_EXT_EWDS 0x000
#define EEPROM_FILE "/save/eeprom.bin"

static struct {
  int loaded;
  int state;
  uint8_t cs, clk, din, dout;
  uint8_t opcode;
  uint16_t address;
  uint16_t data;
  unsigned bitcount;
  uint8_t locked;
  uint16_t memory[2048];
} g_eeprom;

static void eeprom_load(void)
{
  VfsFile *f;

  g_eeprom.loaded = 1;
  g_eeprom.dout = 1;
  g_eeprom.locked = 1;
  memset(g_eeprom.memory,0xff,sizeof(g_eeprom.memory));   /* a blank part reads ones */
  f = vfs_open(EEPROM_FILE,"rb");
  if (f != NULL) {
    if (vfs_read(g_eeprom.memory,2,2048,f) == 0) {
      memset(g_eeprom.memory,0xff,sizeof(g_eeprom.memory));
    }
    vfs_close(f);
  }
}

static void eeprom_save(void)
{
  VfsFile *f = vfs_open(EEPROM_FILE,"wb");

  if (f != NULL) {
    vfs_write(g_eeprom.memory,2,2048,f);
    vfs_close(f);
  }
}

static void eeprom_pins(uint8_t cs,uint8_t clk,uint8_t din)
{
  int rising = (g_eeprom.clk == 0) && (clk == 1);
  int falling = (g_eeprom.clk == 1) && (clk == 0);

  if (!g_eeprom.loaded) {
    eeprom_load();
  }
  g_eeprom.din = din;
  g_eeprom.clk = clk;
  g_eeprom.cs = cs;
  if (cs == 0 && g_eeprom.state != EEPROM_WRITING_MEMORY) {
    g_eeprom.state = EEPROM_IDLE;
    return;
  }
  switch (g_eeprom.state) {
  case EEPROM_READING_ADDRESS:
    if (!rising) {
      return;
    }
    g_eeprom.bitcount++;
    g_eeprom.address = (uint16_t)((g_eeprom.address << 1) | (din & 1));
    if (g_eeprom.bitcount < 10) {
      return;
    }
    g_eeprom.bitcount = 0;
    g_eeprom.data = 0;
    switch (g_eeprom.opcode) {
    case EEPROM_OPCODE_EXTENDED:
      if (g_eeprom.address == EEPROM_EXT_EWEN) {
        g_eeprom.locked = 0;
      }
      else {
        if (g_eeprom.address == EEPROM_EXT_EWDS) {
          eeprom_save();   /* the game ends every block write with EWDS */
        }
        g_eeprom.locked = 1;   /* ERAL/WRAL are not used by the game */
      }
      g_eeprom.state = EEPROM_IDLE;
      return;
    case EEPROM_OPCODE_READ:
      g_eeprom.state = EEPROM_SENDING_DATA;
      return;
    case EEPROM_OPCODE_WRITE:
      g_eeprom.state = EEPROM_RECEIVING_DATA;
      return;
    default:   /* ERASE: not used by the game */
      g_eeprom.state = EEPROM_IDLE;
      return;
    }
  case EEPROM_WRITING_MEMORY:
    /* counts port writes, not clocks: busy for 4, ready for 4, then idle */
    g_eeprom.bitcount++;
    if (g_eeprom.bitcount < 5) {
      g_eeprom.dout = 0;
    }
    else if (g_eeprom.bitcount <= 8) {
      g_eeprom.dout = 1;
    }
    else {
      g_eeprom.dout = 0;
      g_eeprom.state = EEPROM_IDLE;
    }
    return;
  case EEPROM_RECEIVING_DATA:
    g_eeprom.dout = 0;
    if (!rising) {
      return;
    }
    g_eeprom.bitcount++;
    if (g_eeprom.bitcount <= 16) {
      g_eeprom.data = (uint16_t)((g_eeprom.data << 1) | (din & 1));
    }
    if (g_eeprom.bitcount >= 16) {
      if (!g_eeprom.locked) {
        g_eeprom.memory[g_eeprom.address & 0x7ff] = g_eeprom.data;
      }
      g_eeprom.state = EEPROM_WRITING_MEMORY;
      g_eeprom.bitcount = 0;
    }
    return;
  case EEPROM_SENDING_DATA:
    if (!falling) {
      return;
    }
    g_eeprom.bitcount++;
    if (g_eeprom.bitcount < 2) {
      g_eeprom.dout = 0;   /* dummy bit */
      return;
    }
    g_eeprom.dout = (g_eeprom.memory[g_eeprom.address & 0x7ff] >> (17 - g_eeprom.bitcount)) & 1;
    if (g_eeprom.bitcount == 17) {
      g_eeprom.state = EEPROM_IDLE;
    }
    return;
  case EEPROM_READING_OPCODE:
    if (!rising) {
      return;
    }
    g_eeprom.bitcount++;
    g_eeprom.opcode = (uint8_t)((g_eeprom.opcode << 1) | (din & 1));
    if (g_eeprom.bitcount == 2) {
      g_eeprom.state = EEPROM_READING_ADDRESS;
      g_eeprom.bitcount = 0;
    }
    return;
  default:   /* idle: wait for the start bit */
    if (cs && din && rising) {
      g_eeprom.state = EEPROM_READING_OPCODE;
      g_eeprom.opcode = 0;
      g_eeprom.address = 0;
      g_eeprom.data = 0;
      g_eeprom.bitcount = 0;
      g_eeprom.dout = 1;
      g_eeprom.din = 0;
    }
    return;
  }
}

/* ---- ports ---- */

uint16_t io_emu_in(uint16_t port)
{
  uint16_t word;

  switch (port) {
  case 0x2a4:
    word = pad_word(0);
    if (g_buttons[IO_BUTTON_TEST]) word &= (uint16_t)~0x0200;
    if (g_buttons[IO_BUTTON_COIN1] || g_key_coin[0]) word &= (uint16_t)~0x0400;
    if (g_buttons[IO_BUTTON_SERVICE]) word &= (uint16_t)~0x4000;
    if (g_buttons[IO_BUTTON_CLEAR]) word &= (uint16_t)~0x8000;
    return word;
  case 0x2a6:
    word = pad_word(1);
    if (g_buttons[IO_BUTTON_COIN2] || g_key_coin[1]) word &= (uint16_t)~0x0400;
    return word;
  case 0x2ac:
    if (!g_eeprom.loaded) {
      eeprom_load();
    }
    return (uint16_t)(0xfffe | g_eeprom.dout);
  default:
    return 0xffff;
  }
}

void io_emu_out(uint16_t port,uint16_t value)
{
  g_latch[port & 0x3ff] = value;
  if (port == 0x2ae) {
    eeprom_pins(value & 1,(value >> 1) & 1,(value >> 2) & 1);
  }
}
