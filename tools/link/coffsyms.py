#!/usr/bin/env python3
"""coffsyms.py: read the external symbols of COFF objects (helper module for the tools/link scripts).
As a script: coffsyms.py OBJ...  prints `D|U|C name [size]` per external symbol (defined, undefined, common)."""
import struct, sys

def externals(path):
    """-> (defined: set, undefined: set, common: dict name->size) for one COFF .obj"""
    d = open(path, 'rb').read()
    mach, nsec, ts, symp, nsym, optsz, ch = struct.unpack_from('<HHIIIHH', d, 0)
    strtab = d[symp + 18 * nsym:]
    defined, undefined, common = set(), set(), {}
    i = 0
    while i < nsym:
        b = d[symp + 18 * i: symp + 18 * i + 18]
        if b[:4] == b'\0\0\0\0':
            off = struct.unpack('<I', b[4:8])[0]
            nm = strtab[off:strtab.index(b'\0', off)].decode('latin-1')
        else:
            nm = b[:8].rstrip(b'\0').decode('latin-1')
        val, sec, typ, sc, aux = struct.unpack_from('<IhHBB', b, 8)
        if sc == 2:                       # IMAGE_SYM_CLASS_EXTERNAL
            if sec == 0 and val == 0:
                undefined.add(nm)
            elif sec == 0:
                common[nm] = val
            else:
                defined.add(nm)
        i += 1 + aux
    return defined, undefined, common

def plain(nm):
    """plain C identifier of a decorated name: _foo, ?foo@@YAHXZ, ?method@Class@@QAEXXZ -> foo / Class::method"""
    if nm.startswith('?'):
        parts = nm[1:].split('@@')[0].split('@')
        return '::'.join(reversed(parts))
    if nm.startswith('__imp__'):
        return None
    if nm.startswith('_'):
        return nm[1:].split('@')[0]
    return nm

if __name__ == '__main__':
    for p in sys.argv[1:]:
        de, un, co = externals(p)
        for n in sorted(de): print('D', n)
        for n in sorted(co): print('C', n, co[n])
        for n in sorted(un): print('U', n)
