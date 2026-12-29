#!/usr/bin/env python3
"""tools/match/hill.py FILE FUNC [--rounds N] [--jobs J] [--pairs K] [--dry]

Greedy search for the source form the original compiler turned into PIU32.EXE's bytes.
Takes one function that is already close (a few differing instructions), generates every single-site
semantics-preserving rewrite of it and compiles them all in parallel with the original compiler:

  * `x < N`  <->  `x <= N-1`,  `x > N`  <->  `x >= N+1`, and the same with the operands swapped
  * `x != 0` <-> `x`,  `x == 0` <-> `!x`
  * `x = x + 1;` <-> `x++;`,  `x += k;` <-> `x = x + k;`
  * float literal with / without the `f` suffix
  * operand swap of `a + b`, `a == b`, `a != b`, `a * b`
  * order of two neighbouring independent assignments, order of two local declarations
  * --pairs K: when no single rewrite helps, try every second rewrite on the K best candidates (two-step)

The variant with the fewest differing instructions replaces the function and the search repeats until the
function is identical or no rewrite helps. The result is written back to FILE (review it, then commit).
Only for modules that are compiled as C (not the thiscall/C++ ones). Needs a prior `build.sh` run (tree is reused)."""
import difflib, os, re, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
VC6 = os.environ.get('VC6PP', ROOT + '/.toolchains/vc6'); WORK = os.environ.get('MATCH_WORK', ROOT + '/build/match')
FLAGS = os.environ.get('MATCH_FLAGS', '/O2')

args = [a for a in sys.argv[1:] if not a.startswith('--')]
opts = dict(a.split('=', 1) if '=' in a else (a, '1') for a in sys.argv[1:] if a.startswith('--'))
if len(args) != 2: sys.exit(__doc__)
path, fn = args
mod = os.path.splitext(os.path.basename(path))[0]
rounds = int(opts.get('--rounds', 6)); jobs = int(opts.get('--jobs', max(1, (os.cpu_count() or 4) - 1)))
path = os.path.join(ROOT, path) if not os.path.isabs(path) else path

WW = subprocess.run(['wslpath', '-w', WORK], capture_output=True, text=True).stdout.strip()
WV = subprocess.run(['wslpath', '-w', VC6], capture_output=True, text=True).stdout.strip()
TREE = WORK + '/tree'
os.makedirs(WORK + '/out/hv', exist_ok=True)

starts = sorted(int(l.split()[0], 16) for l in open(ROOT + '/tools/functions.tsv') if l[:1] != '#' and l.strip())
addr = next(int(l.split()[0], 16) for l in open(ROOT + '/tools/functions.tsv') if l[:1] != '#' and l.split()[1:2] == [fn])
end = min(s for s in starts if s > addr)

def norm(line):
    m = re.match(r'\s*[0-9a-f]+:\t(?:[0-9a-f]{2} )+\s*\t(.*)', line)
    if not m: return None
    t = m.group(1).strip()
    t = re.sub(r'^(j\w+|call|loop\w*)\s+.*$', lambda x: x.group(1) + ' L', t)
    t = re.sub(r'0x[0-9a-f]{6,}', 'ADDR', t)
    return re.sub(r'\s+', ' ', t)

exe = subprocess.run(['objdump', '-d', '-M', 'intel', '--start-address=%#x' % addr, '--stop-address=%#x' % end,
                      ROOT + '/bin/PIU32.EXE'], capture_output=True, text=True).stdout
orig = [x for x in map(norm, exe.splitlines()) if x]
while orig and orig[-1] in ('nop', 'int3'): orig.pop()

def ours(objpath):
    o = subprocess.run(['objdump', '-dr', '-M', 'intel', objpath], capture_output=True, text=True).stdout
    a = []; keep = False
    for l in o.splitlines():
        m = re.match(r'[0-9a-f]+ <(.+)>:', l)
        if m:
            if not m.group(1).startswith('$'): keep = m.group(1) in ('_' + fn, fn) or m.group(1).startswith('?%s@' % fn)
            continue
        if not keep: continue
        if re.match(r'\s+[0-9a-f]+:\s+(?:R_386_|dir32|rel32|DISP32|DIR32)', l):
            if a:
                a[-1] = re.sub(r'ds:0x[0-9a-f]+', 'ds:ADDR', a[-1]) if 'ds:0x' in a[-1] else re.sub(r'0x[0-9a-f]+(?!.*0x[0-9a-f])', 'ADDR', a[-1])
            continue
        n = norm(l)
        if n: a.append(n)
    while a and a[-1] in ('nop', 'int3'): a.pop()
    return a

