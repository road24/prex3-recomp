#!/usr/bin/env python3
"""gen_lead.py ORIGINAL_EXE LIB_ORDER OUT_OBJ REPORT [--extra SYMBOL...] --objs OBJ... --libs name=LIBRARY...
Writes OUT_OBJ, an object without sections whose symbol table only DECLARES (undefined, external) the library symbols
the game objects refer to, in the order in which the ORIGINAL link first saw them. It is the first object of the link.

Why the order matters (VC6 LINK 6.0, found by comparing PIU32.EXE with links of the same libraries):
  The linker keeps the undefined symbols in a list, in the order of first reference (the symbol-table order of the
  objects, in command-line order). It then walks the libraries in command-line order (default libraries last), again
  and again until nothing more resolves. In one visit of a library it walks the undefined list from the start; a member
  it loads appends its own undefined symbols to the END of the list, and the walk goes on over them. So the members of
  one library are loaded breadth-first: first the members the objects refer to, in the order of first reference, then
  the members those refer to, and so on. The load order is the order of the members' contributions in every section
  (.text, .rdata, .data, .bss) and the order of the import hint/name table.
  The original's objects are not the repository's modules, so their first-reference order is unknown as such; it is
  recovered here from the result: for a static library the place of each member in the original (LIB_ORDER,
  tools/link/layout_data/lib_order.txt), for an import library the original's hint/name table, which is in load order.
  Only the symbols the game objects themselves refer to are declared: every other member must then fall into place
  by the linker's own breadth-first walk, which is the check that the model is right.

--extra: symbols declared although no game object refers to them (the original's objects did: e.g. a symbol left in
         the symbol table by code the compiler removed). Each needs its evidence in build.sh.
         A plain SYMBOL is a symbol of a static library (placed by its member). `ANCHOR=SYMBOL` is an import symbol
         declared right before the import named ANCHOR, `+ANCHOR=SYMBOL` right after it: an import that is loaded and
         then discarded as unreferenced (it leaves no entry in the import tables, but its slot is in the list the
         linker sorts by DLL name, so it shifts the other slots: see README.md, "Import tables").
The report lists the declared symbols per library and the game-level imports that the original has in the part of the
hint/name table that belongs to the C runtime (there should be none)."""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'layout_data'))
from coff import Coff, Writer, archive_members
from pe import PE

def hint_name_order(path):
    """[(dll, name)] of the original's imports by name, in the order of the hint/name table (= load order), then the
    imports by ordinal"""
    p = PE(path); rva, size = p.dirs[1]; a = p.base + rva; byname = []; byord = []
    while True:
        ilt, ts, fc, nm, iat = struct.unpack('<5I', p.get(a, 20)); a += 20
        if not nm: break
        o = p.off(p.base + nm); dll = p.d[o:p.d.index(b'\0', o)].decode(); k = 0
        while True:
            v, = struct.unpack('<I', p.get(p.base + iat + 4 * k, 4)); k += 1
            if not v: break
            if v & 0x80000000: byord.append((dll, '#%d' % (v & 0xffff)))
            else:
                o = p.off(p.base + v); byname.append((v, dll, p.d[o + 2:p.d.index(b'\0', o + 2)].decode()))
    return [(d, n) for _, d, n in sorted(byname)] + byord

