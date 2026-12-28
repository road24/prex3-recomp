#!/usr/bin/env python3
"""explode.py FUNCTIONS_TSV OUTDIR OBJ...
Give every game function its place in the link: the original lays the game code out function by function at fixed
addresses, with objects that are not this repository's modules (the modules are address ranges cut by subsystem, and a
few functions of one module sit inside another module's range). The VC6 linker places non-COMDAT `.text` sections in
command-line order, so this script takes each function out of its module object and writes it as an object of its
own:
  OUTDIR/fn/<original address>.obj   one per function that has an address in FUNCTIONS_TSV: its code (the COMDAT
                                     section the compiler made with /Gy) as an ordinary 16-byte aligned `.text`
                                     section, padded with nop to the alignment like the original; not COMDAT, so the
                                     linker neither folds identical functions (the original has not folded
                                     eeprom_end_read/eeprom_end_command) nor drops unreferenced ones. The three
                                     scalar deleting destructors (??_G...) stay COMDAT: the compiler makes them
                                     COMDAT without /Gy too
  OUTDIR/rest/<module>.obj           the module without those sections: data, tables, static initializer entries and
                                     the functions without an original address (still COMDAT: dropped when unreferenced)
  OUTDIR/order.txt                   the function objects in original address order (the order to link them in)
The code bytes and relocations are copied unchanged. References between the two halves of a module that went through
object-local symbols (string literals `$SG`, section symbols, labels) become external symbols with generated names
(`__xs_<module>_<n>` defined in the rest object, `__xf_<module>_<n>` defined in the function object).
Names: tools/functions.tsv plain names; a C++ member is matched by its member name; constructors and destructors
through the table of tools/match/modmatch.py. A name the tsv lists twice (a `jmp` thunk and its target) is the target;
the thunk is `thunk_<name>`."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coffsyms import plain

COMPILER_MADE = {'?0MediaPlayer': 'media_player_ctor', '?1MediaPlayer': 'media_player_dtor', '?_GMediaPlayer': 'media_player_scalar_dtor',
                 '?0Han': 'han_ctor', '?1Han': 'han_dtor', '?_GHan': 'han_scalar_deleting_dtor',
                 '?0LogObject': 'log_object_ctor', '?1LogObject': 'log_object_dtor', '?_GLogObject': 'log_object_scalar_deleting_dtor'}
COMDAT, ALIGN_MASK, ALIGN16 = 0x1000, 0x00f00000, 0x00500000

def read_tsv(path):
    """-> {name: address}; of a name listed twice the higher address keeps the name and the lower is thunk_<name>"""
    rows = []
    for ln in open(path):
        p = ln.split()
        if len(p) >= 2 and len(p[0]) == 8:
            try: rows.append((int(p[0], 16), p[1]))
            except ValueError: pass
    by = {}
    for a, n in rows: by.setdefault(n, []).append(a)
    out = {}
    for n, al in by.items():
        al = sorted(set(al))
        out[n] = al[-1]
        if len(al) == 2: out.setdefault('thunk_' + n, al[0])
    return out

class Obj:
    def __init__(self, path):
        self.path = path; self.d = d = open(path, 'rb').read()
        self.mach, nsec, self.ts, symp, nsym, optsz, self.ch = struct.unpack_from('<HHIIIHH', d, 0)
        self.secs = []
        for i in range(nsec):
            name, vs, va, rs, rp, relp, lnp, nrel, nln, fl = struct.unpack_from('<8sIIIIIIHHI', d, 20 + optsz + 40 * i)
            raw = d[rp: rp + rs] if rp and not (fl & 0x80) else b''
            rel = [struct.unpack_from('<IIH', d, relp + 10 * k) for k in range(nrel)]
            self.secs.append(dict(name=name, vs=vs, va=va, rs=rs, raw=raw, rel=rel, flags=fl, has_raw=bool(rp)))
        self.strtab = d[symp + 18 * nsym:]
        self.strtab = self.strtab[:struct.unpack_from('<I', self.strtab, 0)[0]] if len(self.strtab) >= 4 else b'\4\0\0\0'
        self.syms = [bytearray(d[symp + 18 * i: symp + 18 * i + 18]) for i in range(nsym)]   # raw records, aux included
        self.main = []; i = 0                                                             # indices of non-aux records
        while i < nsym:
            self.main.append(i); i += 1 + self.syms[i][17]
    def name(self, i):
        b = bytes(self.syms[i][:8])
        if b[:4] == b'\0\0\0\0':
            o = struct.unpack('<I', b[4:8])[0]; return self.strtab[o: self.strtab.index(b'\0', o)].decode('latin-1')
        return b.rstrip(b'\0').decode('latin-1')
    def info(self, i):
        return struct.unpack_from('<IhHBB', self.syms[i], 8)          # value, section, type, class, naux

class Strtab:
    def __init__(self, base=b'\0\0\0\0'):
        self.b = bytearray(base)
    def name8(self, s):
        e = s.encode('latin-1')
        if len(e) <= 8: return e.ljust(8, b'\0')
        o = len(self.b); self.b += e + b'\0'; return struct.pack('<II', 0, o)
    def bytes(self):
        struct.pack_into('<I', self.b, 0, len(self.b)); return bytes(self.b)

def write_obj(path, mach, ts, secs, symrecs, strtab):
    """secs: dicts name(8 bytes) vs va raw rel flags rs has_raw; symrecs: list of 18-byte records"""
    n = len(secs); off = 20 + 40 * n; out = []; hdrs = []
    for s in secs:
        rp = relp = 0
        if s['raw'] or (s['has_raw'] and s['rs'] and not (s['flags'] & 0x80)):
            rp = off; out.append(s['raw']); off += len(s['raw'])
        if s['rel']:
            relp = off; blob = b''.join(struct.pack('<IIH', *r) for r in s['rel']); out.append(blob); off += len(blob)
        rs = len(s['raw']) if s['raw'] else s['rs']
        hdrs.append(struct.pack('<8sIIIIIIHHI', s['name'], s['vs'], s['va'], rs, rp, relp, 0, len(s['rel']), 0, s['flags']))
    with open(path, 'wb') as f:
        f.write(struct.pack('<HHIIIHH', mach, n, ts, off, len(symrecs), 0, 0))
        f.write(b''.join(hdrs)); f.write(b''.join(out)); f.write(b''.join(bytes(r) for r in symrecs)); f.write(strtab)

def symrec(name8, value, sec, typ, cls, naux=0):
    return bytearray(name8 + struct.pack('<IhHBB', value, sec, typ, cls, naux))

DEAD = symrec(b'.dead\0\0\0', 0, -1, 0, 3)

def explode(o, addr_of, outdir, order):
    mod = os.path.splitext(os.path.basename(o.path))[0]
    tag = ''.join(c if c.isalnum() else '_' for c in mod)
    # sections to take out: COMDAT .text whose function has an original address
    take = {}                                          # 0-based section index -> original address
    for i in o.main:
        val, sec, typ, cls, naux = o.info(i)
        if cls == 2 and sec > 0 and (typ & 0xf0) == 0x20 and val == 0:
            s = o.secs[sec - 1]
            if s['name'].rstrip(b'\0') == b'.text' and s['flags'] & COMDAT:
                nm = (plain(o.name(i)) or '').split('::')[-1]; nm = COMPILER_MADE.get(nm, nm)
                if nm in addr_of and (sec - 1) not in take: take[sec - 1] = addr_of[nm]
    used = {}
    for si, a in take.items():
        if a in used: raise SystemExit('%s: two functions for address %08x' % (o.path, a))
        used[a] = si
    # who references what, to find the object-local symbols that cross the cut
    ref_from_fn = set(); ref_from_rest = set()
    for si, s in enumerate(o.secs):
        for va, sym, ty in s['rel']: (ref_from_fn if si in take else ref_from_rest).add(sym)
    rest_strtab = Strtab(o.strtab); rest_syms = [bytearray(r) for r in o.syms]; appended = []
    xs = {}                                            # local symbol index defined in the rest -> external name
    xf = {}                                            # local symbol index defined in a function section -> external name
    for i in o.main:
        val, sec, typ, cls, naux = o.info(i)
        if cls == 2 or cls == 105 or sec <= 0: continue
        if (sec - 1) in take:
            if i in ref_from_rest or any(i in [r[1] for r in o.secs[t]['rel']] for t in take if t != sec - 1): xf[i] = '__xf_%s_%d' % (tag, i)
        elif i in ref_from_fn:
            xs[i] = '__xs_%s_%d' % (tag, i)
            if o.secs[sec - 1]['flags'] & COMDAT:
                print('explode: %s: local symbol %s in a COMDAT section is referenced from a function' % (mod, o.name(i)))
    # ---- function objects
    for si, a in sorted(take.items(), key=lambda kv: kv[1]):
        s = o.secs[si]; st = Strtab(); recs = []; newidx = {}
        raw = s['raw'] + b'\x90' * (-len(s['raw']) % 16)
        # A function the compiler makes a COMDAT of even without function-level linking (a scalar deleting destructor,
        # ??_G...) stays a COMDAT (select any), as it was in the original's objects: the linker's identical-COMDAT
        # folding depends on the list of all code COMDATs of the link (see README.md, "COMDAT folding").
        always_comdat = any(o.info(i)[1] - 1 == si and o.info(i)[3] == 2 and o.name(i).startswith('??_G') for i in o.main)
        recs.append(symrec(b'.text\0\0\0', 0, 1, 0, 3, 1))
        recs.append(bytearray(struct.pack('<IHHIHB3x', len(raw), len(s['rel']), 0, 0, 0, 2 if always_comdat else 0)))
        for i in o.main:                               # symbols defined in this section
            val, sec, typ, cls, naux = o.info(i)
            if sec - 1 != si: continue
            if cls == 3 and val == 0 and naux == 1 and o.name(i) == '.text':
                newidx[i] = 0
                if i in xf: newidx[('x', i)] = len(recs); recs.append(symrec(st.name8(xf[i]), 0, 1, 0, 2))
                continue
            newidx[i] = len(recs)
            if cls == 2: recs.append(symrec(st.name8(o.name(i)), val, 1, typ, 2))
            elif i in xf: recs.append(symrec(st.name8(xf[i]), val, 1, typ, 2))
            else: recs.append(symrec(st.name8(o.name(i)), val, 1, typ, cls))
        rel = []
        for va, sym, ty in s['rel']:
            if sym not in newidx:
                val, sec, typ, cls, naux = o.info(sym)
                if cls in (2, 105): nm = o.name(sym)
                elif sec > 0 and (sec - 1) in take: nm = xf[sym]
                elif sec > 0: nm = xs[sym]
                else: raise SystemExit('%s: relocation against %s (class %d, section %d)' % (o.path, o.name(sym), cls, sec))
                newidx[sym] = len(recs); recs.append(symrec(st.name8(nm), 0, 0, typ if cls == 2 else 0, 2))
            rel.append((va, newidx[sym], ty))
        sec_out = dict(name=b'.text\0\0\0', vs=0, va=0, rs=len(raw), raw=raw, rel=rel, flags=(s['flags'] & ~(COMDAT | ALIGN_MASK)) | ALIGN16 | (COMDAT if always_comdat else 0), has_raw=True)
        p = os.path.join(outdir, 'fn', '%08x.obj' % a)
        write_obj(p, o.mach, o.ts, [sec_out], recs, st.bytes()); order.append((a, p))
    # ---- rest object: same symbol indices, the taken sections removed
    remap = {}; keep = []
    for si, s in enumerate(o.secs):
        if si not in take: remap[si + 1] = len(keep) + 1; keep.append(dict(s))
    for i in o.main:
        val, sec, typ, cls, naux = o.info(i)
        if sec > 0 and (sec - 1) in take:
            if cls == 2: rest_syms[i] = symrec(bytes(o.syms[i][:8]), 0, 0, typ, 2)
            elif i in xf: rest_syms[i] = symrec(rest_strtab.name8(xf[i]), 0, 0, 0, 2)
            else: rest_syms[i] = bytearray(DEAD)
            for k in range(naux): rest_syms[i + 1 + k] = bytearray(DEAD)
        elif sec > 0:
            struct.pack_into('<h', rest_syms[i], 12, remap[sec])
            if cls == 3 and naux == 1 and val == 0 and (o.secs[sec - 1]['flags'] & COMDAT):
                ln, nr, nl, ck, num, sel = struct.unpack_from('<IHHIHB', o.syms[i + 1], 0)
                if sel == 5:                           # associative COMDAT: follows another section
                    if (num - 1) in take:              # ... that left: keep it unconditionally
                        keep[remap[sec] - 1]['flags'] &= ~COMDAT; struct.pack_into('<HB', rest_syms[i + 1], 12, 0, 0)
                    else: struct.pack_into('<H', rest_syms[i + 1], 12, remap[num])
            if i in xs: appended.append(symrec(rest_strtab.name8(xs[i]), val, remap[sec], 0, 2))
    write_obj(os.path.join(outdir, 'rest', mod + '.obj'), o.mach, o.ts, keep, rest_syms + appended, rest_strtab.bytes())
    return len(take), len(xs), len(xf)

def main():
    tsv, outdir = sys.argv[1], sys.argv[2]
    addr_of = read_tsv(tsv)
    os.makedirs(os.path.join(outdir, 'fn'), exist_ok=True); os.makedirs(os.path.join(outdir, 'rest'), exist_ok=True)
    for sub in ('fn', 'rest'):
        for f in os.listdir(os.path.join(outdir, sub)):
            if f.endswith('.obj'): os.remove(os.path.join(outdir, sub, f))
    order = []; nf = nx = ny = 0; seen = {}
    for p in sys.argv[3:]:
        o = Obj(p); a, b, c = explode(o, addr_of, outdir, order); nf += a; nx += b; ny += c
    for a, p in order:
        if a in seen: raise SystemExit('address %08x: %s and %s' % (a, seen[a], p))
        seen[a] = p
    order.sort()
    with open(os.path.join(outdir, 'order.txt'), 'w') as f:
        for a, p in order: f.write('%08x\t%s\n' % (a, os.path.basename(p)))
    print('explode: %d functions in objects of their own, %d + %d local symbols made external' % (nf, nx, ny))

if __name__ == '__main__':
    main()
