#!/usr/bin/env python3
"""tools/match/declperm.py FILE FUNC [--max=N] [--apply]

Try every ordering (up to N, default 60) of the local variable declarations of FUNC. VC6 assigns registers and stack
slots in declaration order, so this finds register-allocation matches that no statement rewrite reaches. Builds the
candidates in parallel through variants.py (repository untouched). With --apply the best identical ordering is written."""
import itertools, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
file_, func = sys.argv[1:3]
opt = dict(a.lstrip('-').split('=') if '=' in a else (a.lstrip('-'), '1') for a in sys.argv[3:])
mx = int(opt.get('max', 60))
src = open(file_).read()
m = re.search(r'\n([^\n(]*\b%s\([^;{}]*\))\s*\n\{\n' % re.escape(func), src)
if not m: sys.exit('function not found')
start = m.end()
end = src.index('\n}\n', start) + 3
body = src[start:end]
lines = body.split('\n')
decl = []
i = 0
while i < len(lines) and (re.match(r'\s+[A-Za-z_][\w\s\*\[\]\(\)]*;\s*(/\*.*\*/)?\s*$', lines[i]) and '=' not in lines[i] or lines[i].strip() == ''):
    if lines[i].strip(): decl.append(lines[i])
    i += 1
rest = '\n'.join(lines[i:])
if len(decl) < 2: sys.exit('fewer than 2 declarations')
addr = next(l.split()[0] for l in open(ROOT + '/tools/functions.tsv') if l.split()[1:2] == [func])
tmp = tempfile.mkdtemp(prefix='declperm_', dir=os.environ.get('TMPDIR', '/tmp'))
head = src[m.start() + 1:start]
perms = list(itertools.islice(itertools.permutations(decl), mx + 1))
files = []
for k, p in enumerate(perms):
    f = '%s/p%03d.c' % (tmp, k)
    open(f, 'w').write(head + '\n'.join(p) + '\n\n' + rest)
    files.append(f)
mod = os.path.splitext(os.path.basename(file_))[0]
out = subprocess.run([sys.executable, '-I', HERE + '/variants.py', file_, '0x' + addr, mod, func] + files,
                     capture_output=True, text=True).stdout
res = [l.split(None, 1) for l in out.splitlines()]
for f, r in res:
    if r.startswith('IDENT') or '--all' in sys.argv: print(f, r)
best = [x for x in res if x[1].startswith('IDENT')]
print('%d orderings tried, %d identical' % (len(res), len(best)))
if not best:
    def key(x):
        r = x[1].split()
        return int(r[1]) if r[0] == 'DIFF' else 10**4 + abs(int(r[1].split('/')[0]) - int(r[1].split('/')[1])) if r[0] == 'LEN' else 10**9
    res.sort(key=key); print('closest:', res[0])
if best and 'apply' in opt:
    subprocess.run([sys.executable, '-I', HERE + '/setfunc.py', file_, '0x' + addr], stdin=open(best[0][0]), check=True)
    print('applied', best[0][0])
