#!/usr/bin/env python3
"""rich_header.py EXE...
Decode the "Rich" header of PE files (between the DOS stub and the PE signature): the linker's count of the objects of
the link per tool (product id, build number). The records are XORed with the key that follows "Rich".
For bin/PIU32.EXE it is independent evidence of what the original link was made of (tools/link/README.md,
"What the Rich header of the original says")."""
import struct, sys
NAMES = {0x00: 'no @comp.id (strmiids GUID members; generated objects)', 0x01: 'import members (Import0)', 0x04: 'LINK 6.00 (import library members)',
         0x06: 'CVTRES 5.00 (the .res)', 0x0a: 'VC6 C compiler', 0x0b: 'VC6 C++ compiler', 0x0c: 'alias objects (oldnames.lib)',
         0x0e: 'MASM 6.13', 0x13: 'LINK 5.12 (import library members of the SDK libraries)', 0x19: 'LIB/implib 7.00 (import library members)',
         0x1c: 'VC7.0 C compiler', 0x1d: 'VC7.0 C++ compiler', 0x30: 'VC6 SP5 Processor Pack C compiler', 0x31: 'VC6 SP5 Processor Pack C++ compiler'}
for f in sys.argv[1:]:
    d = open(f, 'rb').read(); e, = struct.unpack_from('<I', d, 0x3c); r = d.find(b'Rich', 0x80, e)
    if r < 0: print('%s: no Rich header' % f); continue
    key, = struct.unpack_from('<I', d, r + 4)
    v = [struct.unpack_from('<I', d, o)[0] ^ key for o in range(0x80, r, 4)]
    print('%s: key %08x' % (f, key))
    for i in range(4, len(v) - 1, 2):
        print('  product 0x%02x build %5d  x %-4d %s' % (v[i] >> 16, v[i] & 0xffff, v[i + 1], NAMES.get(v[i] >> 16, '')))
