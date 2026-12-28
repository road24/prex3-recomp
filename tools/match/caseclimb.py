#!/usr/bin/env python3
"""tools/match/caseclimb.py FILE FUNC [--iters=N] [--which=K] [--apply]

Hill-climb on the order of the case groups of a switch (see caseperm.py): each step tries every swap of two groups, keeps
the best by differing-byte count (DIFF n) or length gap, and stops when no swap improves. Repository untouched until --apply."""
import itertools, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
file_, func = sys.argv[1:3]
opt = dict(a.lstrip('-').split('=') if '=' in a else (a.lstrip('-'), '1') for a in sys.argv[3:])
iters = int(opt.get('iters', 12)); which = int(opt.get('which', 0))
src = open(file_).read()
m = re.search(r'\n([^\n(]*\b%s\([^;{}]*\))\s*\n\{\n' % re.escape(func), src)
start = m.end(); end = src.index('\n}\n', start) + 3
lines = src[start:end].split('\n')
sw = [i for i, l in enumerate(lines) if re.match(r' +switch\s*\(', l)]
i0 = sw[which]; IND = re.match(r' *', lines[i0]).group(0); i1 = next(i for i in range(i0 + 1, len(lines)) if lines[i] == IND + '}')
body = lines[i0 + 1:i1]
groups = []; cur = []
for l in body:
    if re.match(IND + r'(case .*|default):', l) and cur and not re.match(IND + r'(case .*|default):', cur[-1]) and not cur[-1].strip().startswith('/*'):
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
addr = next(l.split()[0] for l in open(ROOT + '/tools/functions.tsv') if l.split()[1:2] == [func])
tmp = tempfile.mkdtemp(prefix='caseclimb_', dir=os.environ.get('TMPDIR', '/tmp'))
head = src[m.start() + 1:start]
mod = os.path.splitext(os.path.basename(file_))[0]
def text(o): return head + '\n'.join(lines[:i0 + 1] + [l for gi in o for l in merged[gi]] + lines[i1:])
def score(r):
    r = r.split()
    if r[0] == 'IDENT': return 0
    if r[0] == 'DIFF': return int(r[1])
    if r[0] == 'LEN': return 10**4 + abs(int(r[1].split('/')[0]) - int(r[1].split('/')[1]))
    return 10**9
def evaluate(orders, tag):
    files = []
    for k, o in enumerate(orders):
        f = '%s/%s%03d.c' % (tmp, tag, k); open(f, 'w').write(text(o)); files.append(f)
    out = subprocess.run([sys.executable, '-I', HERE + '/variants.py', file_, '0x' + addr, mod, func] + files, capture_output=True, text=True).stdout
    res = {}
    for l in out.splitlines():
        p = l.split(None, 1)
        if len(p) == 2: res[p[0]] = p[1]
    return [(score(res.get(f, 'X')), res.get(f, 'X'), f) for f in files]
best = list(range(len(merged)))
(bs, br, bf), = evaluate([best], 's')
print('start', br)
for it in range(iters):
    cands = []
    for a, b in itertools.combinations(range(len(merged)), 2):
        o = best[:]; o[a], o[b] = o[b], o[a]; cands.append(o)
    # moves: take one group and insert elsewhere
    for a in range(len(merged)):
        for b in range(len(merged)):
            if a != b and abs(a - b) > 1:
                o = best[:]; x = o.pop(a); o.insert(b, x); cands.append(o)
    seen = set(); uniq = []
    for o in cands:
        if tuple(o) not in seen: seen.add(tuple(o)); uniq.append(o)
    res = evaluate(uniq, 'i%d_' % it)
    k = min(range(len(res)), key=lambda x: res[x][0])
    if res[k][0] >= bs: print('no improvement at step', it); break
    bs, br, bf = res[k]; best = uniq[k]; print('step', it, br, best, flush=True)
    if bs == 0: break
if bs == 0 and 'apply' in opt:
    subprocess.run([sys.executable, '-I', HERE + '/setfunc.py', file_, '0x' + addr], stdin=open(bf), check=True); print('applied', bf)
else:
    print('best', br, bf)
