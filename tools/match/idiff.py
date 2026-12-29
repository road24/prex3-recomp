#!/usr/bin/env python3
"""tools/match/idiff.py MODULE FUNCTION [OUTNAME] : instruction-level diff of our function against PIU32.EXE.
Branch targets and relocated operands are normalised, so only real differences are listed."""
import os, re, subprocess, sys, difflib
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
W = os.environ.get('MATCH_WORK', ROOT + '/build/match'); mod, fn = sys.argv[1], sys.argv[2]; out = sys.argv[3] if len(sys.argv) > 3 else 'cur'
addr = None
for ln in open('%s/out/%s/result.txt' % (W, out)):
    p = ln.split()
    if len(p) > 2 and p[1] == fn: addr = int(p[2], 16)
if addr is None: sys.exit('no address for %s' % fn)
starts = sorted(int(l.split()[0], 16) for l in open(ROOT + '/tools/functions.tsv') if l[:1] != '#' and l.strip())
end = min(s for s in starts if s > addr)
def norm(line):
    m = re.match(r'\s*[0-9a-f]+:\t(?:[0-9a-f]{2} )+\s*\t(.*)', line)
    if not m: return None
    t = m.group(1).strip()
    t = re.sub(r'^(j\w+|call|loop\w*)\s+.*$', lambda x: x.group(1) + ' L', t)
    t = re.sub(r'0x[0-9a-f]{6,}', 'ADDR', t)
    return re.sub(r'\s+', ' ', t)
exe = subprocess.run(['objdump', '-d', '-M', 'intel', '--start-address=%#x' % addr, '--stop-address=%#x' % end, ROOT + '/bin/PIU32.EXE'], capture_output=True, text=True).stdout
b = [x for x in map(norm, exe.splitlines()) if x]
while b and b[-1] in ('nop', 'int3'): b.pop()
o = subprocess.run(['objdump', '-dr', '-M', 'intel', '%s/out/%s/%s.obj' % (W, out, mod)], capture_output=True, text=True).stdout
a = []; keep = False
for l in o.splitlines():
    m = re.match(r'[0-9a-f]+ <(.+)>:', l)
    if m:
        if not m.group(1).startswith('$'): keep = (m.group(1) in ('_' + fn, fn) or m.group(1).startswith('?' + fn + '@'))
        continue
    if not keep: continue
    if re.match(r'\s+[0-9a-f]+:\s+(?:R_386_|dir32|rel32|DISP32|DIR32)', l):
        if a:   # the relocation is the memory operand ('ds:0x...') when there is one, else the last literal
            a[-1] = re.sub(r'ds:0x[0-9a-f]+', 'ds:ADDR', a[-1]) if 'ds:0x' in a[-1] else re.sub(r'0x[0-9a-f]+(?!.*0x[0-9a-f])', 'ADDR', a[-1])
        continue
    n = norm(l)
    if n: a.append(n)
while a and a[-1] in ('nop', 'int3'): a.pop()
sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
nd = 0
for t, i1, i2, j1, j2 in sm.get_opcodes():
    if t == 'equal': continue
    nd += 1
    print('@ ours[%d:%d] original[%d:%d]' % (i1, i2, j1, j2))
    for x in a[max(0, i1 - 2):i1]: print('   ', x)
    for x in a[i1:i2]: print('  -', x)
    for x in b[j1:j2]: print('  +', x)
print('%d hunks; ours %d insn, original %d insn' % (nd, len(a), len(b)))
