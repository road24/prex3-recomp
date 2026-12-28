#!/usr/bin/env python3
"""tools/match/stmtclimb.py FILE FUNC FIRST LAST [--apply] [--iters=N]

Hill-climb on the order of the statements on lines FIRST..LAST (1-based, inside the function body, one statement per line,
all independent of each other: the caller must guarantee the reorder is semantics-preserving). Tries every pair swap and
every single move per step, compiles the candidates in parallel with variants.py and keeps the best by differing bytes (DIFF n)
or length gap; stops when nothing improves. The repository is untouched until --apply."""
import itertools, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
file_, func, first, last = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
opt = dict(a.lstrip('-').split('=') if '=' in a else (a.lstrip('-'), '1') for a in sys.argv[5:])
iters = int(opt.get('iters', 10))
src = open(file_).read()
m = re.search(r'\n([^\n(;{}]*\b%s\([^;{}]*\))\s*\n\{\n' % re.escape(func), src)
start = m.end(); end = src.index('\n}\n', start) + 3
head = src[m.start() + 1:start]
lines = src[start:end].split('\n')
off = src[:start].count('\n')  # file line of lines[0] is off+1
sel = list(range(first - 1 - off, last - off))
stm = [lines[i] for i in sel]
addr = next(l.split()[0] for l in open(ROOT + '/tools/functions.tsv') if l.split()[1:2] == [func])
mod = os.path.splitext(os.path.basename(file_))[0]
tmp = tempfile.mkdtemp(prefix='stmtclimb_', dir=os.environ.get('TMPDIR', '/tmp'))
def text(o):
    l = lines[:]
    for k, i in enumerate(sel): l[i] = stm[o[k]]
    return head + '\n'.join(l)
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
best = list(range(len(stm)))
(bs, br, bf), = evaluate([best], 's'); print('start', br, flush=True)
for it in range(iters):
    cands = set()
    for a, b in itertools.combinations(range(len(stm)), 2):
        o = best[:]; o[a], o[b] = o[b], o[a]; cands.add(tuple(o))
    for a in range(len(stm)):
        for b in range(len(stm)):
            if a != b:
                o = best[:]; x = o.pop(a); o.insert(b, x); cands.add(tuple(o))
    cands.discard(tuple(best)); cands = [list(c) for c in cands]
    res = evaluate(cands, 'i%d_' % it)
    k = min(range(len(res)), key=lambda x: res[x][0])
    if res[k][0] >= bs: print('no improvement at step', it); break
    bs, br, bf = res[k]; best = cands[k]; print('step', it, br, flush=True)
    if bs == 0: break
if bs == 0 and 'apply' in opt:
    subprocess.run([sys.executable, '-I', HERE + '/setfunc.py', file_, '0x' + addr], stdin=open(bf), check=True); print('applied', bf)
else: print('best', br, bf)
