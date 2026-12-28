#!/usr/bin/env python3
"""gen_data.py ORIGINAL_EXE PIU32_H FUNCTIONS_TSV OUT_OBJ REPORT --data OBJ... --code OBJ... [--libs OBJ...]
Writes OUT_OBJ, a COFF object that puts the game's initialised data at the addresses of the original EXE:
.rdata 0x004372d0-0x00437598 (floating constants, vtables) and .data 0x0043a0a0-0x00442600 (strings, tables).
It must be the FIRST object of the link, and the --data objects must not be linked (their contents are in OUT_OBJ).

Where the bytes come from: the COMPILED objects of the repository's sources.
  --data objects (link_strings.obj, game_tables.obj, lockchip_vectors.obj): every external data symbol is taken out of its
         section (bytes and relocations) and put at its original address, the one in the comment of its declaration in
         PIU32_H (`/* 0x0043a0a0 .data string */`).
  --code objects (the game modules) and the --data objects: every COMDAT data section (string literal ??_C@..., constant
         __real@..., vtable ??_7...) is copied as a COMDAT, in the order of the original addresses. The linker keeps the
         first definition of a COMDAT, so the copies in OUT_OBJ win and their order is the layout.
  --libs objects (the library members the link lists as objects): only read, to find the string literals a library
         shares with the game (see "literals shared with the libraries" below).
  Addresses of COMDATs and statics: datarefs.py (the operand the original has at each relocation site of a function that
         is byte-identical to the original) and the pointers of the original's tables.
Every byte is then compared with ORIGINAL_EXE. Only where the repository has no definition, or a wrong one, the original's
bytes are emitted instead; each such FALLBACK is listed in REPORT (and counted on stdout). Nothing else is copied.

OUT_OBJ's sections all have alignment 1 and carry their own padding, so the layout does not depend on the linker's
alignment rules. The linker starts .data on the first 16-byte boundary after the .CRT$X* tables; the first .data section
of OUT_OBJ starts with as many zero bytes as it takes to reach 0x0043a0a0 (the original's C++ initializer table has 26
entries; with the shorter table of today's code objects the padding keeps every later address).
A pointer of a table to a literal that the original does not have (the original points elsewhere) is retargeted to the
named global at the original's target, or replaced by the original's value, and listed as a FALLBACK."""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coff import Coff, Writer
from pe import PE
import datarefs

RDATA = (0x004372d0, 0x00437598)      # game part of .rdata: after the import address table, before winmain's SEH table
DATA = (0x0043a0a0, 0x00442600)       # game part of .data: after the .CRT$X* tables, before zlib's z_errmsg
XCU_ORIGINAL = 104                    # 26 entries
RD_FLAGS = 0x40000040 | 0x00100000    # initialised data, read, align 1
WR_FLAGS = 0xC0000040 | 0x00100000    # initialised data, read, write, align 1

