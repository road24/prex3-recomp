#!/usr/bin/env python3
"""peimports.py EXE: print `DLL function` (or `DLL #ordinal`) for every import of a PE32 file, sorted."""
import struct, sys
d = open(sys.argv[1], 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]; szopt = struct.unpack_from('<H', d, pe + 20)[0]
secs = [struct.unpack_from('<8sIIII', d, pe + 24 + szopt + 40 * i) for i in range(nsec)]
def off(rva):
    for n, vs, va, rs, rp in secs:
        if va <= rva < va + max(vs, rs):
            return rp + rva - va
    raise SystemExit('bad rva %#x' % rva)
def cstr(o):
    return d[o:d.index(b'\0', o)].decode('latin-1')
imp = struct.unpack_from('<I', d, pe + 24 + 96 + 8)[0]
o = off(imp); out = []
while True:
    ilt, ts, fw, name, iat = struct.unpack_from('<IIIII', d, o); o += 20
    if not name: break
    dll = cstr(off(name)).upper(); t = off(ilt or iat)
    while True:
        v = struct.unpack_from('<I', d, t)[0]; t += 4
        if not v: break
        out.append('%s %s' % (dll, '#%d' % (v & 0xffff) if v & 0x80000000 else cstr(off(v) + 2)))
print('\n'.join(sorted(out)))
