/* lockchip_emu.h: software MK3 lockchip (Prex 3 transform), see lockchip_emu.c */
#ifndef LOCKCHIP_EMU_H
#define LOCKCHIP_EMU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Same contract as the game's lockchip_dec_chunk: len bytes of src in,
   len bytes of dest out. */
void lockchip_emu_dec_chunk(uint8_t len,const uint8_t *src,uint8_t *dest);

/* lockchip.c: the original's "Lock Error!!!" screen; does not return. */
void lockchip_show_error_and_hang(void);

#ifdef __cplusplus
}
#endif

#endif
