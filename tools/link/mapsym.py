#!/usr/bin/env python3
"""mapsym.py MAP [NAME ...] [--tsv OUT] [--compare FUNCTIONS_TSV]
Symbol lookup in the linker map of the link flavor (PIU32_REBUILT.map).
  mapsym.py MAP port_out_byte g_main_hwnd     print `address  name  f|d  object` for the given plain names
  mapsym.py MAP --tsv OUT                     write every public symbol: address, plain name, f (function) or d (data),
                                              object, decorated name
  mapsym.py MAP --compare tools/functions.tsv per function: rebuilt address against the original address
  mapsym.py MAP --compare-data PIU32_H        per global: rebuilt address against the original address in piu32.h's
                                              comments (`extern T g_x;  /* 0x004c81d0 .data int[500] */`, the copy in $LINK_WORK/tree)
Plain names: `_foo` and `?foo@@YAXXZ` are both `foo`; a member is `Class::method`. Weak aliases (gen_alias.py) give two
decorated names for one address; both are listed in the tsv, the lookup prints one line per address."""
import re, sys

def plain(nm):
    if nm.startswith('?'):
        return '::'.join(reversed(nm[1:].split('@@')[0].split('@')))
    if nm.startswith('__imp__'):
        return '__imp_' + nm[7:].split('@')[0]
    if nm.startswith('_'):
        return nm[1:].split('@')[0]
    return nm

def read_map(path):
    """-> list of (address, plain, 'f'|'d', object, decorated)"""
    out = []
    pat = re.compile(r'^ ([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8}) (f| ) (i| ) (\S+)\s*$')
    for line in open(path, encoding='latin-1'):
        m = pat.match(line.rstrip('\r\n'))
        if m and m.group(1) != '0000':
            out.append((int(m.group(4), 16), plain(m.group(3)), 'f' if m.group(5) == 'f' else 'd', m.group(7), m.group(3)))
    return out

def main():
    a = sys.argv[1:]
    syms = read_map(a[0])
    if '--tsv' in a:
        with open(a[a.index('--tsv') + 1], 'w') as f:
            f.write('# address\tname\tkind\tobject\tdecorated\n')
            for s in sorted(syms):
                f.write('%08x\t%s\t%s\t%s\t%s\n' % s)
        print('%d symbols' % len(syms))
    elif '--compare' in a:
        orig = {}
        for line in open(a[a.index('--compare') + 1]):
            p = line.split()
            if len(p) >= 2 and re.fullmatch(r'[0-9a-fA-F]{8}', p[0]):
                orig.setdefault(p[1], int(p[0], 16))
        seen = {}; same = 0
        for ad, nm, k, ob, dec in sorted(syms):
            key = nm.split('::')[-1]
            if k == 'f' and key in orig and ad not in seen:
                seen[ad] = 1; same += orig[key] == ad
                print('%08x %08x %+7d %s' % (ad, orig[key], ad - orig[key], nm))
        print('# %d functions with an original address, %d at the same address' % (len(seen), same))
    elif '--compare-data' in a:
        orig = {}
        for line in open(a[a.index('--compare-data') + 1], encoding='latin-1'):
            m = re.match(r'^extern\s[^;/]*?([A-Za-z_0-9]+)(?:\[[^;]*\])*;.*?/\* (0x[0-9a-f]{8}) \.', line)
            if m:
                orig.setdefault(m.group(1), int(m.group(2), 16))
        n = same = 0; seen = set()
        for ad, nm, k, ob, dec in sorted(syms):
            if k == 'd' and nm in orig and nm not in seen:
                seen.add(nm); n += 1; same += orig[nm] == ad
                print('%08x %08x %+9d %s' % (ad, orig[nm], ad - orig[nm], nm))
        print('# %d globals with an original address, %d at the same address' % (n, same))
    else:
        want = set(a[1:]); done = set()
        for ad, nm, k, ob, dec in sorted(syms):
            if (nm in want or nm.split('::')[-1] in want) and (ad, nm) not in done:
                done.add((ad, nm)); print('%08x  %s  %s  %s' % (ad, nm, k, ob))
        for w in sorted(want - {n for _, n in done} - {n.split('::')[-1] for _, n in done}):
            print('not found: %s' % w)

if __name__ == '__main__':
    main()
