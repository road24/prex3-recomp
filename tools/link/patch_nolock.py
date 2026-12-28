#!/usr/bin/env python3
"""patch_nolock.py IN.EXE MAP OUT.EXE
Make the linked EXE skip the lock chip. The assets are nullpacked, so the chip is not used: the PC-hack build of the original
replaces the call to the lock self-test with `mov eax,1` at three call sites (0x404543, 0x410d60, 0x417a06). The linked EXE has
other addresses, so the same effect is applied at the function: lockchip_self_test is overwritten with `mov eax,1; ret` (every
call site then sees 'chip OK'), found through the link map."""
import re, struct, sys

def main(src, mapf, dst):
    addr = None
    for line in open(mapf, encoding='latin-1'):
        m = re.match(r'^ [0-9a-f]{4}:[0-9a-f]{8}\s+_lockchip_self_test\s+([0-9a-f]{8}) f', line)
        if m:
            addr = int(m.group(1), 16)
    if addr is None:
        sys.exit('lockchip_self_test not found in the map')
    d = bytearray(open(src, 'rb').read())
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    sec = pe + 24 + opt
    for i in range(nsec):
        n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, sec + 40 * i)
        rva = addr - base
        if va <= rva < va + max(vs, rs):
            off = rp + rva - va
            print('lockchip_self_test at 0x%08x (file offset 0x%x): %s' % (addr, off, bytes(d[off:off + 6]).hex(' ')))
            d[off:off + 6] = bytes([0xb8, 1, 0, 0, 0, 0xc3])
            open(dst, 'wb').write(d)
            print('wrote', dst)
            return
    sys.exit('address not inside a section')

if __name__ == '__main__':
    main(*sys.argv[1:4])