def score(a):
    if not a: return 10 ** 6
    sm = difflib.SequenceMatcher(None, a, orig, autojunk=False)
    return sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')

FRE = re.compile(r'^[^\n;{}]*\b%s\([^;{}]*\)\s*\n\{.*?^\}\n' % re.escape(fn), re.M | re.S)
src = open(path).read()
m = FRE.search(src)
if not m: sys.exit('function %s not found in %s' % (fn, path))
cur = m.group(0)

def variant_module(text):
    t = src[:m.start()] + text + src[m.end():]
    return t.replace('unsigned long long', 'unsigned __int64').replace('long long', '__int64')

def build(n, text):
    ext = '.cpp' if path.endswith('.cpp') else '.c'
    f = '%s/src/game/_hv%d%s' % (TREE, n, ext)
    open(f, 'w').write(variant_module(text))
    obj = '%s/out/hv/_hv%d.obj' % (WORK, n)
    if os.path.exists(obj): os.remove(obj)
    cmd = [VC6 + '/VC98/Bin/CL.EXE', '/nologo', '/c'] + FLAGS.split() + (['/TP'] if ext == '.cpp' else []) + ['/MT', '/w', '/D_CTYPE_DISABLE_MACROS',
           '/I', WW + '\\shim', '/I', WW + '\\tree\\src\\generated', '/I', WW + '\\tree\\src\\game', '/I', WW + '\\tree\\src\\platform',
           '/I', WW + '\\tree\\third_party\\libpng-1.2.5', '/I', WW + '\\tree\\third_party\\zlib-1.1.4', '/I', WV + '\\VC98\\Include',
           '/Fo' + WW + '\\out\\hv\\\\', 'src/game/_hv%d%s' % (n, ext)]
    subprocess.run(cmd, cwd=TREE, capture_output=True)
    os.remove(f)
    return score(ours(obj)) if os.path.exists(obj) else 10 ** 6

SIMPLE = r'[A-Za-z_]\w*(?:\[[^\]\[]*\])?(?:(?:\.|->)\w+(?:\[[^\]\[]*\])?)*'
NUM = r'(?:0x[0-9a-fA-F]+|\d+)'
def fmt(v, like):
    return ('0x%x' % v if v >= 0 else '-0x%x' % -v) if like.lower().startswith(('0x', '-0x')) else str(v)
def val(s): return int(s, 16) if s.lower().lstrip('-').startswith('0x') else int(s)
MIRROR = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}