def main():
    a = sys.argv[1:]
    exe, hdr, ftsv, out_obj, report = a[:5]
    rest = a[5:]; i = rest.index('--code'); data_paths = rest[1:i]; code_paths = rest[i + 1:]; lib_paths = []
    if '--libs' in code_paths:
        j = code_paths.index('--libs'); lib_paths = code_paths[j + 1:]; code_paths = code_paths[:j]
    pe = PE(exe); func_addr = datarefs.load_functions(ftsv)
    rep = []; fallbacks = []; problems = []; name_addr = []; wrong = []
    def region(addr):
        if RDATA[0] <= addr < RDATA[1]: return 'r'
        if DATA[0] <= addr < DATA[1]: return 'd'
        return None

    # ---- addresses of the named globals: comments of piu32.h -----------------------------------------------------------
    named_addr = {}
    pat = re.compile(r'^extern\s.*?([A-Za-z_][A-Za-z_0-9]*)\s*(?:\[[^\]]*\]\s*)*;\s*/\* (0x[0-9a-f]{8}) ')
    for line in open(hdr, encoding='latin-1'):
        m = pat.match(line)
        if m: named_addr['_' + m.group(1)] = int(m.group(2), 16)

    # ---- definitions in the objects -------------------------------------------------------------------------------------
    codes = [Coff(open(p, 'rb').read(), os.path.basename(p)) for p in code_paths]
    datas = [Coff(open(p, 'rb').read(), os.path.basename(p)) for p in data_paths]
    comdats = {}      # symbol -> (coff, sec)   first definition
    for c in codes + datas:
        for sec in c.secs:
            if not sec.is_comdat or not (sec.flags & 0xc0) or sec.name.startswith('.debug'): continue
            if sec.flags & 0x80: sec.data = bytes(sec.size)       # an all-zero literal ("") is an uninitialised COMDAT
            y = c.comdat_symbol(sec)
            if y is None or y.scl != 2: continue
            if y.name in comdats:
                if comdats[y.name][1].data != sec.data: problems.append('COMDAT %s differs between %s and %s' % (y.name, comdats[y.name][0].name, c.name))
                continue
            comdats[y.name] = (c, sec)
    named = {}        # symbol -> (coff, sec, value, extent)
    for c in datas:
        for sec in c.secs:
            if sec.is_comdat or not (sec.flags & 0x40) or sec.name.startswith(('.debug', '.drectve')): continue
            ys = sorted((y.value, y.name, y.scl) for y in c.syms if y.sec == sec.index and not (y.scl == 3 and y.naux))
            for k, (val, nm, scl) in enumerate(ys):
                nxt = [v for v, _, _ in ys[k + 1:] if v > val]
                if scl == 2: named[nm] = (c, sec, val, (nxt[0] if nxt else sec.size) - val)
    xcu = sum(sec.size for c in codes for sec in c.secs if sec.name == '.CRT$XCU')

    # ---- original addresses: relocation sites of identical functions ------------------------------------------------------
    refs, (nfun, nused) = datarefs.collect(pe, func_addr, code_paths)
    addr = {}         # external symbol -> original address
    for (o, nm), votes in refs.items():
        if o is None: addr[nm] = max(votes, key=votes.get)
    for nm, a_ in named_addr.items():
        if nm in addr and addr[nm] != a_ and region(a_):
            problems.append('%s: header says %#x, the code of the original refers to %#x' % (nm, a_, addr[nm]))
        addr[nm] = a_
    for nm in named:
        m = re.search(r'_([0-9a-f]{6,8})$', nm)
        if nm not in addr and m: addr[nm] = int(m.group(1), 16); name_addr.append(nm)
    statics = [(o, nm, max(v, key=v.get)) for (o, nm), v in refs.items() if o is not None and region(max(v, key=v.get))]

    # ---- items ------------------------------------------------------------------------------------------------------------
    def reloc_list(c, sec, lo, hi):
        """relocations of sec in [lo, hi): (offset - lo, target symbol name or None, addend, type)"""
        out = []
        for off, si, ty in sec.relocs:
            if not lo <= off < hi: continue
            y = c.symidx[si]; add = struct.unpack_from('<I', sec.data, off)[0]
            if y.scl == 105 and y.naux:      # weak external (a vtable's ??_E entry): its default, the symbol the linker uses
                y = c.symidx[struct.unpack_from('<I', y.aux, 0)[0]]
            if y.scl == 2: out.append((off - lo, y.name, add, ty)); continue
            # static target: resolve to the named symbol of the same object that contains it
            tgt = None
            for nm, (c2, s2, val, ext) in named.items():
                if c2 is c and s2.index == y.sec and val <= y.value + add < val + ext:
                    tgt = (nm, y.value + add - val); break
            if tgt is None: problems.append('%s: relocation to static %s cannot be resolved' % (c.name, y.name)); continue
            out.append((off - lo, tgt[0], tgt[1], ty))
        return out
    items = {}        # address -> dict(kind, name, size, data, relocs, src)
    def same_as_original(a_, it):
        orig = pe.get(a_, it['size']); mask = bytearray(b'\1' * it['size'])
        for off, tgt, add, ty in it['relocs']: mask[off:off + 4] = b'\0\0\0\0'
        return not any(mask[j] and it['data'][j] != orig[j] for j in range(it['size']))
    def place(a_, it):
        it.setdefault('aliases', [])
        if it['kind'] == 'comdat' and not same_as_original(a_, it):
            # a COMDAT whose contents are not the original's cannot be given the original's bytes under its own name (the
            # code object defines the same name): it is left to the linker and the original's bytes go in as a fallback
            wrong.append('%#010x %s (%s): contents differ from the original; not placed' % (a_, it['name'], it['src'])); return
        if a_ in items and items[a_]['name'] != it['name']:
            old = items[a_]
            # one object of the original known by two names (a named string of piu32_globals.c that a module also uses
            # as a literal): one COMDAT section carrying both symbols
            a, b = (old, it) if old['kind'] == 'comdat' else (it, old)
            n = min(a['size'], b['size'])
            if a['kind'] == 'comdat' and b['kind'] == 'named' and a['data'][:n] == b['data'][:n] and not any(b['data'][n:]) and not b['relocs']:
                a['aliases'] = a['aliases'] + [b['name']] + b['aliases']; items[a_] = a; return
            problems.append('%#x: both %s and %s' % (a_, old['name'], it['name'])); return
        items[a_] = it
    todo = []
    def add_symbol(nm):
        a_ = addr.get(nm)
        if a_ is None or not region(a_): return False
        if nm in named:
            c, sec, val, ext = named[nm]
            it = dict(kind='named', name=nm, size=ext, data=bytearray(sec.data[val:val + ext]), relocs=reloc_list(c, sec, val, val + ext), src=c.name)
        elif nm in comdats:
            c, sec = comdats[nm]
            it = dict(kind='comdat', name=nm, size=sec.size, data=bytearray(sec.data), relocs=reloc_list(c, sec, 0, sec.size), src=c.name,
                      sel=sec.comdat_sel or 2, was=sec.name)
        else: return False
        place(a_, it)
        if a_ in items: todo.append(a_)
        return True
    for nm in list(named) + list(comdats): add_symbol(nm)
    # pointers inside placed items give the addresses of symbols no code refers to (literals used only by a table)
    while todo:
        a_ = todo.pop(); it = items[a_]
        for off, tgt, add, ty in it['relocs']:
            if ty != 6 or tgt in addr: continue
            if off + 4 > it['size']: continue
            addr[tgt] = (struct.unpack('<I', pe.get(a_ + off, 4))[0] - add) & 0xffffffff
            add_symbol(tgt)
    unplaced_named = sorted(n for n in named if n not in addr or not region(addr[n]))
    unplaced_comdat = sorted(n for n in comdats if n not in addr or not region(addr[n]))

    # ---- literals shared with the libraries ------------------------------------------------------------------------------
    # The original's game strings were literals (COMDATs named after their contents), so a library object's literal with
    # the same contents was merged into the game's (libpng's "Read Error" is the game's string at 0x00441244). Here the
    # game's strings are named arrays; where a library object has a literal with exactly the contents of one, the array
    # is emitted as that COMDAT (plus its own name), and the linker drops the library's copy as the original's did.
    by_content = {}
    for a_, it in items.items():
        if it['kind'] == 'named' and not it['relocs'] and region(a_) == 'd':
            by_content.setdefault(bytes(it['data']).rstrip(b'\0') + b'\0', a_)
    for p in lib_paths:
        c = Coff(open(p, 'rb').read(), os.path.basename(p))
        for sec in c.secs:
            if not sec.is_comdat or not (sec.flags & 0x40) or sec.name != '.data': continue
            y = c.comdat_symbol(sec)
            if y is None or not y.name.startswith('??_C@') or y.name in comdats or sec.data not in by_content: continue
            a_ = by_content[sec.data]; it = items[a_]
            if it['kind'] != 'named': continue
            rep.append('NOTE %#010x %s is also the literal %s of %s: emitted as that COMDAT' % (a_, it['name'], y.name, c.name))
            it.update(kind='comdat', aliases=[it['name']] + it['aliases'], name=y.name, sel=sec.comdat_sel or 2, was='.data',
                      size=sec.size, data=bytearray(sec.data))

    # ---- pointers to literals the original does not have: the original's target instead --------------------------------
    placed = set()
    for it in items.values(): placed.add(it['name']); placed.update(it['aliases'])
    by_addr = {}
    for nm, a_ in named_addr.items(): by_addr.setdefault(a_, nm)
    for a_, it in items.items():
        out = []
        for off, tgt, add, ty in it['relocs']:
            if (tgt in comdats or tgt in named) and tgt not in placed:
                want = struct.unpack('<I', pe.get(a_ + off, 4))[0]
                if want in by_addr:
                    fallbacks.append('%#010x %-5d %s+%#x: the repository points to %s, the original to %#x = %s; relocation retargeted' % (a_ + off, 4, it['name'], off, tgt, want, by_addr[want][1:]))
                    struct.pack_into('<I', it['data'], off, 0); out.append((off, by_addr[want], 0, ty))
                else:
                    fallbacks.append('%#010x %-5d %s+%#x: the repository points to %s, the original has %#x; original value used' % (a_ + off, 4, it['name'], off, tgt, want))
                    struct.pack_into('<I', it['data'], off, want)
            else: out.append((off, tgt, add, ty))
        it['relocs'] = out

    # ---- trim to the original's spacing, compare with the original, fall back where the repository is wrong ---------------
    order = sorted(items)
    for k, a_ in enumerate(order):
        it = items[a_]; reg = region(a_); end = RDATA[1] if reg == 'r' else DATA[1]
        nxt = order[k + 1] if k + 1 < len(order) and region(order[k + 1]) == reg else end
        if a_ + it['size'] > nxt:
            cut = it['data'][nxt - a_:]
            if it['kind'] == 'comdat': problems.append('%#x %s overlaps the next object at %#x' % (a_, it['name'], nxt))
            it['size'] = nxt - a_; it['data'] = it['data'][:it['size']]
            it['relocs'] = [r for r in it['relocs'] if r[0] + 4 <= it['size']]
        orig = pe.get(a_, it['size']); mask = bytearray(b'\1' * it['size'])
        for off, tgt, add, ty in it['relocs']:
            mask[off:off + 4] = b'\0\0\0\0'
            want = struct.unpack_from('<I', orig, off)[0]
            have = addr.get(tgt)
            if have is None: have = func_addr.get(datarefs.plain(tgt))
            if have is not None and (have + add) & 0xffffffff != want:
                problems.append('%#x %s+%#x: pointer to %s (%#x) but the original has %#x' % (a_, it['name'], off, tgt, (have + add) & 0xffffffff, want))
        nd = sum(1 for j in range(it['size']) if mask[j] and it['data'][j] != orig[j])
        if nd:
            fallbacks.append('%#010x %-5d %s: %d bytes differ from the original (%s); original bytes used' % (a_, it['size'], it['name'], nd, it['src']))
            for j in range(it['size']):
                if mask[j]: it['data'][j] = orig[j]
            if it['kind'] == 'comdat': problems.append('%#x %s: a COMDAT was given original bytes' % (a_, it['name']))

    # ---- emit ---------------------------------------------------------------------------------------------------------------
    data_pad = 0
    w = Writer(); stats = {'r': [0, 0, 0], 'd': [0, 0, 0]}       # items, bytes from objects, fallback bytes
    for reg, (lo, hi), secname, flags in (('r', RDATA, '.rdata', RD_FLAGS), ('d', DATA, '.data', WR_FLAGS)):
        cur = lo; chunk = bytearray(); csyms = []; crel = []; cbase = lo
        if reg == 'd':
            # the linker starts the .data contributions on a 16-byte boundary after the .CRT$X* tables (56 bytes + XCU)
            start = (0x0043a000 + 56 + xcu + 15) & ~15
            if start > lo: raise SystemExit('gen_data: .data would start after %#x' % lo)
            data_pad = lo - start; chunk += bytes(data_pad)
        def flush():
            nonlocal chunk, csyms, crel, cbase
            if chunk:
                n = w.section(secname, bytes(chunk), flags)
                for nm, off in csyms: w.symbol(nm, off, n)
                for off, tgt, ty in crel: w.reloc(n, off, tgt, ty)
            chunk = bytearray(); csyms = []; crel = []
        def gap(upto):
            nonlocal cur
            if upto > cur:
                g = pe.get(cur, upto - cur)
                if any(g):
                    # bytes of the original that no definition of the repository covers
                    j0 = next(j for j in range(len(g)) if g[j]); j1 = max(j for j in range(len(g)) if g[j]) + 1
                    txt = ''.join(chr(x) if 32 <= x < 127 else '.' for x in g[j0:j1][:40])
                    fallbacks.append('%#010x %-5d (no definition in the repository) %s  "%s"' % (cur + j0, j1 - j0, g[j0:j1][:16].hex(), txt))
                    stats[reg][2] += j1 - j0
                chunk.extend(g); cur = upto
        for a_ in [x for x in order if region(x) == reg]:
            it = items[a_]
            if a_ < cur: problems.append('%#x %s starts before the end of the previous object' % (a_, it['name'])); continue
            gap(a_)
            stats[reg][0] += 1; stats[reg][1] += it['size']
            if it['kind'] == 'comdat':
                off0 = len(chunk); flush()
                n = w.comdat(secname, bytes(it['data']), flags, it['name'], it['sel'])
                for off, tgt, add, ty in it['relocs']: w.reloc(n, off, tgt, ty)
                for al in it['aliases']: w.symbol(al, 0, n)
                if it['was'] != secname: rep.append('NOTE %#010x %s is in %s in the original; the object has it in %s' % (a_, it['name'], secname, it['was']))
            else:
                base = len(chunk); chunk.extend(it['data']); csyms.append((it['name'], base))
                for off, tgt, add, ty in it['relocs']:
                    struct.pack_into('<I', chunk, base + off, add); crel.append((base + off, tgt, ty))
            cur = a_ + it['size']
        gap(hi); flush()
    w.write(out_obj)

    with open(report, 'w') as f:
        f.write('# gen_data.py report\n')
        f.write('functions used as evidence: %d of %d\n' % (nused, nfun))
        f.write('.rdata %#x-%#x: %d objects, %d bytes from the compiled objects, %d fallback bytes\n' % (RDATA + tuple(stats['r'])))
        f.write('.data  %#x-%#x: %d objects, %d bytes from the compiled objects, %d fallback bytes\n' % (DATA + tuple(stats['d'])))
        f.write('.CRT$XCU in the code objects: %d bytes (original %d): %d bytes of padding before the first object\n' % (xcu, XCU_ORIGINAL, data_pad))
        f.write('\n## FALLBACK: bytes of the original emitted because the repository has no or a different definition (%d)\n' % len(fallbacks))
        for x in sorted(fallbacks): f.write(x + '\n')
        f.write('\n## PROBLEMS (%d)\n' % len(problems))
        for x in problems: f.write(x + '\n')
        f.write('\n## WRONG: COMDAT constants of the code objects that are not what the original has at the address its code uses (%d)\n' % len(wrong))
        for x in wrong: f.write(x + '\n')
        f.write('\n## named symbols without a declaration in piu32.h, address taken from the name: %s\n' % ' '.join(name_addr))
        f.write('\n## data symbols defined by the objects that have no original address: they stay where the linker puts them\n')
        for x in unplaced_named: f.write('named  %s (%s)\n' % (x, named[x][0].name))
        for x in unplaced_comdat: f.write('comdat %s (%s)\n' % (x, comdats[x][0].name))
        f.write('\n## statics of the code objects inside the game data ranges (defined by their own object, not moved)\n')
        for o, nm, a_ in sorted(statics, key=lambda t: t[2]): f.write('%#010x %s %s\n' % (a_, o, nm))
        f.write('\n## notes\n')
        for x in rep: f.write(x + '\n')
        f.write('\n## layout\n')
        for a_ in order: f.write('%#010x %-5d %-7s %s\n' % (a_, items[a_]['size'], items[a_]['kind'], ' = '.join([items[a_]['name']] + items[a_]['aliases'])))
    print('gen_data: .rdata %d objects (%d fallback bytes), .data %d objects (%d fallback bytes), %d fallbacks, %d problems, %d+%d unplaced: %s'
          % (stats['r'][0], stats['r'][2], stats['d'][0], stats['d'][2], len(fallbacks), len(problems) + len(wrong), len(unplaced_named), len(unplaced_comdat), report))

main()
