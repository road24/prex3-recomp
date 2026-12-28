#!/usr/bin/env python3
"""tools/match/caseperm.py FILE FUNC [--max=N] [--which=K] [--apply] [--seed=S]

The order of the `case` blocks of a switch sets the layout of the compiled code. Tries N random orders of the case groups
of the K-th (default first) top-level 2-space-indented switch of FUNC, through variants.py (repository untouched).
A group that can fall through into the next one (its body does not end in break/return/goto/continue) is merged with the
next group so semantics never change. With --apply the first identical order is written."""
import os, random, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
file_, func = sys.argv[1:3]
opt = dict(a.lstrip('-').split('=') if '=' in a else (a.lstrip('-'), '1') for a in sys.argv[3:])
n = int(opt.get('max', 30)); which = int(opt.get('which', 0)); random.seed(int(opt.get('seed', 1)))
src = open(file_).read()
m = re.search(r'\n([^\n(]*\b%s\([^;{}]*\))\s*\n\{\n' % re.escape(func), src)
if not m: sys.exit('function not found')
start = m.end(); end = src.index('\n}\n', start) + 3
lines = src[start:end].split('\n')
sw = [i for i, l in enumerate(lines) if re.match(r'  switch\s*\(', l)]
if len(sw) <= which: sys.exit('no such switch')
i0 = sw[which]
i1 = next(i for i in range(i0 + 1, len(lines)) if lines[i] == '  }')
body = lines[i0 + 1:i1]
groups = []; cur = []
for l in body:
    if re.match(r'  (case .*|default):', l) and cur and not re.match(r'  (case .*|default):', cur[-1]) and not cur[-1].strip().startswith('/*'):
        groups.append(cur); cur = []
    cur.append(l)
if cur: groups.append(cur)
def ends_jump(g):
    last = [l for l in g if l.strip() and not l.strip().startswith('/*')][-1].strip()
    return bool(re.match(r'(break;|return\b|goto\b|continue;)', last))
merged = []; pend = []
for g in groups:
    pend += g
    if ends_jump(g): merged.append(pend); pend = []
if pend: merged.append(pend)
if len(merged) < 2: sys.exit('fewer than 2 permutable groups')
addr = next(l.split()[0] for l in open(ROOT + '/tools/functions.tsv') if l.split()[1:2] == [func])
tmp = tempfile.mkdtemp(prefix='caseperm_', dir=os.environ.get('TMPDIR', '/tmp'))
head = src[m.start() + 1:start]
orders = [list(range(len(merged)))]
seen = {tuple(orders[0])}
while len(orders) < n + 1 and len(seen) < 100000:
    o = list(range(len(merged))); random.shuffle(o)
    if tuple(o) not in seen: seen.add(tuple(o)); orders.append(o)
    if len(seen) >= __import__('math').factorial(len(merged)): break
files = []
for k, o in enumerate(orders):
    newl = lines[:i0 + 1] + [l for gi in o for l in merged[gi]] + lines[i1:]
    f = '%s/c%03d.c' % (tmp, k); open(f, 'w').write(head + '\n'.join(newl)); files.append(f)
mod = os.path.splitext(os.path.basename(file_))[0]
out = subprocess.run([sys.executable, '-I', HERE + '/variants.py', file_, '0x' + addr, mod, func] + files, capture_output=True, text=True).stdout
res = [l.split(None, 1) for l in out.splitlines() if l.strip()]
best = [x for x in res if x[1].startswith('IDENT')]
def key(x):
    r = x[1].split()
    return int(r[1]) if r[0] == 'DIFF' else 10**4 + abs(int(r[1].split('/')[0]) - int(r[1].split('/')[1])) if r[0] == 'LEN' else 10**9
res.sort(key=key)
print('%d orders (%d groups), %d identical; closest %s' % (len(res), len(merged), len(best), res[0]))
for x in res[1:5]: print('   next', x)
if best and 'apply' in opt:
    subprocess.run([sys.executable, '-I', HERE + '/setfunc.py', file_, '0x' + addr], stdin=open(best[0][0]), check=True); print('applied', best[0][0])