def mutations(t):
    out = []
    def add(s, e, r, d):
        if t[s:e] != r: out.append((t[:s] + r + t[e:], d))
    for mm in re.finditer(r'(?<![\w.>)\]+*/%%&|^-] )(?<![\w.>])(%s) (<=|>=|<|>) (-?%s)\b(?![.\w])(?!\s*[-+*/%%&|^<>?])' % (SIMPLE, NUM), t):
        l, op, n = mm.groups(); v = val(n)
        alt = {'<': ('<=', v - 1), '<=': ('<', v + 1), '>': ('>=', v + 1), '>=': ('>', v - 1)}[op]
        add(mm.start(), mm.end(), '%s %s %s' % (l, alt[0], fmt(alt[1], n)), 'rel-const ' + mm.group(0))
        add(mm.start(), mm.end(), '%s %s %s' % (n, MIRROR[op], l), 'rel-swap ' + mm.group(0))
    for mm in re.finditer(r'(?<![\w.>])(-?%s) (<=|>=|<|>) (%s)\b(?!\s*[-+*/%%&|^<>?])' % (NUM, SIMPLE), t):
        n, op, l = mm.groups(); v = val(n)
        add(mm.start(), mm.end(), '%s %s %s' % (l, MIRROR[op], n), 'const-first ' + mm.group(0))
        alt = {'<': ('>=', v + 1), '<=': ('>', v - 1), '>': ('<=', v - 1), '>=': ('<', v + 1)}[op]
        add(mm.start(), mm.end(), '%s %s %s' % (l, alt[0], fmt(alt[1], n)), 'const-first2 ' + mm.group(0))
    for mm in re.finditer(r'(?<![\w.>])(%s) != 0\b' % SIMPLE, t):
        if re.search(r'(?:\bif|\bwhile|&&|\|\||!)\s*\(+$', t[max(0, mm.start() - 12):mm.start()]) or re.search(r'(?:&&|\|\|) $', t[max(0, mm.start() - 4):mm.start()]):
            add(mm.start(), mm.end(), mm.group(1), 'drop !=0 ' + mm.group(0))
    for mm in re.finditer(r'(?<![\w.>])(%s) == 0\b' % SIMPLE, t): add(mm.start(), mm.end(), '!' + mm.group(1), '==0 -> ! ' + mm.group(0))
    for mm in re.finditer(r'if \((%s)\)' % SIMPLE, t): add(mm.start(), mm.end(), 'if (%s != 0)' % mm.group(1), 'add !=0 ' + mm.group(0))
    for mm in re.finditer(r'(?<![\w.])(\d+\.\d+)(f?)(?![\w.])', t):
        add(mm.start(), mm.end(), mm.group(1) + ('' if mm.group(2) else 'f'), 'float suffix ' + mm.group(0))
    for mm in re.finditer(r'(%s) = \1 \+ 1;' % SIMPLE, t): add(mm.start(), mm.end(), mm.group(1) + '++;', 'inc ' + mm.group(0))
    for mm in re.finditer(r'(%s)\+\+;' % SIMPLE, t): add(mm.start(), mm.end(), '%s = %s + 1;' % (mm.group(1), mm.group(1)), 'inc2 ' + mm.group(0))
    for mm in re.finditer(r'(%s) = \1 \+ -1;' % SIMPLE, t): add(mm.start(), mm.end(), mm.group(1) + '--;', 'dec ' + mm.group(0))
    for mm in re.finditer(r'(%s) = \1 - 1;' % SIMPLE, t): add(mm.start(), mm.end(), mm.group(1) + '--;', 'dec2 ' + mm.group(0))
    for mm in re.finditer(r'(%s)--;' % SIMPLE, t): add(mm.start(), mm.end(), '%s = %s - 1;' % (mm.group(1), mm.group(1)), 'dec3 ' + mm.group(0))
    for mm in re.finditer(r'(%s) (\+|-|\*|\|) = ' % SIMPLE, t): pass
    for mm in re.finditer(r'(%s) ([-+*|&^]) (%s|\d+(?:\.\d+f?)?);' % (SIMPLE, SIMPLE), t): pass
    for mm in re.finditer(r'(%s) = \1 ([-+*]) (%s|-?\d+(?:\.\d+f?)?);' % (SIMPLE, SIMPLE), t):
        add(mm.start(), mm.end(), '%s %s= %s;' % (mm.group(1), mm.group(2), mm.group(3)), 'compound ' + mm.group(0))
    for mm in re.finditer(r'(%s) ([-+*])= (%s|-?\d+(?:\.\d+f?)?);' % (SIMPLE, SIMPLE), t):
        add(mm.start(), mm.end(), '%s = %s %s %s;' % (mm.group(1), mm.group(1), mm.group(2), mm.group(3)), 'expand ' + mm.group(0))
    for mm in re.finditer(r'\((%s|%s) ([-+*]|==|!=) (%s|-?\d+(?:\.\d+f?)?)\)' % (SIMPLE, NUM, SIMPLE), t):
        a, op, b = mm.groups()
        if op != '-': add(mm.start(), mm.end(), '(%s %s %s)' % (b, op, a), 'commute ' + mm.group(0))
    # declaration order: swap two local declarations (the original compiler breaks register ties by it)
    hd = re.match(r'[^\n]*\n\{\n', t)
    if hd:
        lines = t[hd.end():].split('\n'); n = 0
        while n < len(lines) and re.match(r'^  [A-Za-z_][\w ]*[ \*]+[\w\[\]]+(?: = [^;]+)?;\s*(/\*.*\*/)?$', lines[n]): n += 1
        for a in range(n):
            for b in range(a + 1, n):
                l2 = lines[:]; l2[a], l2[b] = l2[b], l2[a]
                out.append((t[:hd.end()] + '\n'.join(l2), 'swap decls %d,%d' % (a, b)))
    # statement order: swap two neighbouring simple assignments when neither reads or writes what the other writes
    ls = t.split('\n')
    for k in range(len(ls) - 1):
        m1 = re.match(r'^(\s+)([A-Za-z_][\w.>\[\]-]*) = ([^;]*);\s*$', ls[k]); m2 = re.match(r'^(\s+)([A-Za-z_][\w.>\[\]-]*) = ([^;]*);\s*$', ls[k + 1])
        if not (m1 and m2) or m1.group(1) != m2.group(1): continue
        w1, r1, w2, r2 = m1.group(2), m1.group(3), m2.group(2), m2.group(3)
        base = lambda w: re.match(r'[A-Za-z_]\w*', w).group(0)
        if base(w1) in r2 or base(w2) in r1 or base(w1) == base(w2): continue
        l2 = ls[:]; l2[k], l2[k + 1] = l2[k + 1], l2[k]
        out.append(('\n'.join(l2), 'swap stmts %d,%d' % (k, k + 1)))
    # branch polarity: `if (a == b) { A } else { B }`  <->  `if (a != b) { B } else { A }` (== and != only: safe for floats too)
    for k, ln in enumerate(ls):
        mi = re.match(r'^(\s*)if \(([^()&|!<>]+?) (==|!=) ([^()&|!<>]+?)\) \{\s*$', ln)
        if not mi: continue
        ind = mi.group(1)
        j = next((q for q in range(k + 1, len(ls)) if ls[q] == ind + '}'), None)
        if j is None or j + 1 >= len(ls) or ls[j + 1] != ind + 'else {': continue
        e = next((q for q in range(j + 2, len(ls)) if ls[q] == ind + '}'), None)
        if e is None: continue
        A, B = ls[k + 1:j], ls[j + 2:e]
        if any(re.match(r'^' + re.escape(ind) + r'\S', x) and not x.startswith(ind + ' ') and False for x in A + B): continue
        l2 = ls[:k] + ['%sif (%s %s %s) {' % (ind, mi.group(2), '!=' if mi.group(3) == '==' else '==', mi.group(4))] + B + [ind + '}', ind + 'else {'] + A + [ind + '}'] + ls[e + 1:]
        out.append(('\n'.join(l2), 'polarity %d' % (k + 1)))
    seen = set(); res = []
    for tt, d in out:
        if tt not in seen: seen.add(tt); res.append((tt, d))
    return res

