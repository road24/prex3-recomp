#!/usr/bin/env python3
"""gen_order.py FUNCTIONS_TSV OBJ...
Print the objects in the order of the original program: by the lowest original address (tools/functions.tsv) among the
functions each object defines (the static_init_* functions are not counted: the original keeps them at the start of
.text, away from their module). Objects that define no function with a known address come last, in the given order.
The repo's modules are not the original's translation units, so this is an approximation (see README.md).
The VC6 linker lays out .text in command-line order, so this puts the modules in the original sequence."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coffsyms import externals, plain

addr = {}
for line in open(sys.argv[1]):
    p = line.split()
    if len(p) >= 2:
        try: addr.setdefault(p[1], int(p[0], 16))
        except ValueError: pass
keyed = []
for i, o in enumerate(sys.argv[2:]):
    de, un, co = externals(o)
    names = [(plain(d) or '').split('::')[-1] for d in de]
    a = [addr[n] for n in names if n in addr and not n.startswith('static_init_')]
    keyed.append((min(a) if a else 1 << 40, i, o))
for k, i, o in sorted(keyed):
    print(o)
