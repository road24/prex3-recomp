#!/bin/sh
# Native check of the software lockchip (src/game/lockchip_emu.c) against the
# 100 self-test vectors PIU32.EXE carries (src/generated/lockchip_vectors.c).
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
# the vector file includes game_tables.h (Windows headers); only "byte" is needed
{ echo 'typedef unsigned char byte;'; grep -v '#include' src/generated/lockchip_vectors.c; } > "$tmp/vectors.c"
cc -std=c99 -Wall -Isrc/game -o "$tmp/test" tools/test/test_lockchip.c src/game/lockchip_emu.c "$tmp/vectors.c" \
  && "$tmp/test"
rc=$?
rm -rf "$tmp"
exit $rc
