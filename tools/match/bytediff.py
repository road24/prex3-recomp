#!/usr/bin/env python3
"""tools/match/bytediff.py MODULE FUNCTION [OUTNAME] : byte offsets (relocations masked) where our function differs from PIU32.EXE, with context."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coffcmp as c
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
W = os.environ.get('MATCH_WORK', ROOT + '/build/match'); mod, fn = sys.argv[1], sys.argv[2]; out = sys.argv[3] if len(sys.argv) > 3 else 'cur'
addr = next(int(l.split()[2], 16) for l in open('%s/out/%s/result.txt' % (W, out)) if len(l.split()) > 2 and l.split()[1] == fn)
d, secs = c.pe_text(ROOT + '/bin/PIU32.EXE')
starts = sorted(int(l.split()[0], 16) for l in open(ROOT + '/tools/functions.tsv') if l[:1] != '#' and l.strip())
e = bytes(c.va_bytes(d, secs, addr, min(s for s in starts if s > addr)))
for nm, code, mask in c.coff_funcs('%s/out/%s/%s.obj' % (W, out, mod)):
    if nm.lstrip('_@').split('@')[0] != fn: continue
    print('ours %d bytes, original %d bytes' % (len(code), len(e).__class__(len(e))))
    for i in range(min(len(code), len(e))):
        if mask[i] and code[i] != e[i]:
            print('offset %#x: ours %s | original %s' % (i, code[max(0,i-6):i+6].hex(' '), e[max(0,i-6):i+6].hex(' ')))