def main():
    a = sys.argv[1:]
    exe, order_file, out_obj, report = a[:4]; rest = a[4:]
    i = rest.index('--objs'); j = rest.index('--libs')
    extra = rest[1:i] if rest[:1] == ['--extra'] else []
    before = {}; after = {}
    for x in [x for x in extra if '=' in x]:
        anchor, sym = x.split('=', 1)
        (after if anchor.startswith('+') else before).setdefault(anchor.lstrip('+'), []).append(sym)
    extra = [x for x in extra if '=' not in x]
    objs = rest[i + 1:j]; libs = dict(x.split('=', 1) for x in rest[j + 1:])

    # symbols the game objects leave undefined, in the order of first reference of THIS build (only used as a set)
    defined = set(); undef = []
    for p in objs:
        c = Coff(open(p, 'rb').read())
        if not c.ok: continue
        for y in c.syms:
            if y.scl == 2 and (y.sec != 0 or y.value != 0): defined.add(y.name)       # defined or common
            elif y.scl == 105: defined.add(y.name)                                      # weak external: has a default
            elif y.scl == 2 and y.name not in undef: undef.append(y.name)
    undef = [n for n in undef if n not in defined]
    uset = set(undef)

    rep = []; decl = []
    # ---- static libraries: by the place of the defining member in the original --------------------------------------------
    order = {}
    for line in open(order_file):
        line = line.split('#')[0].strip()
        if line:
            lib, mem = line.split(':', 1); order.setdefault(lib, []).append(mem.lower())
    claimed = set()
    libdefs = {}                        # library -> {member base name: [defined external symbols]}
    for lib, path in libs.items():
        if lib == 'oldnames': continue
        members = {}                    # member base name -> [defined external symbols]
        for nm, body in archive_members(path):
            c = Coff(body)
            if not c.ok: continue
            base = os.path.basename(nm.replace('\\', '/')).lower()
            if base in members: continue                 # first member of a name, as extract_members.py
            members[base] = [y.name for y in c.syms if (y.scl == 2 and (y.sec != 0 or y.value != 0)) or y.scl == 105]
        libdefs[lib] = members
        seq = order.get(lib)
        if seq is None: raise SystemExit('gen_lead: no member order for ' + lib)
        rep.append('## %s' % lib)
        for mem in seq:
            if mem not in members: raise SystemExit('gen_lead: %s has no member %s' % (path, mem))
            mine = [s for s in members[mem] if (s in uset or s in extra) and s not in claimed]
            for s in mine: claimed.add(s); decl.append(s)
            rep.append('%-20s %s' % (mem, ' '.join(mine) if mine else '-   (not referred to by the game objects)'))
    # ---- oldnames.lib: a member is a weak alias `_name` -> `__name` (machine type 0, not read here). The game calls six
    # C runtime functions by their old names; the alias members are loaded when the linker visits oldnames.lib, after
    # libc.lib, so the functions themselves are loaded in the next visit of libc.lib, in the order of the aliases'
    # first reference: declared here in the order of the original's members.
    if 'oldnames' in libs and 'libc' in libdefs:
        rep.append('## oldnames (alias of the libc member)')
        for mem in order['libc']:
            mine = [s for s in undef if s not in claimed and '_' + s in libdefs['libc'][mem]]
            for s in mine: claimed.add(s); decl.append(s); rep.append('%-20s %s' % (mem, s))
    # ---- imports: by the original's hint/name table -----------------------------------------------------------------------
    rep.append('## imports (hint/name order of the original)')
    for dll, name in hint_name_order(exe):
        cands = ['__imp__DirectSoundCreate@12', '_DirectSoundCreate@12'] if name == '#1' else None
        if cands is None:
            cands = [s for s in undef if s.split('@')[0] in ('__imp__' + name, '_' + name)]
        mine = [s for s in cands if s in uset and s not in claimed]
        for s in before.get(name, []): decl.append(s); rep.append('%-14s %-28s %s' % (dll, '(loaded, then discarded)', s))
        for s in mine: claimed.add(s); decl.append(s)
        rep.append('%-14s %-28s %s' % (dll, name, ' '.join(mine) if mine else '-'))
        for s in after.get(name, []): decl.append(s); rep.append('%-14s %-28s %s' % (dll, '(loaded, then discarded)', s))
    left = [s for s in undef if s not in claimed]
    rep.append('## undefined in the game objects and not declared here (defined by objects of the link, or unresolved)')
    rep += left
    w = Writer()
    for s in decl: w.symbol(s)
    w.write(out_obj)
    open(report, 'w').write('\n'.join(rep) + '\n')
    print('gen_lead: %d library symbols declared in the original order (%d other undefined symbols left to the objects)' % (len(decl), len(left)))

main()
