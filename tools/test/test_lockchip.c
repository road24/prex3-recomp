/* Checks lockchip_emu_dec_chunk against the 100 self-test vectors that
   PIU32.EXE carries (extracted to src/generated/lockchip_vectors.c). */
#include <stdio.h>
#include <string.h>
#include "lockchip_emu.h"

typedef unsigned char byte;
extern byte g_lockchip_test_challenges[1700];
extern byte g_lockchip_test_responses[1700];
extern byte g_lockchip_test_lengths[100];

int main(void)
{
  int i, ok = 0;
  for (i = 0; i < 100; i++) {
    byte out[17];
    byte len = g_lockchip_test_lengths[i];
    lockchip_emu_dec_chunk(len, g_lockchip_test_challenges + i * 17, out);
    if (memcmp(out, g_lockchip_test_responses + i * 17, len) == 0) ok++;
    else printf("vector %d (len %d) differs\n", i, len);
  }
  printf("%d/100 vectors match\n", ok);
  return ok == 100 ? 0 : 1;
}
