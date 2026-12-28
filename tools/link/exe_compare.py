#!/usr/bin/env python3
"""exe_compare.py ORIGINAL REBUILT [--section NAME] [--map MAP] [--relocs EXE] [--functions TSV] [--ranges N] [--funcs] [--no-mask]
Byte comparison of two PE files, section by section, at equal virtual addresses.
  per section   virtual size of both, bytes compared, bytes that differ, and the differing ranges (the first N,
                default 40; neighbouring differences closer than 8 bytes are one range), each with the function of
                tools/functions.tsv that contains it
  per function  (needs the linker map of REBUILT: --map, default REBUILT with the extension .map) whether each function
                of tools/functions.tsv is at its original address; --funcs lists the ones that are not
  header        entry point, image size, section table
  address fields (needs a link of REBUILT that kept its relocation table: --relocs, default REBUILT with the extension
                .reloc.EXE, as tools/link/build.sh writes it) a differing byte inside a 4-byte absolute address that
                points into another section than .text is counted apart: such a field differs because the item it names
                (a string, a table, an import slot) sits elsewhere in .rdata/.data, not because the code differs. The
                ranges listed first are the other differences; the address fields follow as one line per target section.
  file          (without --section) every byte of the two FILES, by region: DOS header and stub, Rich header, PE
                headers field by field (time stamp, checksum, ...), section table, and the raw data of each section
                including the padding after its virtual size; then the patch sites and the MD5 of both files. This
                is the complete list of differences: what it does not name is equal.
The original is the PC-hack build: the bytes its patch changed are not compared (unless --no-mask). The sites are read
from tools/match/modmatch.py (PATCHED_SITES: 5 bytes each, `call lockchip_self_test` -> `mov eax,1`; PATCHED_BYTES: 1
byte each). The exit status is 0 when the compared sections are identical after masking, 1 otherwise."""
import os, re, struct, sys, bisect

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

def patch_sites():
    """-> set of VAs the PC-hack patch changed, from the lists in tools/match/modmatch.py"""
    src = open(os.path.join(ROOT, 'tools', 'match', 'modmatch.py')).read()
    def lst(name):
        m = re.search(r'^%s\s*=\s*\[([^\]]*)\]' % name, src, re.M)
        return [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', m.group(1))] if m else []
    s = set()
    for a in lst('PATCHED_SITES'): s.update(range(a, a + 5))
    s.update(lst('PATCHED_BYTES'))
    return s

class PE:
    def __init__(self, path):
        self.d = d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        nsec, = struct.unpack_from('<H', d, pe + 6); szopt, = struct.unpack_from('<H', d, pe + 20)
        self.entry = struct.unpack_from('<I', d, pe + 24 + 16)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        self.image = struct.unpack_from('<I', d, pe + 24 + 56)[0]
        self.secs = {}; self.order = []
        o = pe + 24 + szopt
        for i in range(nsec):
            n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, o + 40 * i)
            n = n.rstrip(b'\0').decode('latin-1')
            self.secs[n] = (self.base + va, vs, rp, rs); self.order.append(n)
    def bytes(self, name):
        """the section's virtual contents (file bytes, zero-filled up to the virtual size)"""
        va, vs, rp, rs = self.secs[name]
        b = self.d[rp: rp + min(vs, rs)]
        return va, b + b'\0' * (vs - len(b))