if '--nosync' not in opts: subprocess.run([HERE + '/build.sh', mod], capture_output=True)   # make sure the shared tree is current
best = build(9999, cur)
print('start: %d differing instructions' % best)
for rnd in range(rounds):
    if best == 0: break
    cands = mutations(cur)
    if opts.get('--dry'):
        for _, d in cands: print(d)
        break
    print('round %d: %d candidates' % (rnd + 1, len(cands)), flush=True)
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        scores = list(ex.map(lambda i: build(i, cands[i][0]), range(len(cands))))
    k = min(range(len(cands)), key=lambda i: scores[i]) if cands else None
    if k is not None and scores[k] >= best and '--pairs' in opts:
        # plateau: take the best few candidates and try every second rewrite on each (two-step search)
        top = sorted(range(len(cands)), key=lambda i: scores[i])[:int(opts.get('--pairs', 10))]
        pairs = [(c2, cands[i][1] + ' + ' + d2) for i in top for c2, d2 in mutations(cands[i][0])]
        print('  two-step: %d candidates' % len(pairs), flush=True)
        with ThreadPoolExecutor(max_workers=jobs) as ex:
            ps = list(ex.map(lambda i: build(i, pairs[i][0]), range(len(pairs))))
        if pairs:
            kk = min(range(len(pairs)), key=lambda i: ps[i])
            if ps[kk] < best:
                cands, scores, k = pairs, ps, kk
    if k is None or scores[k] >= best:
        print('no single rewrite helps (best candidate: %s)' % ('-' if k is None else '%d: %s' % (scores[k], cands[k][1]))); break
    cur, best = cands[k][0], scores[k]
    print('  keep: %s -> %d' % (cands[k][1], best), flush=True)
    open(path, 'w').write(src[:m.start()] + cur + src[m.end():]); src = open(path).read(); m = FRE.search(src)
print('final: %d differing instructions' % best)
