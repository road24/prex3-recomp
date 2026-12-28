/* io_board.c: the Andamiro MK5 I/O board as PIU32.EXE sees it through x86 ports.

   Adapted from two sources:
   - pumpitupdev/andamiro_mk5 (am030614.c, at93c86.c, ioport.h): the port map and the
     idea of answering the trapped in/out instructions from a model of the board.
   - this repository's src/game/io_emu.c (the port's emulation, known to work), whose
     semantics are kept exactly: active-low pad/button bits, the pad scan phase taken from
     the low 2 bits last written to 0x2a0/0x2a2, and the 93C86 pin-level state machine,
     which itself follows road24/mk5-loader's iohook (c) 2019 ROAD24, MIT license.

     0x2a4 in   P1 panel sensors, bits 0-4 = UL UR CN DL DR, for the scan phase selected
                by the low 2 bits last written to 0x2a0; buttons TEST 0x200, COIN1 0x400,
                SERVICE 0x4000, CLEAR 0x8000. Active low.
     0x2a6 in   P2 panel sensors (phase from 0x2a2); COIN2 0x400. Active low.
     0x2ac in   bit 0 = EEPROM data out
     0x2aa in   lock chip data: ALL ONES. There is no lock chip emulation here (the game
                data is not encrypted); andamiro_mk5's CAT702 model was left out.
     0x2ae out  EEPROM pins: bit 0 chip select, bit 1 clock, bit 2 data in (the lock chip
                pins, bits 4-7, share this port and are ignored)
     0x2a0/0x2a2 out  scan phase, panel lamps, coin counters (latched)
     0x80  out  POST code (latched)
     any other port reads all ones.

   The EEPROM contents are 2048 16-bit words in eeprom.bin (PIU_EEPROM or EEPROM_PATH
   chooses another file), the same layout the port and mk5-loader use. */
#include <stdio.h>
#include <string.h>

#include "hook.h"

static CRITICAL_SECTION g_lock;

/* ---- inputs ---- */

static uint8_t g_panel_sensors[2][IO_PANEL_COUNT];   /* scripts: bit n = scan phase n */
static uint8_t g_buttons[IO_BUTTON_COUNT];           /* scripts */
static uint8_t g_key_panels[2][IO_PANEL_COUNT];      /* keyboard */
static uint8_t g_key_buttons[IO_BUTTON_COUNT];       /* keyboard */
static uint16_t g_latch[0x400];

void io_board_set_panel(int player,int panel,unsigned sensors)
{
  if ((player == 0 || player == 1) && panel >= 0 && panel < IO_PANEL_COUNT) {
    g_panel_sensors[player][panel] = (uint8_t)(sensors & 0xf);
  }
}

void io_board_set_button(int button,int down)
{
  if (button >= 0 && button < IO_BUTTON_COUNT) {
    g_buttons[button] = (uint8_t)(down != 0);
  }
}

void io_board_release_all(void)
{
  memset(g_panel_sensors,0,sizeof(g_panel_sensors));
  memset(g_buttons,0,sizeof(g_buttons));
}

uint16_t io_board_latch(uint16_t port)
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