def file_regions(pe):
    """-> [(file offset, size, name)] covering the whole file: headers by field, section table entries, section raw data"""
    d = pe.d; e = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, = struct.unpack_from('<H', d, e + 6); szopt, = struct.unpack_from('<H', d, e + 20)
    rich = d.find(b'Rich', 0x40, e)
    reg = [(0, 0x40, 'DOS header')]
    if rich >= 0:
        # the Rich header starts at 0x80 (after the 64-byte DOS stub program) and ends 8 bytes after "Rich", zero padded
        reg += [(0x40, 0x40, 'DOS stub'), (0x80, e - 0x80, 'Rich header (0x80 up to the PE signature)')]
    else: reg.append((0x40, e - 0x40, 'DOS stub'))
    reg += [(e, 4, 'PE signature'), (e + 4, 2, 'Machine'), (e + 6, 2, 'NumberOfSections'), (e + 8, 4, 'TimeDateStamp'),
            (e + 12, 8, 'symbol table pointer and count'), (e + 20, 2, 'SizeOfOptionalHeader'), (e + 22, 2, 'Characteristics')]
    o = e + 24
    names = [(0, 2, 'Magic'), (2, 2, 'linker version'), (4, 4, 'SizeOfCode'), (8, 4, 'SizeOfInitializedData'), (12, 4, 'SizeOfUninitializedData'),
             (16, 4, 'AddressOfEntryPoint'), (20, 4, 'BaseOfCode'), (24, 4, 'BaseOfData'), (28, 4, 'ImageBase'), (32, 4, 'SectionAlignment'),
             (36, 4, 'FileAlignment'), (40, 4, 'OS version'), (44, 4, 'image version'), (48, 4, 'subsystem version'), (52, 4, 'Win32VersionValue'),
             (56, 4, 'SizeOfImage'), (60, 4, 'SizeOfHeaders'), (64, 4, 'CheckSum'), (68, 2, 'Subsystem'), (70, 2, 'DllCharacteristics'),
             (72, 16, 'stack and heap sizes'), (88, 4, 'LoaderFlags'), (92, 4, 'NumberOfRvaAndSizes')]
    dirs = ['export', 'import', 'resource', 'exception', 'security', 'base relocation', 'debug', 'architecture', 'global pointer', 'TLS',
            'load config', 'bound import', 'IAT', 'delay import', 'COM descriptor', 'reserved']
    for off, sz, nm in names: reg.append((o + off, sz, nm))
    for i in range((szopt - 96) // 8): reg.append((o + 96 + 8 * i, 8, 'data directory %d (%s)' % (i, dirs[i] if i < 16 else '?')))
    st = o + szopt; raws = []
    for i in range(nsec):
        n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, st + 40 * i)
        n = n.rstrip(b'\0').decode('latin-1')
        reg.append((st + 40 * i, 40, 'section table entry %s' % n)); raws.append((rp, rs, n, vs, va))
    end = st + 40 * nsec
    first = min([r[0] for r in raws if r[1]] + [len(d)])
    reg.append((end, first - end, 'header padding'))
    for rp, rs, n, vs, va in sorted(raws):
        if not rs: continue
        used = min(vs, rs)
        reg.append((rp, used, 'section %s data' % n))
        if rs > used: reg.append((rp + used, rs - used, 'section %s padding after its virtual size' % n))
    last = max([r[0] + r[1] for r in raws] + [end])
    if len(d) > last: reg.append((last, len(d) - last, 'bytes after the last section'))
    return reg

def compare_files(A, B, masked):
    """byte comparison of the two files by region; -> number of differing bytes outside the patch sites"""
    import hashlib
    print('file          original %d bytes  rebuilt %d bytes  %s' % (len(A.d), len(B.d), 'equal size' if len(A.d) == len(B.d) else 'DIFFERENT SIZE'))
    ra, rb = file_regions(A), file_regions(B)
    if [(o, z, n) for o, z, n in ra] != [(o, z, n) for o, z, n in rb]:
        print('  the two files are not laid out alike (headers or section table differ): regions of the original are used')
    off_va = []                                   # file offset -> VA, for the patch sites
    for n in A.order:
        va, vs, rp, rs = A.secs[n]; off_va.append((rp, rs, va))
    def va_of(o):
        for rp, rs, va in off_va:
            if rp <= o < rp + rs: return va + o - rp
        return None
    total = npatch = 0
    for o, z, name in ra:
        x = A.d[o:o + z]; y = B.d[o:o + z]
        if x == y: continue
        idx = [i for i in range(min(len(x), len(y))) if x[i] != y[i]]
        pat = [i for i in idx if va_of(o + i) in masked]
        rest = [i for i in idx if va_of(o + i) not in masked]
        npatch += len(pat)
        if rest or len(x) != len(y):
            total += len(rest) + abs(len(x) - len(y))
            print('  %-44s file 0x%06x  %d of %d bytes differ' % (name, o, len(rest), z))
            if z <= 8: print('      original %s  rebuilt %s' % (x.hex(), y.hex()))
    print('  patch sites (PC hack, tools/link/apply_pchack.py): %d bytes differ' % npatch)
    print('  bytes that differ outside the patch sites: %d' % total)
    ma, mb = hashlib.md5(A.d).hexdigest(), hashlib.md5(B.d).hexdigest()
    print('  md5 original %s  rebuilt %s  %s' % (ma, mb, 'IDENTICAL FILES' if ma == mb else 'different'))
    return total + npatch

