#!/usr/bin/env python3
"""mksym.py ORIGINAL.sym LINK.map OUT.sym
Rewrite a symbol file for the relinked EXE: every line of the original file names its game variable in the trailing comment
(`# g_scene_state`); the address is taken from the link map of tools/link/build.sh instead."""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'link'))
import mapsym

def main(orig, mapf, out):
    addrs = {}
    for a, plain, kind, obj, dec in mapsym.read_map(mapf):
        if kind == 'd':
            addrs.setdefault(plain, a)
    lines, miss = [], []
    for line in open(orig):
        m = re.match(r'^(\w+)\s*=\s*0x[0-9a-f]+(\s+\w+)?\s*#\s*(g_\w+)(?:\+(\d+))?', line)
        if not m:
            if line.startswith('#'):
                lines.append(line)
            continue
        name, typ, var, plus = m.group(1), m.group(2) or '', m.group(3), int(m.group(4) or 0)
        if var not in addrs:
            miss.append(var); continue
        lines.append('%-17s = 0x%08x%s   # %s\n' % (name, addrs[var] + plus, typ, var))
    open(out, 'w').write(''.join(lines))
    print('wrote %s (%d variables, missing: %s)' % (out, len(lines), ' '.join(miss) or 'none'))

main(*sys.argv[1:4])
