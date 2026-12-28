#!/usr/bin/env python3
"""gen_res.py EXE OUT.res
Copy every resource of a PE file (.rsrc tree: type / name / language / data) into a 32-bit .res file, which the linker
turns back into a .rsrc section (CVTRES). PIU32.EXE has 35 WAVE resources (ids 0x94-0xb6, the sound effects that
load_wave_resource_or_file finds with FindResourceA) and one RT_VERSION, all with language 0x412."""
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
rsrc_rva = struct.unpack_from('<I', d, pe + 24 + 96 + 16)[0]
base = off(rsrc_rva)

def ident(v):
    """directory entry name field -> int id or str"""
    if v & 0x80000000:
        o = base + (v & 0x7fffffff); n = struct.unpack_from('<H', d, o)[0]
        return d[o + 2:o + 2 + 2 * n].decode('utf-16le')
    return v
def walk(o, path, out):
    nn, ni = struct.unpack_from('<HH', d, base + o + 12)
    for i in range(nn + ni):
        name, val = struct.unpack_from('<II', d, base + o + 16 + 8 * i)
        if val & 0x80000000:
            walk(val & 0x7fffffff, path + [ident(name)], out)
        else:
            rva, size, cp, _ = struct.unpack_from('<IIII', d, base + val)
            out.append((path + [ident(name)], d[off(rva):off(rva) + size]))
res = []
walk(0, [], res)

def enc(x):
    if isinstance(x, int):
        return struct.pack('<HH', 0xffff, x)
    return (x + '\0').encode('utf-16le')
def pad4(b):
    return b + b'\0' * (-len(b) % 4)
out = bytearray(struct.pack('<IIHHHHIHHII', 0, 0x20, 0xffff, 0, 0xffff, 0, 0, 0, 0, 0, 0))
for (typ, name, lang), data in res:
    names = pad4(enc(typ) + enc(name))
    hdr = names + struct.pack('<IHHII', 0, 0x1030 if typ != 16 else 0x30, lang, 0, 0)
    out += struct.pack('<II', len(data), 8 + len(hdr)) + hdr + pad4(data)
open(sys.argv[2], 'wb').write(out)
print('gen_res: %d resources, %d bytes' % (len(res), len(out)))