def reloc_sites(path):
    """-> sorted VAs of the 4-byte absolute address fields (HIGHLOW base relocations) of a PE linked with /fixed:no"""
    p = PE(path); d = p.d
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    rva, size = struct.unpack_from('<II', d, pe + 24 + 96 + 8 * 5)
    out = []
    for n in p.order:
        va, vs, rp, rs = p.secs[n]
        if va - p.base <= rva < va - p.base + max(vs, rs):
            o = rp + rva - (va - p.base); end = o + size
            while o + 8 <= end:
                page, bs = struct.unpack_from('<II', d, o)
                if bs < 8: break
                for k in range((bs - 8) // 2):
                    e, = struct.unpack_from('<H', d, o + 8 + 2 * k)
                    if e >> 12 == 3: out.append(p.base + page + (e & 0xfff))
                o += bs
    return sorted(out)

def read_functions(path):
    fn = []
    for ln in open(path):
        p = ln.split()
        if len(p) >= 2 and re.fullmatch(r'[0-9a-fA-F]{8}', p[0]): fn.append((int(p[0], 16), p[1]))
    return sorted(fn)

def read_map(path):
    """-> {plain function name: set of addresses}, plain names as tools/link/mapsym.py makes them"""
    sys.path.insert(0, HERE)
    import mapsym
    out = {}
    for ad, nm, k, ob, dec in mapsym.read_map(path):
        if k == 'f': out.setdefault(nm.split('::')[-1], set()).add(ad)
    return out

# names the compiler makes for a class and the names tools/functions.tsv uses for them (as tools/match/modmatch.py)
COMPILER_MADE = {'?0MediaPlayer': 'media_player_ctor', '?1MediaPlayer': 'media_player_dtor', '?_GMediaPlayer': 'media_player_scalar_dtor',
                 '?_EMediaPlayer': 'media_player_scalar_dtor', '?0Han': 'han_ctor', '?1Han': 'han_dtor', '?_GHan': 'han_scalar_deleting_dtor',
                 '?_EHan': 'han_scalar_deleting_dtor', '?0LogObject': 'log_object_ctor', '?1LogObject': 'log_object_dtor',
                 '?_GLogObject': 'log_object_scalar_deleting_dtor', '?_ELogObject': 'log_object_scalar_deleting_dtor'}

def main():
    a = sys.argv[1:]
    def opt(name, default=None):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return v
        return default
    def flag(name):
        if name in a: a.remove(name); return True
        return False
    only = opt('--section'); mapf = opt('--map'); relf = opt('--relocs'); tsv = opt('--functions', os.path.join(ROOT, 'tools', 'functions.tsv'))
    nranges = int(opt('--ranges', '40')); listf = flag('--funcs'); nomask = flag('--no-mask')
    if len(a) != 2: raise SystemExit(__doc__)
    A, B = PE(a[0]), PE(a[1])
    if relf is None:
        g = os.path.splitext(a[1])[0] + '.reloc.EXE'
        relf = g if os.path.exists(g) else None
    field = {}                                   # VA of a byte inside an address field -> VA of the field
    if relf:
        for r in reloc_sites(relf):
            for k in range(4): field[r + k] = r
    def section_of(va, pe):
        for n in pe.order:
            s0, vs, rp, rs = pe.secs[n]
            if s0 <= va < s0 + max(vs, 1): return n
        return '?'
    masked = set() if nomask else patch_sites()
    fn = read_functions(tsv) if os.path.exists(tsv) else []
    starts = [x[0] for x in fn]
    def where(va):
        i = bisect.bisect_right(starts, va) - 1
        return '%s+0x%x' % (fn[i][1], va - fn[i][0]) if i >= 0 else '?'
    print('entry point   original %08x  rebuilt %08x  %s' % (A.base + A.entry, B.base + B.entry, 'equal' if A.entry == B.entry and A.base == B.base else 'DIFFERENT'))
    print('image size    original %08x  rebuilt %08x  %s' % (A.image, B.image, 'equal' if A.image == B.image else 'DIFFERENT'))
    bad = 0
    for n in A.order:
        if only and n != only: continue
        if n not in B.secs:
            print('section %-7s not in the rebuilt file' % n); bad += 1; continue
        va, x = A.bytes(n); vb, y = B.bytes(n)
        print('section %-7s original %08x v=%x  rebuilt %08x v=%x' % (n, va, len(x), vb, len(y)))
        if va != vb:
            print('  starts at another address: not compared'); bad += 1; continue
        m = min(len(x), len(y)); diffs = [i for i in range(m) if x[i] != y[i] and (va + i) not in masked]
        nmask = sum(1 for i in range(m) if (va + i) in masked); patched = sum(1 for i in range(m) if (va + i) in masked and x[i] != y[i])
        extra = abs(len(x) - len(y))
        # differences inside an absolute address that points out of this section: they follow the other section's layout
        addr = {}; rest = []
        for i in diffs:
            f = field.get(va + i)
            if f is not None and f - va + 4 <= m:
                t = struct.unpack_from('<I', y, f - va)[0]; ts = section_of(t, B)
                if ts != n and ts != '?':
                    addr.setdefault(ts, set()).add(f); continue
            rest.append(i)
        naddr = len(diffs) - len(rest)
        print('  compared %d bytes: %d differ%s; %d patch-site bytes not compared (%d of them differ)' % (
            m, len(diffs), (', and the sizes differ by %d' % extra) if extra else '', nmask, patched))
        if relf:
            print('  of the %d: %d outside address fields, %d inside address fields that point into another section' % (len(diffs), len(rest), naddr))
            for ts in sorted(addr): print('    %d address fields with a target in %s differ' % (len(addr[ts]), ts))
        if diffs or extra: bad += 1
        diffs = rest
        rs = []
        for i in diffs:
            if rs and i - rs[-1][1] <= 8: rs[-1][1] = i
            else: rs.append([i, i])
        for lo, hi in rs[:nranges]:
            cnt = sum(1 for i in diffs if lo <= i <= hi)
            print('  %08x-%08x  %5d bytes differ  %s' % (va + lo, va + hi, cnt, where(va + lo) if n == '.text' else ''))
        if len(rs) > nranges: print('  ... %d more ranges (%d in all)' % (len(rs) - nranges, len(rs)))
    if mapf is None:
        g = os.path.splitext(a[1])[0] + '.map'
        mapf = g if os.path.exists(g) else None
    if mapf and fn and (not only or only == '.text'):
        reb = read_map(mapf)
        for k, v in list(reb.items()):
            if k in COMPILER_MADE: reb.setdefault(COMPILER_MADE[k], set()).update(v)
        at = notat = missing = 0; rows = []
        for ad, nm in fn:
            if nm in reb:
                if ad in reb[nm]: at += 1
                else: notat += 1; rows.append('  %08x  rebuilt %s  %s' % (ad, ','.join('%08x' % v for v in sorted(reb[nm])), nm))
            else:
                missing += 1; rows.append('  %08x  no symbol of this name in the map  %s' % (ad, nm))
        print('functions (%s, %d entries): %d at the original address, %d at another address, %d without a symbol of that name in the map' % (
            os.path.basename(tsv), len(fn), at, notat, missing))
        if listf:
            for r in rows: print(r)
    elif not mapf:
        print('functions: no linker map (--map), per-function addresses not checked')
    if not only:
        fd = compare_files(A, B, masked)
        return 1 if (bad or fd) else 0
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())
