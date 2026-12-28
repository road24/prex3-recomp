#!/usr/bin/env python3
"""pesections.py EXE [EXE ...]: entry point, image size and the section table (name, address, virtual size, raw size)
of each PE32 file, one line per file, for a side-by-side comparison of the rebuilt EXE with the original."""
import struct, sys
for path in sys.argv[1:]:
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]; szopt = struct.unpack_from('<H', d, pe + 20)[0]
    entry, = struct.unpack_from('<I', d, pe + 24 + 16); base, = struct.unpack_from('<I', d, pe + 24 + 28)
    image, = struct.unpack_from('<I', d, pe + 24 + 56)
    out = ['entry=%08x image=%08x' % (base + entry, image)]
    for i in range(nsec):
        n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, pe + 24 + szopt + 40 * i)
        out.append('%s@%08x v=%x raw=%x' % (n.rstrip(b'\0').decode(), base + va, vs, rs))
    print('%-18s %s' % (path.replace('\\', '/').split('/')[-1], '  '.join(out)))
