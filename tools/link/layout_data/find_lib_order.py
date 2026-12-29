#!/usr/bin/env python3
"""find_lib_order.py ORIGINAL_EXE LINK_WORK [VC6_LIB_DIR] : evidence for lib_order.txt.
For every library member in LINK_WORK/PIU32_REBUILT.map (libc, zlib, libpng, strmiids, uuid): the lowest address at which
one of its .text sections (relocation sites masked) occurs exactly once in the original's .text, the number of sections
found / present, and the member's path. Sort the output to get the order. Caveat: a section whose bytes also exist in
another member is found at that member's copy (a_cmp's helper = a_map's); lib_order.txt documents the corrections and
the members without code."""
import sys, re, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coff import Coff, archive_members
from pe import PE
W = sys.argv[2]; VCLIB = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '.toolchains', 'vc6', 'VC98', 'Lib')
o = PE(sys.argv[1])
n, a0, vs, rs, rp = o.sec('.text'); im = o.d[rp:rp+rs]
used = []
for line in open(W + '/PIU32_REBUILT.map', encoding='latin-1'):
    m = re.match(r' 000[1-3]:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) (?:f )?(?:i )?\s*(\S+)$', line)
    if m and m.group(3) not in used: used.append(m.group(3))
libs = {'libc': VCLIB + '/LIBC.LIB', 'zlib': W+'/obj/zlib.lib', 'libpng': W+'/obj/libpng.lib',
        'strmiids': VCLIB + '/STRMIIDS.LIB', 'uuid': VCLIB + '/UUID.LIB'}
cache = {}
def member(lib, mem):
    if lib not in cache:
        p = libs[lib]
        if not os.path.exists(p):
            d = os.path.dirname(p); c = [f for f in os.listdir(d) if f.lower() == os.path.basename(p).lower()]; p = d + '/' + c[0]
        cache[lib] = {}
        for nm, b in archive_members(p):
            cache[lib].setdefault(os.path.basename(nm.replace('\\', '/')).lower(), (nm, b))
    return cache[lib].get(mem.lower())
for k in used:
    if ':' not in k: continue
    lib, mem = k.split(':', 1)
    if lib not in libs: continue
    full, b = member(lib, mem)
    c = Coff(b)
    if not c.ok: print('%s\tNOTCOFF' % k); continue
    best = []
    tot = 0
    for sec in c.secs:
        if not (sec.flags & 0x20) or not sec.data: continue
        tot += 1
        data = sec.data; mask = bytearray(b'\1' * len(data))
        for off, si, ty in sec.relocs:
            for j in range(4):
                if off + j < len(mask): mask[off + j] = 0
        pat = b''.join(re.escape(data[i:i+1]) if mask[i] else b'.' for i in range(len(data)))
        res = [m.start() for m in re.finditer(b'(?=(' + pat + b'))', im, re.S)]
        if len(res) == 1: best.append(a0 + res[0])
    print('%s\t%s\t%d/%d\t%s' % ('%08x' % min(best) if best else 'NONE', k, len(best), tot, full))
