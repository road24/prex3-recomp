/* lockchip_emu.c: software MK3 lockchip, replacing the security chip on ports
   0x2aa/0x2ae (see FINDINGS.md, "Lockchip (MK3 security chip) and
   encrypted files").

   From pumptools (github.com/pumpitupdev/pumptools, The Unlicense):
   src/main/sec/lockchip/lockchip.c (emulation and transform data credited
   to TheSchaf) and src/main/hook/exc/lockchip.c (exchook_lockchip_dec_chunk).
   The Prex 3 transform matches all 100 self-test vectors in PIU32.EXE
   (g_lockchip_test_*; tools/test_lockchip.sh). No Windows dependencies. */
#include <stddef.h>
#include <stdint.h>

#include "lockchip_emu.h"

/* sec_lockchip_defs_transforms[SEC_LOCK_CHIP_DEFS_GAME_PREX_3] */
static const uint8_t lockchip_prex3_transform[8] = {
    0xf0, 0xe1, 0xf9, 0x78, 0x7c, 0xfe, 0xc2, 0xc0};

static const uint8_t lockchip_initial_sbox[8] = {
    0xff, 0xfe, 0xfc, 0xf8, 0xf0, 0xe0, 0xc0, 0x7f};

static uint8_t lockchip_state;

static void lockchip_apply_initial_sbox(void)
{
  uint8_t r = 0;
  uint8_t i;

  for (i = 0; i < 8; i++) {
    if (lockchip_state & (1 << i)) {
      r ^= lockchip_initial_sbox[i];
    }
  }
  lockchip_state = r;
}

static uint8_t lockchip_comp_sbox_coef(uint8_t sel, uint8_t bit)
{
  uint8_t r;

  if (!sel) {
    return lockchip_prex3_transform[bit];
  }
  r = lockchip_comp_sbox_coef((sel - 1) & 7, (bit - 1) & 7);
  r = (uint8_t)((r << 1) | (((r >> 7) ^ (r >> 6)) & 1));
  if (bit != 7) {
    return r;
  }
  return r ^ lockchip_comp_sbox_coef(sel, 0);
}

static void lockchip_apply_bit_sbox(uint8_t bit)
{
  uint8_t r = 0;
  uint8_t i;

  for (i = 0; i < 8; i++) {
    if (lockchip_state & (1 << i)) {
      r ^= lockchip_comp_sbox_coef(bit, i);
    }
  }
  lockchip_state = r;
}

static uint8_t lockchip_step(uint8_t data)
{
  uint8_t result = 0;
  uint8_t bit;

  for (bit = 0; bit < 8; bit++) {
    if (bit == 0) {
      lockchip_apply_initial_sbox();
    }
    result ^= (uint8_t)(((lockchip_state >> bit) & 1) << bit);
    if (((data >> bit) & 1) == 0) {
      lockchip_apply_bit_sbox(bit);
    }
  }
  return result;
}

void lockchip_emu_dec_chunk(uint8_t len,const uint8_t *src,uint8_t *dest)
{
  uint8_t last_res;
  uint8_t result;
  size_t i;

  if (len == 0) {
    return;
  }
  lockchip_state = 0xfc;
  last_res = lockchip_step(src[0] ^ 0xff);
  for (i = 1; i < len; i++) {
    result = lockchip_step(src[i] ^ 0xff);
    dest[i - 1] = (uint8_t)((last_res >> 3) ^ (result << 5));
    last_res = result;
  }
  result = lockchip_step(0);
  dest[len - 1] = (uint8_t)((last_res >> 3) ^ (result << 5));
}
