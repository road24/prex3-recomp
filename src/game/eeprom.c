/* eeprom.c: serial EEPROM over port I/O
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* 0x0041c040 */
#ifdef PIU_ORIGINAL
void __cdecl eeprom_wait_ready(void);
void __cdecl eeprom_empty_0041c0c0(void);
#endif

void __cdecl eeprom_write_word(ushort value,int address)
{
#ifndef PIU_ORIGINAL
  ushort port_2ac_value;
#endif
  
  eeprom_send_opcode(5);
  eeprom_send_address(address);
#ifdef PIU_ORIGINAL
  eeprom_shift_out_word(*(uint *)&value);  /* the original pushes the whole argument slot */
#else
  eeprom_shift_out_word(value);  /* pushed the whole argument slot; only the low 16 bits are shifted out */
#endif
  eeprom_end_command();
#ifdef PIU_ORIGINAL
  eeprom_wait_ready();   /* a function of its own in the original, entered with a jmp (tail call) */
}

/* 0x0041c070: not in the Ghidra export (merged into eeprom_write_word, which ends in `jmp 0x41c070`). */
void __cdecl eeprom_wait_ready(void)
{
  ushort port_2ac_value;

#endif
  eeprom_deselect();
  eeprom_select();
  do {
    port_2ac_value = port_in_word(0x2ac);
  } while ((port_2ac_value & 1) == 0);
  eeprom_deselect();
  return;
}

/* 0x0041c090 */
void __cdecl eeprom_select(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow | 1;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
#ifdef PIU_ORIGINAL
  eeprom_empty_0041c0c0();   /* the original ends in `jmp 0x41c0c0`: a tail call of an empty function */
#endif
  return;
}

#ifdef PIU_ORIGINAL
/* 0x0041c0c0: a lone `ret`, not in the Ghidra export. Only eeprom_select reaches it. */
void __cdecl eeprom_empty_0041c0c0(void)
{
}
#endif

/* 0x0041c0d0 */
void __cdecl eeprom_deselect(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow & 0xfffe;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c0f0 */
void __cdecl eeprom_send_opcode(byte opcode)
{
  byte data;
  int bits;

  eeprom_lines_low();
  eeprom_select();
  eeprom_clock_high();
  eeprom_clock_low();
  bits = 3;
  data = opcode << 5;
  do {
    if (data & 0x80) {
      eeprom_data_in_high();
    }
    else {
      eeprom_data_in_low();
    }
    eeprom_clock_high();
    eeprom_clock_low();
    data = data * 2;
    bits = bits - 1;
  } while (bits != 0);
  return;
}

/* 0x0041c140 */
void __cdecl eeprom_clock_high(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow | 2;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c160 */
void __cdecl eeprom_clock_low(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow & 0xfffd;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c180 */
void __cdecl eeprom_data_in_high(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow | 4;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c1a0 */
void __cdecl eeprom_data_in_low(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow & 0xfffb;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c1c0 */
void __cdecl eeprom_lines_low(void)
{
  g_port_2ae_eeprom_shadow = g_port_2ae_eeprom_shadow & 0xfff8;
  port_out_word(0x2ae,g_port_2ae_eeprom_shadow);
  return;
}

/* 0x0041c1e0 */
void __cdecl eeprom_send_address(int address)
{
  uint bits_out;
  int bits;

  bits = 10;
  bits_out = address << 6;
  do {
    if (bits_out & 0x8000) {
      eeprom_data_in_high();
    }
    else {
      eeprom_data_in_low();
    }
    eeprom_clock_high();
    eeprom_clock_low();
    bits_out = bits_out * 2;
    bits = bits - 1;
  } while (bits != 0);
  return;
}

/* 0x0041c220 */
void __cdecl eeprom_shift_out_word(uint value)
{
  int bits;

  bits = 0x10;
  do {
    if (value & 0x8000) {
      eeprom_data_in_high();
    }
    else {
      eeprom_data_in_low();
    }
    eeprom_clock_high();
    eeprom_clock_low();
    value = value * 2;
    bits = bits - 1;
  } while (bits != 0);
  return;
}

/* 0x0041c260 */
void __cdecl eeprom_end_command(void)
{
  eeprom_deselect();
  eeprom_clock_high();
  eeprom_clock_low();
  eeprom_clock_high();
  eeprom_clock_low();
  return;
}

/* 0x0041c280 */
ushort __cdecl eeprom_read_word(int address)
{
  ushort value;
  
  eeprom_send_opcode(6);
  eeprom_send_address(address);
  value = eeprom_shift_in_word();
  eeprom_end_read();
  return value;
}

/* 0x0041c2b0 */
ushort __cdecl eeprom_shift_in_word(void)
{
  ushort port_2ac_value;
  ushort value;
  int bits;

  value = 0;
  eeprom_clock_high();
  eeprom_clock_low();
  port_in_word(0x2ac);
  bits = 0x10;
  do {
    value = value * 2;
    port_2ac_value = port_in_word(0x2ac);
    if ((port_2ac_value & 1) != 0) {
      value = value | 1;
    }
    else {
      value = value & 0xfffe;
    }
    eeprom_clock_high();
    eeprom_clock_low();
    bits = bits + -1;
  } while (bits != 0);
  return value;
}

/* 0x0041c310 */
void __cdecl eeprom_end_read(void)
{
  eeprom_deselect();
  eeprom_clock_high();
  eeprom_clock_low();
  eeprom_clock_high();
  eeprom_clock_low();
  return;
}

/* 0x0041c330 */
int __cdecl eeprom_write_block(ushort *data,int size_bytes)
{
  int address;
  
  eeprom_write_enable();
  address = 0;
  if (0 < size_bytes / 2) {
    do {
      eeprom_write_word(data[address],address);
      address = address + 1;
    } while (address < size_bytes / 2);
  }
  eeprom_write_disable();
  return 1;
}

/* 0x0041c370 */
void __cdecl eeprom_write_enable(void)
{
  eeprom_send_opcode(4);
  eeprom_send_address(0x300);
  eeprom_shift_out_word(0);
  eeprom_end_command();
  return;
}

/* 0x0041c390 */
void __cdecl eeprom_write_disable(void)
{
  eeprom_send_opcode(4);
  eeprom_send_address(0);
  eeprom_shift_out_word(0);
  eeprom_end_command();
  return;
}

/* 0x0041c3b0 */
int __cdecl eeprom_read_block(ushort *data,int size_bytes)
{
  ushort value;
  int address;
  
  eeprom_write_enable();
  address = 0;
  if (0 < size_bytes / 2) {
    do {
      value = eeprom_read_word(address);
      data[address] = value;
      address = address + 1;
    } while (address < size_bytes / 2);
  }
  eeprom_write_disable();
  return 1;
}