static int button_down(int button)
{
  return g_buttons[button] || g_key_buttons[button];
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

static int g_trace;

static struct {
  int loaded;
  int state;
  uint8_t cs, clk, din, dout;
  uint8_t opcode;
  uint16_t address;
  uint16_t data;
  unsigned bitcount;
  uint8_t locked;
  uint8_t dirty;           /* words written since the file was last saved */
  uint16_t memory[2048];
  char path[MAX_PATH];
  unsigned words_read, words_written, saves;
} g_eeprom;

static void eeprom_load(void)
{
  const char *path;
  FILE *f;
  size_t n = 0;

  g_eeprom.loaded = 1;
  g_eeprom.dout = 1;
  g_eeprom.locked = 1;
  memset(g_eeprom.memory,0xff,sizeof(g_eeprom.memory));   /* a blank part reads ones */
  path = cfg_get("PIU_EEPROM");
  if (path == NULL) {
    path = cfg_get("EEPROM_PATH");   /* andamiro_mk5's name for it */
  }
  if (path != NULL) {
    lstrcpynA(g_eeprom.path,path,sizeof(g_eeprom.path));
  }
  else {
    cfg_exe_path(g_eeprom.path,sizeof(g_eeprom.path),"eeprom.bin");
  }
  f = fopen(g_eeprom.path,"rb");
  if (f != NULL) {
    n = fread(g_eeprom.memory,2,2048,f);
    if (n == 0) {
      memset(g_eeprom.memory,0xff,sizeof(g_eeprom.memory));
    }
    fclose(f);
  }
  hook_log("eeprom: %s (%s, %u words)\n",g_eeprom.path,
           f != NULL ? "loaded" : "not found, blank part",(unsigned)n);
}

static void eeprom_save(void)
{
  FILE *f;

  if (!g_eeprom.dirty) {
    return;   /* the game also sends EWDS after reading a block */
  }
  f = fopen(g_eeprom.path,"wb");
  if (f != NULL) {
    g_eeprom.dirty = 0;
    fwrite(g_eeprom.memory,2,2048,f);
    fclose(f);
    g_eeprom.saves++;
    if (g_eeprom.saves <= 8) {
      hook_log("eeprom: saved %s (%u words written so far)\n",g_eeprom.path,g_eeprom.words_written);
    }
  }
  else {
    hook_log("eeprom: cannot write %s\n",g_eeprom.path);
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
      g_eeprom.words_read++;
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
        g_eeprom.words_written++;
        g_eeprom.dirty = 1;
        if (g_trace || g_eeprom.words_written <= 4) {
          hook_log("eeprom: write word %03x = %04x\n",g_eeprom.address & 0x7ff,g_eeprom.data);
        }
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

/* ---- statistics: every distinct port and how often it is used ---- */

typedef struct {
  uint32_t in_count, out_count;
  uint16_t last_in, last_out;
} PortStat;

static PortStat g_stat[0x400];
static uint32_t g_other_in, g_other_out;     /* ports >= 0x400 */
static uint16_t g_other_ports[16];
static int g_other_port_count;
static uint16_t g_post_code = 0xffff;
static uint32_t g_lock_writes;
static unsigned g_post_changes;

static const char *port_name(uint16_t port)
{
  switch (port) {
  case 0x80:  return "POST code";
  case 0x2a0: return "P1 out: scan phase, lamps";
  case 0x2a2: return "P2 out: scan phase, lamps, coin counters";
  case 0x2a4: return "P1 in: pads, TEST/SERVICE/CLEAR/COIN1";
  case 0x2a6: return "P2 in: pads, COIN2";
  case 0x2aa: return "lock chip in (all ones)";
  case 0x2ac: return "EEPROM data out";
  case 0x2ae: return "EEPROM/lock chip pins";
  default:    return "not modelled";
  }
}

static void count(uint16_t port,int out,uint32_t value,int width)
{
  PortStat *s;
  int i;

  if (port >= 0x400) {
    if (out) g_other_out++; else g_other_in++;
    for (i = 0; i < g_other_port_count; i++) {
      if (g_other_ports[i] == port) return;
    }
    if (g_other_port_count < 16) {
      g_other_ports[g_other_port_count++] = port;
      hook_log("port: first %s%d 0x%04x value %x (not modelled)\n",out ? "OUT" : "IN",width * 8,
               port,(unsigned)value);
    }
    return;
  }
  s = &g_stat[port];
  if ((out ? s->out_count : s->in_count) == 0) {
    hook_log("port: first %s%d 0x%03x value %0*x  [%s] (frame %ld)\n",out ? "OUT" : "IN",width * 8,
             port,width * 2,(unsigned)value,port_name(port),(long)g_frames);
  }
  if (out) {
    s->out_count++;
    s->last_out = (uint16_t)value;
  }
  else {
    s->in_count++;
    s->last_in = (uint16_t)value;
  }
}

void io_board_log_stats(const char *why)
{
  char line[2048];
  int n, port;

  EnterCriticalSection(&g_lock);
  n = snprintf(line,sizeof(line),"stats (%s) t=%lu ms frames=%ld:",why,(unsigned long)hook_ms(),
               (long)g_frames);
  for (port = 0; port < 0x400 && n < (int)sizeof(line) - 80; port++) {
    if (g_stat[port].in_count != 0) {
      n += snprintf(line + n,sizeof(line) - n," in[%03x]=%u(last %04x)",port,
                    (unsigned)g_stat[port].in_count,g_stat[port].last_in);
    }
    if (g_stat[port].out_count != 0) {
      n += snprintf(line + n,sizeof(line) - n," out[%03x]=%u(last %04x)",port,
                    (unsigned)g_stat[port].out_count,g_stat[port].last_out);
    }
  }
  if (g_other_in != 0 || g_other_out != 0) {
    n += snprintf(line + n,sizeof(line) - n," other_in=%u other_out=%u",(unsigned)g_other_in,
                  (unsigned)g_other_out);
  }
  snprintf(line + n,sizeof(line) - n," | eeprom words read=%u written=%u saves=%u | lock chip writes=%u",
           g_eeprom.words_read,g_eeprom.words_written,g_eeprom.saves,(unsigned)g_lock_writes);
  LeaveCriticalSection(&g_lock);
  hook_log("%s\n",line);
}

/* ---- ports ---- */

void io_board_init(void)
{
  InitializeCriticalSection(&g_lock);
  g_trace = cfg_int("PIU_HOOK_TRACE",0);
}

static uint16_t in_word(uint16_t port)
{
  uint16_t word;

  switch (port) {
  case 0x2a4:
    keys_poll(g_key_panels,g_key_buttons);
    word = pad_word(0);
    if (button_down(IO_BUTTON_TEST)) word &= (uint16_t)~0x0200;
    if (button_down(IO_BUTTON_COIN1)) word &= (uint16_t)~0x0400;
    if (button_down(IO_BUTTON_SERVICE)) word &= (uint16_t)~0x4000;
    if (button_down(IO_BUTTON_CLEAR)) word &= (uint16_t)~0x8000;
    return word;
  case 0x2a6:
    keys_poll(g_key_panels,g_key_buttons);
    word = pad_word(1);
    if (button_down(IO_BUTTON_COIN2)) word &= (uint16_t)~0x0400;
    return word;
  case 0x2ac:
    if (!g_eeprom.loaded) {
      eeprom_load();
    }
    return (uint16_t)(0xfffe | g_eeprom.dout);
  default:   /* 0x2aa, the lock chip, included: all ones */
    return 0xffff;
  }
}

uint32_t io_board_in(uint16_t port,int width)
{
  uint32_t value;

  EnterCriticalSection(&g_lock);
  /* byte-wide reads see the low byte of the word; the game only reads words */
  value = in_word(port);
  if (width == 4) {
    value |= 0xffff0000;
  }
  else if (width == 1) {
    value &= 0xff;
  }
  count(port,0,value,width);
  LeaveCriticalSection(&g_lock);
  return value;
}

void io_board_out(uint16_t port,uint32_t value,int width)
{
  EnterCriticalSection(&g_lock);
  count(port,1,value,width);
  if (port < 0x400) {
    if (g_trace && g_latch[port] != (uint16_t)value && port != 0x2ae) {
      hook_log("port: OUT 0x%03x %04x -> %04x (frame %ld)\n",port,g_latch[port],
               (unsigned)(uint16_t)value,(long)g_frames);
    }
    g_latch[port] = (uint16_t)value;
  }
  if (port == 0x80 && (uint16_t)value != g_post_code) {
    g_post_code = (uint16_t)value;
    if (++g_post_changes <= 4 || g_trace) {
      hook_log("port: POST code %02x (frame %ld)\n",(unsigned)value & 0xff,(long)g_frames);
    }
  }
  if (port == 0x2ae) {
    /* The lock chip routines write this port from their own shadow word, whose high byte
       is always 0xff (it starts as 0xffff and they only touch bits 4-7); the EEPROM
       routines write from a shadow whose high byte is 0. andamiro_mk5 tells the two
       apart the same way. Lock chip writes are counted and otherwise ignored. */
    if (value & 0xff00) {
      g_lock_writes++;
    }
    else {
      eeprom_pins(value & 1,(value >> 1) & 1,(value >> 2) & 1);
    }
  }
  LeaveCriticalSection(&g_lock);
}
