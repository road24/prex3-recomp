#!/usr/bin/env python3
"""check_lib_order.py LINK_VERBOSE_LOG LIB_ORDER
Compare the order in which the linker loaded the members of the static libraries (the "Loaded lib(member)" lines of a
/verbose link) with tools/link/layout_data/lib_order.txt, and count the import members it loaded and the imports it
discarded as unreferenced. One line of output; differences are listed."""
import re, sys
log = open(sys.argv[1], encoding='latin-1').read().replace('\r', '')
want = [l.split('#')[0].strip() for l in open(sys.argv[2])]; want = [l for l in want if l]
libs = sorted(set(w.split(':')[0] for w in want))
got = []
for m in re.finditer(r'Loaded (?:.*\\)?([A-Za-z0-9_]+)\.lib\(([^)]+)\)', log):
    x = '%s:%s' % (m.group(1).lower(), m.group(2))
    if m.group(1).lower() in libs and x not in got: got.append(x)
nimp = len(re.findall(r'Found __imp__|Found _[A-Za-z0-9]+@\d+\n', log))
ndis = len(set(re.findall(r'Discarded (__imp__\S+) from', log)))
if got == want:
    print('library members: %d loaded, in the order of lib_order.txt; %d import members loaded, %d of them discarded' % (len(got), nimp, ndis))
else:
    print('library members: load order DIFFERS from lib_order.txt (%d loaded, %d listed):' % (len(got), len(want)))
    import difflib
    for l in difflib.unified_diff(want, got, 'lib_order.txt', 'this link', lineterm='', n=1): print('  ' + l)
