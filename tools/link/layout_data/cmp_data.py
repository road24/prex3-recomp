#!/usr/bin/env python3
"""cmp_data.py ORIGINAL REBUILT [--section NAME] [--ranges N] [--map REBUILT.map]
Byte comparison of the sections of two PE32 files at equal addresses. Per section: raw size, differing bytes, and the
first N differing ranges (default 12; ranges closer than 8 bytes are joined). Sections are paired by name.
.rdata is split into its parts (import address table, data, import directory and names) because the parts have
different causes. For .data only the initialised part exists in the file (the rest is zero-fill).
Known patch sites of the PC-hack binary (tools/match/modmatch.py PATCHED_SITES, PATCHED_BYTES) are masked in .text.
With --map each range is followed by the public symbol of the rebuilt EXE at or before its start."""
import bisect, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe import PE
PATCHED = [(0x404543, 5), (0x410d60, 5), (0x417a06, 5), (0x4174bd, 1), (0x4174c4, 1), (0x418871, 1), (0x41888c, 1), (0x41889d, 1)]

args = sys.argv[1:]; only = None; nr = 12; mapf = None
for opt in ('--section', '--ranges', '--map'):
    if opt in args:
        i = args.index(opt); v = args[i + 1]; del args[i:i + 2]
        if opt == '--section': only = v
        elif opt == '--ranges': nr = int(v)
        else: mapf = v
o, r = PE(args[0]), PE(args[1])
syms = []
if mapf:
    for line in open(mapf, encoding='latin-1'):
        m = re.match(r' 000\d:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ', line)
        if m: syms.append((int(m.group(2), 16), m.group(1)))
    syms.sort()
def sym(a):
    if not syms: return ''
    i = bisect.bisect_right(syms, (a, '\x7f')) - 1
    return '  %s+%#x' % (syms[i][1], a - syms[i][0]) if i >= 0 else ''
def compare(label, lo, hi):
    a = o.get(lo, hi - lo); b = r.get(lo, hi - lo)
    mask = bytearray(b'\1' * (hi - lo))
    for va, n in PATCHED:
        for k in range(va, va + n):
            if lo <= k < hi: mask[k - lo] = 0
    d = [i for i in range(hi - lo) if mask[i] and a[i] != b[i]]
    print('%-22s %08x-%08x %7d bytes, %6d differ%s' % (label, lo, hi, hi - lo, len(d), '' if d else '  IDENTICAL'))
    rs = []
    for i in d:
        if rs and i - rs[-1][1] <= 8: rs[-1][1] = i
        else: rs.append([i, i])
    for s, e in rs[:nr]:
        print('    %08x-%08x %5d  orig %s  rebuilt %s%s' % (lo + s, lo + e + 1, e - s + 1, a[s:s + 8].hex(), b[s:s + 8].hex(), sym(lo + s)))
    if len(rs) > nr: print('    ... %d more ranges' % (len(rs) - nr))
    return len(d)
total = 0
for name, va, vs, rs_, rp in o.secs:
    if only and name != only: continue
    x = r.sec(name)
    if x is None: print('%s: not in the rebuilt file' % name); continue
    if (va, rs_) != (x[1], x[3]): print('%s: address or raw size differ (%#x %#x / %#x %#x)' % (name, va, rs_, x[1], x[3]))
    if vs != x[2]: print('%s: virtual size %#x, rebuilt %#x (%+d)' % (name, vs, x[2], x[2] - vs))
    n = min(rs_, x[3])
    if name == '.rdata':
        iat = o.dirs[12]; imp = o.dirs[1]
        cuts = [va, o.base + iat[0] + iat[1], o.base + imp[0], va + n]
        for label, lo, hi in zip(('.rdata IAT', '.rdata data', '.rdata import dir'), cuts, cuts[1:]): total += compare(label, lo, hi)
    else:
        total += compare(name, va, va + n)
print('total differing bytes: %d' % total)
