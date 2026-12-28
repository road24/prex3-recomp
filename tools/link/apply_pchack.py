#!/usr/bin/env python3
"""apply_pchack.py IN_EXE OUT_EXE [--check ORIGINAL_EXE]
Apply the PC-hack patch to the rebuilt EXE. bin/PIU32.EXE is not the arcade build but a patched copy of it (PIU32.dif):
the repository's source is the UNPATCHED game, so the rebuilt EXE has the arcade build's bytes at these places.
The patch is 20 bytes at 8 places (the sites of tools/match/modmatch.py PATCHED_SITES and PATCHED_BYTES):

  0x00404543  e8 <rel32>  ->  b8 01 00 00 00   lockchip_startup_check: `call lockchip_self_test` -> `mov eax,1`
  0x00410d60  e8 <rel32>  ->  b8 01 00 00 00   lockchip_stage_check:   the same
  0x00417a06  e8 <rel32>  ->  b8 01 00 00 00   third lock check:       the same
  0x004174bd  05 -> 00                         set_default_coin_options: coin option default 5 -> 0
  0x004174c4  01 -> 00                         set_default_coin_options: second default 1 -> 0 (free play)
  0x00418871  fe -> 30                         `inc al` (fe c0) -> `xor al,al` (30 c0): free play
  0x0041888c  fe -> 30                         the same
  0x0041889d  01 -> 00                         immediate 1 -> 0: free play

Each site is checked before it is changed: the three call sites must hold `call 0x0041ce80` (lockchip_self_test), the
five bytes their unpatched value. The script stops without writing if a site holds anything else (also if it is already
patched). --check ORIGINAL_EXE compares the result with that file and prints both MD5 sums.
`jmp +N; nop...` blocks: bin/PIU32.EXE also has blocks of the form `e9 NN 00 00 00` + N nop (from 0x00401000 on, and
in help_screen_frame, result_screen_init, eeprom_write_word, eeprom_select). They are NOT part of the patch: each is a
`jmp` to the function that starts at the next 16-byte boundary (a thunk or a tail call, e.g. eeprom_write_word ->
eeprom_wait_ready at 0x0041c070) followed by the nop fill up to that boundary. The linked EXE has every one of them."""
import hashlib, struct, sys

SELF_TEST = 0x0041ce80
CALLS = [0x00404543, 0x00410d60, 0x00417a06]
BYTES = [(0x004174bd, 0x05, 0x00), (0x004174c4, 0x01, 0x00), (0x00418871, 0xfe, 0x30), (0x0041888c, 0xfe, 0x30), (0x0041889d, 0x01, 0x00)]

def main():
    a = sys.argv[1:]; chk = None
    if '--check' in a:
        i = a.index('--check'); chk = a[i + 1]; del a[i:i + 2]
    if len(a) != 2: raise SystemExit(__doc__)
    d = bytearray(open(a[0], 'rb').read())
    e, = struct.unpack_from('<I', d, 0x3c); nsec, = struct.unpack_from('<H', d, e + 6); opt, = struct.unpack_from('<H', d, e + 20)
    base, = struct.unpack_from('<I', d, e + 24 + 28)
    def off(va):
        for i in range(nsec):
            n, vs, rva, rs, rp = struct.unpack_from('<8sIIII', d, e + 24 + opt + 40 * i)
            if rva <= va - base < rva + rs: return rp + va - base - rva
        raise SystemExit('apply_pchack: %#010x is not in a section' % va)
    errs = []
    for va in CALLS:
        o = off(va); want = b'\xe8' + struct.pack('<i', SELF_TEST - (va + 5))
        if bytes(d[o:o + 5]) != want: errs.append('%#010x: expected %s (call lockchip_self_test), found %s' % (va, want.hex(' '), bytes(d[o:o + 5]).hex(' ')))
    for va, old, new in BYTES:
        if d[off(va)] != old: errs.append('%#010x: expected %02x, found %02x' % (va, old, d[off(va)]))
    if errs: raise SystemExit('apply_pchack: nothing written:\n  ' + '\n  '.join(errs))
    for va in CALLS: o = off(va); d[o:o + 5] = b'\xb8\x01\x00\x00\x00'
    for va, old, new in BYTES: d[off(va)] = new
    open(a[1], 'wb').write(d)
    print('apply_pchack: 20 bytes at 8 sites patched -> %s' % a[1])
    if chk:
        o = open(chk, 'rb').read(); m1 = hashlib.md5(d).hexdigest(); m2 = hashlib.md5(o).hexdigest()
        nd = sum(1 for x, y in zip(d, o) if x != y) + abs(len(d) - len(o))
        print('  md5 %s  %s\n  md5 %s  %s\n  %s' % (m1, a[1], m2, chk, 'IDENTICAL' if m1 == m2 else '%d bytes differ' % nd))
        if m1 != m2: sys.exit(1)

main()
