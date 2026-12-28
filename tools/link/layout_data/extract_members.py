#!/usr/bin/env python3
"""extract_members.py ORDER_FILE OUTDIR name=LIBRARY...
Extracts the library members ORDER_FILE lists (`name:member.obj` per line, # comments) into OUTDIR/name/member.obj and
prints their paths relative to OUTDIR's parent, one per line, in the order of the file: the list of objects for the link.
A member is found by its base name, as the linker's map prints it (libc.lib(fpinit.obj))."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coff import archive_members
order_file, outdir = sys.argv[1:3]
libs = dict(a.split('=', 1) for a in sys.argv[3:])
cache = {}
def member(lib, mem):
    if lib not in cache:
        if lib not in libs: raise SystemExit('extract_members: no library given for ' + lib)
        cache[lib] = {}
        for nm, body in archive_members(libs[lib]):
            cache[lib].setdefault(os.path.basename(nm.replace('\\', '/')).lower(), body)
    if mem.lower() not in cache[lib]: raise SystemExit('extract_members: %s has no member %s' % (libs[lib], mem))
    return cache[lib][mem.lower()]
for line in open(order_file):
    line = line.split('#')[0].strip()
    if not line: continue
    lib, mem = line.split(':', 1)
    d = os.path.join(outdir, lib); os.makedirs(d, exist_ok=True)
    p = os.path.join(d, mem)
    body = member(lib, mem)
    if not os.path.exists(p) or open(p, 'rb').read() != body: open(p, 'wb').write(body)
    print(os.path.join(os.path.basename(outdir.rstrip('/')), lib, mem))
