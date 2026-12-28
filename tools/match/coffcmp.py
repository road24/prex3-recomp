#!/usr/bin/env python3
"""coffcmp.py OBJ... --exe EXE --lo VA --hi VA
For every function symbol of each COFF .obj (.text section), mask the relocation sites and find the best
placement in EXE[lo:hi] (fewest differing bytes). Prints per function: best VA, differing bytes, length."""
import struct, sys, argparse

def pe_text(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    szopt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    o = pe + 24 + szopt
    secs = []
    for i in range(nsec):
        n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, o + 40 * i)
        secs.append((n.rstrip(b'\0'), base + va, vs, rp, rs))
    return d, secs

def va_bytes(d, secs, lo, hi):
    for n, va, vs, rp, rs in secs:
        if va <= lo and hi <= va + vs:
            return d[rp + (lo - va): rp + (hi - va)]
    raise SystemExit('range not in a section')

def coff_funcs(path):
    d = open(path, 'rb').read()
    mach, nsec, ts, symp, nsym, optsz, ch = struct.unpack_from('<HHIIIHH', d, 0)
    secs = []
    o = 20 + optsz
    for i in range(nsec):
        name, vs, va, rs, rp, rrp, lnp, nrel, nln, fl = struct.unpack_from('<8sIIIIIIHHI', d, o + 40 * i)
        secs.append(dict(name=name.rstrip(b'\0'), size=rs, raw=rp, relp=rrp, nrel=nrel, flags=fl))
    strtab = d[symp + 18 * nsym:]
    def sname(b):
        if b[:4] == b'\0\0\0\0':
            off = struct.unpack('<I', b[4:8])[0]
            e = strtab.index(b'\0', off)
            return strtab[off:e].decode()
        return b.rstrip(b'\0').decode()
    syms = []
    i = 0
    while i < nsym:
        b = d[symp + 18 * i: symp + 18 * i + 18]
        nm = sname(b[:8]); val, sec, typ, sc, aux = struct.unpack_from('<IhHBB', b, 8)
        if nm.startswith('?'):          # C++ mangled name (?name@Class@@...): the harness matches by the plain name
            nm = '_' + nm[1:].split('@')[0]
        syms.append((nm, val, sec, typ, sc, i))
        i += 1 + aux
    funcs = []
    for nm, val, sec, typ, sc, idx in syms:
        if sec > 0 and (typ & 0xf0) == 0x20:   # DTYPE_FUNCTION
            funcs.append((nm, sec - 1, val))
    out = []
    for nm, s, val in funcs:
        sx = secs[s]
        starts = sorted(v for _, ss, v in funcs if ss == s)
        nxt = [v for v in starts if v > val]
        end = nxt[0] if nxt else sx['size']
        code = bytearray(d[sx['raw'] + val: sx['raw'] + end])
        mask = bytearray(b'\1' * len(code))
        for r in range(sx['nrel']):
            va, si, ty = struct.unpack_from('<IIH', d, sx['relp'] + 10 * r)
            if val <= va < end:
                n = 4 if ty in (6, 0x14, 7) else 0   # DIR32, REL32, DIR32NB
                for k in range(n):
                    if va - val + k < len(mask): mask[va - val + k] = 0
        # strip trailing alignment padding (nop / int3) after the last ret
        while len(code) > 1 and code[-1] in (0x90, 0xcc) and len(code) > 0:
            code.pop(); mask.pop()
        out.append((nm, bytes(code), bytes(mask)))
    return out

def best(code, mask, hay, lo):
    n = len(code)
    idx = [i for i in range(n) if mask[i]]
    bestd, bestp = len(idx) + 1, -1
    for p in range(0, len(hay) - n + 1):
        diff = 0
        for i in idx:
            if hay[p + i] != code[i]:
                diff += 1
                if diff >= bestd: break
        if diff < bestd:
            bestd, bestp = diff, p
    return bestd, lo + bestp

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--exe', required=True)
    ap.add_argument('--lo', type=lambda x: int(x, 0), required=True)
    ap.add_argument('--hi', type=lambda x: int(x, 0), required=True)
    a = ap.parse_args()
    d, secs = pe_text(a.exe)
    hay = va_bytes(d, secs, a.lo, a.hi)
    for o in a.objs:
        for nm, code, mask in coff_funcs(o):
            if len(code) < 8: continue
            diff, va = best(code, mask, hay, a.lo)
            tot = sum(mask)
            print('%-22s %-28s len=%4d cmp=%4d diff=%4d at 0x%08x %s' % (o.split('/')[-1], nm, len(code), tot, diff, va, 'MATCH' if diff == 0 else ''))
