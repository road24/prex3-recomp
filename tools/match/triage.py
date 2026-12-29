#!/usr/bin/env python3
"""tools/match/triage.py [--out NAME] [--module M] [--func F] [--explain F] [--json] [--hist] [--all]

Triage of the matching work: for every function of out/NAME/result.txt, measure HOW it differs from
PIU32.EXE and decide whether to keep working on it or postpone it. See tools/match/METRICS.md for the
definitions, the decision rules and their justification. Read-only: needs the .obj files of a build.sh run.

  (default)        ranked work list (non-identical functions, cheapest first) + module summary + project summary
  --all            include the identical / out-of-scope functions in the list
  --module M       only this module (name without .obj); --func F only this function
  --explain F      every diff hunk of F with its class, plus the metric vector (compare with idiff.py)
  --hist           distributions that the thresholds were read from
  --calib OLD      what happened to the non-identical functions of the older build OLD: share that is identical
                   in --out, by verdict and by metric (the evidence behind the thresholds and the yields)
  --json           machine-readable output of everything
  --out NAME       build output directory under $MATCH_WORK/out (default: cur)
"""
import bisect, collections, difflib, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.environ.get('MATCH_WORK', ROOT + '/build/match')
EXE = ROOT + '/bin/PIU32.EXE'
CXX = set("han media_player vsl_model sgl_material anim_texture music log vsl_material vsl_scene system".split())

# ---------------------------------------------------------------- decision thresholds (METRICS.md, "Thresholds")
T_AUTO_FIT = 0.5    # TRY-AUTO: this share of W is in classes hill.py's rewrite rules can change ...
T_AUTO_W = 6        # ... or W is this small and at least one such site exists
T_NEAR_W = 80       # tier A: above this none of 5 was matched between the two calibration builds
T_FAR_W = 160       # tier B and C: above this none of 4 (tier B) was matched
T_BIG_INSN = 250    # originals of this size or more: none matched in the calibration
T_DIVERGE_SIM = 0.50    # fewer instructions than this share have a counterpart, and the calls differ: another implementation
T_REVIEW_CALLS = 2  # call sequence off by at most this: one missing/extra/moved call, worth a look
T_MOD_LEFT = 3      # module "closable": at most this many functions left, none postponed or blocked

# ---------------------------------------------------------------- symbol tables of the original
def load_tables():
    fn_addr, starts = {}, []
    for ln in open(ROOT + '/tools/functions.tsv'):
        if ln[:1] == '#' or not ln.strip(): continue
        a, n = ln.split()[:2]; a = int(a, 16); starts.append(a); fn_addr.setdefault(a, n)
    starts = sorted(set(starts))
    glob = {}
    hp = ROOT + '/src/generated/piu32.h'
    if os.path.exists(hp):
        for ln in open(hp, errors='replace'):
            m = re.search(r'/\* (0x00[0-9a-f]{6}) \.', ln)
            if not m: continue
            n = re.match(r'#define (\w+) ', ln) or re.search(r'(\w+)(?:\[[^\]]*\])*;\s*/\*', ln)
            if n: glob.setdefault(int(m.group(1), 16), n.group(1))
    return fn_addr, starts, glob

def pe_load(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, = struct.unpack_from('<H', d, pe + 6); szopt, = struct.unpack_from('<H', d, pe + 20)
    base, = struct.unpack_from('<I', d, pe + 24 + 28)
    secs = []
    for i in range(nsec):
        n, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, pe + 24 + szopt + 40 * i)
        secs.append((base + va, max(vs, rs), rp, rs))
    def rd(va, n):
        for sva, vs, rp, rs in secs:
            if sva <= va < sva + rs: return d[rp + va - sva: rp + va - sva + n]
        return b''
    imports = {}
    irva, = struct.unpack_from('<I', d, pe + 24 + 104)
    p = base + irva
    while irva:
        ent = rd(p, 20)
        if len(ent) < 20: break
        oft, _, _, nrva, ft = struct.unpack('<IIIII', ent)
        if not nrva and not ft: break
        dll = rd(base + nrva, 64).split(b'\0')[0].decode('latin1')
        i = 0
        while True:
            t = rd(base + (oft or ft) + 4 * i, 4)
            if len(t) < 4: break
            v, = struct.unpack('<I', t)
            if not v: break
            if v & 0x80000000: nm = '%s#%d' % (dll.split('.')[0], v & 0xffff)
            else: nm = rd(base + v + 2, 80).split(b'\0')[0].decode('latin1')
            imports[base + ft + 4 * i] = nm; i += 1
        p += 20
    lo = min(s[0] for s in secs); hi = max(s[0] + s[1] for s in secs if s[0] < 0x1300000)
    return rd, imports, lo, hi

FN_ADDR, STARTS, GLOB = load_tables()
RD, IMPORTS, IMG_LO, IMG_HI = pe_load(EXE)
GLOB_KEYS = sorted(GLOB)
GLOB_ADDR = {n: a for a, n in GLOB.items()}

COMPILER_MADE = {'0MediaPlayer': 'media_player_ctor', '1MediaPlayer': 'media_player_dtor', '_GMediaPlayer': 'media_player_scalar_dtor',
                 '0Han': 'han_ctor', '1Han': 'han_dtor', '_GHan': 'han_scalar_deleting_dtor',
                 '0LogObject': 'log_object_ctor', '1LogObject': 'log_object_dtor', '_GLogObject': 'log_object_scalar_deleting_dtor'}

def undecorate(s):
    if s.startswith('__imp_'): s = s[6:]
    if s.startswith('?'):
        n = s[1:].split('@')[0]
        return COMPILER_MADE.get(n.lstrip('?'), n)
    s = re.sub(r'@\d+$', '', s)
    return s.lstrip('_')

def real_value(sym):
    """VC6 float literal symbol __real@<8 hex> (float) / __real@<16 hex> (double) -> 'f4:value' / 'f8:value'"""
    m = re.match(r'__real@([0-9a-f]{8}|[0-9a-f]{16})$', sym)
    if not m: return None
    h = m.group(1)
    return 'f4:%r' % struct.unpack('>f', bytes.fromhex(h))[0] if len(h) == 8 else 'f8:%r' % struct.unpack('>d', bytes.fromhex(h))[0]

def resolve_exact(a): return FN_ADDR.get(a) or IMPORTS.get(a) or GLOB.get(a)

# the port's replacement for a CRT/Win32 routine counts as the same callee (deliberate, see METRICS.md "Limits")
ALIAS = {'operator_new': 'malloc', 'operator_delete': 'free'}
def canon_name(n):
    if n.startswith('thunk_'): n = n[6:]
    if n.startswith('vfs_'): n = 'f' + n[4:]
    return ALIAS.get(n, n)


def resolve_exe(a, width=None):
    """name of an absolute address of the original, or None when unknown"""
    if a < 0x437000 and a not in FN_ADDR: return None
    if a in FN_ADDR: return undecorate(FN_ADDR[a])
    if a in IMPORTS: return undecorate(IMPORTS[a])
    if a in GLOB: return GLOB[a]
    i = bisect.bisect_right(GLOB_KEYS, a) - 1
    if i >= 0 and a >= 0x43a000 and a - GLOB_KEYS[i] < 0x10000 and not GLOB[GLOB_KEYS[i]].startswith('s_'):
        return '%s+0x%x' % (GLOB[GLOB_KEYS[i]], a - GLOB_KEYS[i])
    return None

# ---------------------------------------------------------------- instructions
class Insn(object):
    __slots__ = ('addr', 'size', 'text', 'mn', 'target', 'refs', 'k0', 'k1', 'k2', 'k3', 'fw')

LINE = re.compile(r'\s*([0-9a-f]+):\t((?:[0-9a-f]{2} )+)\s*(?:\t(.*))?$')
RELOC = re.compile(r'\s+([0-9a-f]+):\s+(dir32|DISP32|DIR32|rel32|R_386_\w+|dir32nb|secrel32|secidx)\s+(\S+)')
HEXRE = re.compile(r'0x[0-9a-f]+')
PREFIX = ('rep', 'repz', 'repnz', 'repe', 'repne', 'lock')
REG32 = 'eax ecx edx ebx esp ebp esi edi'.split()
REGMAP = {}
for i, r in enumerate(REG32):
    REGMAP[r] = (r, 'r'); REGMAP[r[1:]] = (r, 'w')
for r8, p in (('al', 'eax'), ('cl', 'ecx'), ('dl', 'edx'), ('bl', 'ebx')): REGMAP[r8] = (p, 'b')
for r8, p in (('ah', 'eax'), ('ch', 'ecx'), ('dh', 'edx'), ('bh', 'ebx')): REGMAP[r8] = (p, 'h')
REGRE = re.compile(r'\b(%s)\b' % '|'.join(sorted(REGMAP, key=len, reverse=True)))
BRANCH = re.compile(r'^(j\w+|call|loop\w*|jecxz)$')
JCC_NEG = {}
for a, b in (('je', 'jne'), ('jl', 'jge'), ('jle', 'jg'), ('jb', 'jae'), ('jbe', 'ja'), ('js', 'jns'), ('jp', 'jnp'), ('jo', 'jno')):
    JCC_NEG[a] = b; JCC_NEG[b] = a
JCC_MIRROR = {'jl': 'jg', 'jg': 'jl', 'jle': 'jge', 'jge': 'jle', 'jb': 'ja', 'ja': 'jb', 'jbe': 'jae', 'jae': 'jbe', 'je': 'je', 'jne': 'jne'}

def split_mn(text):
    p = text.split(None, 1)
    mn = p[0]; rest = p[1] if len(p) > 1 else ''
    if mn in PREFIX and rest:
        q = rest.split(None, 1); mn = mn + ' ' + q[0]; rest = q[1] if len(q) > 1 else ''
    return mn, rest

def is_addr(v): return IMG_LO + 0x1000 <= v < IMG_HI

def finish(ins):
    """derive the comparison keys k0..k3 from ins.text (address operands already replaced by ADDR)"""
    mn, rest = split_mn(ins.text); ins.mn = mn
    if BRANCH.match(mn) and not ('[' in rest or 'ds:' in rest or REGRE.fullmatch(rest.strip() or 'x')):
        rest = 'L'
    rest = HEXRE.sub(lambda m: 'ADDR' if is_addr(int(m.group(0), 16)) else m.group(0), rest)
    rest = re.sub(r'\s+', ' ', rest).strip()
    ins.k0 = (mn + ' ' + rest).strip()
    # k1: stack frame layout masked (esp-relative displacements, esp adjustments)
    r1 = re.sub(r'\[esp(\+[a-z]{3}\*\d)?(?:[+-]0x[0-9a-f]+)?\]', lambda m: '[esp%s+S]' % (m.group(1) or ''), rest)
    if mn in ('sub', 'add') and r1.startswith('esp,0x'): r1 = 'esp,S'
    ins.k1 = (mn + ' ' + r1).strip()
    # k2: register names masked (numbered per instruction, sub-registers share the number of their parent)
    seen = {}
    def rr(m):
        p, cls = REGMAP[m.group(1)]
        if p == 'esp': return 'esp' if cls == 'r' else 'sp'
        return cls + str(seen.setdefault(p, len(seen) + 1))
    r2 = REGRE.sub(rr, r1)
    ins.k2 = (mn + ' ' + r2).strip()
    # k3: condition codes masked
    ins.k3 = ('jcc L' if mn in JCC_NEG else re.sub(r'^set\w+', 'setcc', ins.k2))
    return ins

PAD_RE = re.compile(r'^(nop|int3|lea (e[a-z]{2}),\[\2(?:\+eiz\*1)?(?:\+0x0)?\]|mov (e[a-z]{2}),\3|xchg (\w+),\4)$')
def is_pad(k0): return bool(PAD_RE.match(k0))

def parse_lines(lines):
    out = []
    for l in lines:
        m = LINE.match(l)
        if m:
            if m.group(3) is None:
                continue                      # continuation line of a long instruction
            ins = Insn(); ins.addr = int(m.group(1), 16); ins.size = len(m.group(2).split())
            t = re.sub(r'\s*<[^>]*>', '', m.group(3)).strip()
            t = re.sub(r'\s*#.*$', '', t)
            ins.text = t; ins.target = None; ins.refs = []; ins.fw = None
            mn, rest = split_mn(t)
            if BRANCH.match(mn):
                mm = re.match(r'^(?:0x)?([0-9a-f]+)$', rest.strip())
                if mm: ins.target = int(mm.group(1), 16)
            out.append(ins)
    for i in range(len(out) - 1):
        if out[i + 1].addr > out[i].addr: out[i].size = out[i + 1].addr - out[i].addr
    return out

def strip_tail(ins):
    while ins and (ins[-1].text in ('nop', 'int3') or is_pad(ins[-1].text)) and not ins[-1].refs: ins.pop()
    return ins

def strip_align(ins):
    """remove padding inside the function and a jmp whose only purpose is to skip padding; returns (instructions, removed)"""
    out = []; removed = []; k = 0
    while k < len(ins):
        i = ins[k]
        if is_pad(i.k0): removed.append(i); k += 1; continue
        if i.mn == 'jmp' and i.target is not None:
            j = k + 1
            while j < len(ins) and is_pad(ins[j].k0): j += 1
            if j > k + 1 and j < len(ins) and ins[j].addr == i.target:
                removed.extend(ins[k:j]); k = j; continue
        out.append(i); k += 1
    return out, removed

# ---------------------------------------------------------------- our objects and the original, one disassembler run
def coff_read(path):
    """[(name, code bytes without tables, [(offset, symbol)], case label offsets)] of the functions of a COFF object"""
    d = open(path, 'rb').read()
    mach, nsec, ts, symp, nsym, optsz, ch = struct.unpack_from('<HHIIIHH', d, 0)
    secs = []
    for i in range(nsec):
        name, vs, va, rs, rp, rrp, lnp, nrel, nln, fl = struct.unpack_from('<8sIIIIIIHHI', d, 20 + optsz + 40 * i)
        secs.append((rs, rp, rrp, nrel))
    strtab = d[symp + 18 * nsym:]
    def sname(b):
        if b[:4] == b'\0\0\0\0':
            off, = struct.unpack('<I', b[4:8]); return strtab[off:strtab.index(b'\0', off)].decode('latin1')
        return b.rstrip(b'\0').decode('latin1')
    syms = {}; funcs = []
    i = 0
    while i < nsym:
        b = d[symp + 18 * i: symp + 18 * i + 18]
        val, sec, typ, sc, aux = struct.unpack_from('<IhHBB', b, 8)
        syms[i] = (sname(b[:8]), val, sec)
        if sec > 0 and (typ & 0xf0) == 0x20: funcs.append((syms[i][0], sec - 1, val))
        i += 1 + aux
    out = []
    for nm, s, val in funcs:
        rs, rp, rrp, nrel = secs[s]
        nxt = [v for _, ss, v in funcs if ss == s and v > val]
        end = min(nxt) if nxt else rs
        rel = []; local = {}
        for r in range(nrel):
            va, si, ty = struct.unpack_from('<IIH', d, rrp + 10 * r)
            if not (val <= va < end) or ty not in (6, 7, 0x14): continue
            sn, sv, ssec = syms.get(si, ('?', 0, 0))
            rel.append((va - val, sn))
            if ssec == s + 1 and val < sv < end: local[va - val] = sv - val
        relat = set(o for o, _ in rel)
        tables = [t for t in set(local.values()) if t in relat]      # a label that holds relocated dwords is a jump table
        cend = min(tables) if tables else end - val
        cases = set(t for o, t in local.items() if o >= cend)
        out.append((undecorate(nm), d[rp + val: rp + val + cend], [(o, sn) for o, sn in rel if o < cend], cases))
    return out

GAP = b'\x90' * 32
def disassemble(chunks):
    """chunks: list of bytes -> list of instruction lists (addresses relative to the chunk)"""
    import tempfile
    blob = bytearray(); base = []
    for c in chunks: base.append(len(blob)); blob += c; blob += GAP
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(bytes(blob)); f.flush()
        txt = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', f.name], capture_output=True, text=True).stdout
    ins = parse_lines(txt.splitlines())
    addrs = [i.addr for i in ins]
    res = []
    for k, c in enumerate(chunks):
        lo = bisect.bisect_left(addrs, base[k]); hi = bisect.bisect_left(addrs, base[k] + len(c))
        part = ins[lo:hi]
        for i in part:
            i.addr -= base[k]
            if i.target is not None: i.target -= base[k]
        res.append(part)
    return res

def load_ours(name, raw, rel, cases, ins):
    relsorted = sorted(rel); byaddr = [i.addr for i in ins]
    for off, sym in relsorted:
        k = bisect.bisect_right(byaddr, off) - 1
        if k < 0: continue
        i = ins[k]; mn, rest = split_mn(i.text)
        if BRANCH.match(mn) and i.target is not None:
            i.refs.append(('call' if mn == 'call' else 'tail', undecorate(sym))); i.target = None; i.text = mn + ' L'; continue
        lits = list(HEXRE.finditer(i.text))
        if not lits: continue
        inmem = [x for x in lits if re.search(r'(\[[^\]]*|ds:)$', i.text[:x.start()])]
        ops = [o.strip() for o in rest.split(',')]
        has_imm = bool(re.match(r'^0x[0-9a-f]+$', ops[-1])) and (len(ops) > 1 or mn == 'push')
        if off - i.addr == i.size - 4 and has_imm: lit = lits[-1]
        elif inmem: lit = inmem[0]
        else: lit = lits[-1]
        add = int(lit.group(0), 16); st = lit.start()
        if st and i.text[st - 1] == '-': add = -add; i.text = i.text[:st - 1] + '+' + i.text[st:]
        name_ = real_value(sym) or undecorate(sym)
        if sym.startswith('$') or sym.startswith('??_C@') or sym.startswith('.'): name_ = None
        elif not real_value(sym):
            if name_ in GLOB_ADDR: name_ = resolve_exe(GLOB_ADDR[name_] + add) or name_      # same spelling as the original side
            elif add: name_ = '%s%+#x' % (name_, add)
        i.refs.append(('data', name_))
        i.text = i.text[:lit.start()] + 'ADDR' + i.text[lit.end():]
    code = strip_tail(ins)
    size = (code[-1].addr + code[-1].size - code[0].addr) if code else 0
    return [finish(i) for i in code], size, cases

def exe_range(addr):
    k = bisect.bisect_right(STARTS, addr)
    return STARTS[k] if k < len(STARTS) else addr + 0x1000

def load_exe(addr, ins):
    end = exe_range(addr)
    for i in ins:
        i.addr += addr
        if i.target is not None: i.target = (i.target + addr) & 0xffffffff
    dstart = end                 # jump/byte tables after the code: first in-function address used as a table base
    for i in ins:
        if i.addr >= dstart: break
        if '[' in i.text:
            for m in HEXRE.finditer(i.text):
                v = int(m.group(0), 16)
                if i.addr < v < dstart: dstart = v
    cases = set()
    code = [i for i in ins if i.addr < dstart]
    if dstart < end:
        raw = RD(dstart, end - dstart)
        for k in range(0, len(raw) - 3, 4):
            v, = struct.unpack_from('<I', raw, k)
            if addr <= v < dstart: cases.add(v)
    for i in code:
        mn, rest = split_mn(i.text)
        if BRANCH.match(mn) and i.target is not None:
            if not (addr <= i.target < dstart) or mn == 'call':
                nm = resolve_exe(i.target)
                i.refs.append(('call' if mn == 'call' else 'tail', nm or ('sub_%x' % i.target))); i.target = None; i.text = mn + ' L'
            continue
        for m in HEXRE.finditer(i.text):
            v = int(m.group(0), 16)
            if is_addr(v):
                nm = None
                if i.text.startswith('f') and 0x437000 <= v < 0x43a000:
                    if 'DWORD PTR' in i.text and not resolve_exact(v): nm = 'f4:%r' % struct.unpack('<f', RD(v, 4) or b'\0' * 4)[0]
                    elif 'QWORD PTR' in i.text and not resolve_exact(v): nm = 'f8:%r' % struct.unpack('<d', RD(v, 8) or b'\0' * 8)[0]
                i.refs.append(('data', nm or resolve_exe(v)))
    code = strip_tail(code)
    size = (code[-1].addr + code[-1].size - code[0].addr) if code else 0
    return [finish(i) for i in code], size, cases

# ---------------------------------------------------------------- control flow
def blocks(ins, cases):
    """basic blocks as lists of instruction indexes; returns (blocks, n_edges, n_backedges)"""
    if not ins: return [], 0, 0
    idx = {i.addr: k for k, i in enumerate(ins)}
    lead = {0}
    for k, i in enumerate(ins):
        if i.target is not None and i.target in idx: lead.add(idx[i.target])
        if i.mn.startswith('j') or i.mn.startswith('ret') or i.mn.startswith('loop'):
            if k + 1 < len(ins): lead.add(k + 1)
    for c in cases:
        if c in idx: lead.add(idx[c])
    ls = sorted(lead); bl = [list(range(a, b)) for a, b in zip(ls, ls[1:] + [len(ins)])]
    edges = back = 0
    for b in bl:
        last = ins[b[-1]]
        if last.target is not None and last.target in idx:
            edges += 1
            if idx[last.target] <= b[-1]: back += 1
        if not (last.mn == 'jmp' or last.mn.startswith('ret')) and b[-1] + 1 < len(ins): edges += 1
    return bl, edges, back

# ---------------------------------------------------------------- distances
def opcodes(a, b): return difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
def edit(a, b): return sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in opcodes(a, b) if t != 'equal')
def bag(a, b):
    ca, cb = collections.Counter(a), collections.Counter(b)
    return max(sum((ca - cb).values()), sum((cb - ca).values()))
def lcs_dist(a, b):
    """insertions + deletions needed to turn sequence a into b"""
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    same = sum(m.size for m in sm.get_matching_blocks())
    return len(a) + len(b) - 2 * same

# ---------------------------------------------------------------- difference classes
# class -> lever (what can remove it):  T toolchain/build setup, A allocation (compiler decisions), F source form, S semantics, U unexplained
LEVER = dict(ALIGN='T', NPAD='A', FRAMEOFF='A', REG='A', SAVEREG='A', MOVED='A', LAYOUT='F', CMPFORM='F', POLARITY='F',
             IDIOM='F', WIDTH='F', FLOATK='F', CALL='S', COND='S', CONST='S', OPERAND='U', EXTRA='U', REPLACE='U')
CLASS_DOC = collections.OrderedDict([
    ('ALIGN', 'run of nop inside the function, or a jmp over such a run, on one side only (build setup, not source)'),
    ('NPAD', 'compiler filler before a loop head (lea r,[r+0], mov r,r) on one side only: follows from the code size before it'),
    ('FRAMEOFF', 'same instruction, only the esp-relative offset or the esp adjustment differs'),
    ('REG', 'same instruction with other register names (includes swapped operands of a commutative operation)'),
    ('MOVED', 'short run that exists on both sides at different places'),
    ('SAVEREG', 'push/pop of a register or an esp adjustment that only one side has'),
    ('LAYOUT', 'run of 6+ instructions, or one ending in jmp/ret, that exists on both sides at different places (block order)'),
    ('POLARITY', 'conditional jump with the opposite condition (the two branches are swapped)'),
    ('CMPFORM', 'equivalent comparison written another way (constant +-1 with jl/jle, operands swapped, test against cmp 0)'),
    ('IDIOM', 'inline string instruction (rep movs/stos, repnz scas, repz cmps) on one side only'),
    ('FLOATK', 'x87 instruction on a 4-byte against an 8-byte operand (float against double constant or variable)'),
    ('WIDTH', 'same integer operation on another operand width (byte/word/dword, movsx/movzx/mov)'),
    ('COND', 'another condition on the same comparison (jl against jle, signed against unsigned)'),
    ('CONST', 'same instruction with another constant or displacement'),
    ('CALL', 'run whose set of called functions differs'),
    ('OPERAND', 'same mnemonic, other operand kinds (register against memory, other addressing mode)'),
    ('EXTRA', 'instructions that only one side has, no counterpart anywhere'),
    ('REPLACE', 'different instructions on both sides, no recognised pattern'),
])

def mask_imm(k): return re.sub(r'0x[0-9a-f]+', 'N', k)
def mask_width(k): return re.sub(r'\b(BYTE|WORD|DWORD|QWORD|TBYTE) PTR', 'PTR', re.sub(r'^(movsx|movzx)\b', 'mov', re.sub(r'\b[rwbh](\d)\b', r'r\1', k)))
def imms(k): return [int(x, 16) for x in HEXRE.findall(k)]
STRINGOP = re.compile(r'^(rep|repz|repnz|repe|repne) |^(movs|stos|scas|cmps|lods) ')
FRAMEOP = re.compile(r'^(push [rw]\d|pop [rw]\d|sub esp,S|add esp,S)$')
def mkey(x): return 'jcc' if x.mn in JCC_NEG else ('setcc' if x.mn.startswith('set') else x.mn)
def operands(k): return [o.strip() for o in split_mn(k)[1].split(',')]

def pair_class(x, y):
    """two instructions with the same mnemonic (or two conditional jumps) whose register-blind forms differ"""
    if x.mn in JCC_NEG and y.mn in JCC_NEG: return 'POLARITY' if JCC_NEG[x.mn] == y.mn else 'COND'
    if x.mn.startswith('set'): return 'COND'
    if mask_width(x.k2) == mask_width(y.k2): return 'FLOATK' if x.mn.startswith('f') else 'WIDTH'
    if mask_imm(x.k2) == mask_imm(y.k2): return 'CONST'
    return 'OPERAND'

def cmp_class(x, jx, y, jy):
    """compare x followed by jump jx against compare y followed by jump jy; None when the compares are unrelated"""
    if x.mn == y.mn == 'test' and operands(x.k2)[0] == operands(y.k2)[0] == 'h1' and mask_imm(x.k2) == mask_imm(y.k2):
        return 'CMPFORM'            # x87 status word tested with another mask: the float comparison written the other way round
    if x.mn == y.mn and mask_imm(x.k2) == mask_imm(y.k2):
        ix, iy = imms(x.k2), imms(y.k2)
        if len(ix) == len(iy) and sum(abs(p - q) for p, q in zip(ix, iy)) == 1 and jx.mn != jy.mn: return 'CMPFORM'
        return 'CONST' if jx.mn == jy.mn else None
    ox, oy = operands(x.k1), operands(y.k1)
    if x.mn == y.mn == 'cmp' and ox[::-1] == oy and JCC_MIRROR.get(jx.mn) in (jy.mn, JCC_NEG.get(jy.mn)): return 'CMPFORM'
    if {x.mn, y.mn} == {'cmp', 'test'} and (ox[-1] == '0x0' or oy[-1] == '0x0'): return 'CMPFORM'
    return None

def classify(A, B):
    """segments [(class, note, i1, i2, j1, j2, weight)] covering every difference between A (ours) and B (original)"""
    segs = []; raw = []
    def pairs(i1, i2, j1, j2, inner):
        k = 0; n = i2 - i1; run = None
        def flush():
            if run: segs.append((run[0], '', run[1], run[2], run[3], run[4], run[2] - run[1]))
        while k < n:
            x, y = A[i1 + k], B[j1 + k]; step = 1; c = None
            if x.k0 != y.k0:
                if x.k1 == y.k1: c = 'FRAMEOFF'
                elif x.k2 == y.k2: c = 'REG'
                elif x.mn in ('cmp', 'test') and y.mn in ('cmp', 'test') and k + 1 < n and A[i1 + k + 1].mn in JCC_NEG and B[j1 + k + 1].mn in JCC_NEG:
                    c = cmp_class(x, A[i1 + k + 1], y, B[j1 + k + 1])
                    if c: step = 2
                    else: c = pair_class(x, y)
                else: c = pair_class(x, y)
            if c is None: flush(); run = None
            elif run and run[0] == c and run[2] == i1 + k: run = (c, run[1], i1 + k + step, run[3], j1 + k + step)
            else: flush(); run = (c, i1 + k, i1 + k + step, j1 + k, j1 + k + step)
            k += step
        flush()
    for t, i1, i2, j1, j2 in opcodes([x.k2 for x in A], [x.k2 for x in B]):
        if t == 'equal': pairs(i1, i2, j1, j2, False); continue
        if i2 > i1 and j2 > j1:
            for t2, a1, a2, b1, b2 in opcodes([mkey(x) for x in A[i1:i2]], [mkey(x) for x in B[j1:j2]]):
                if t2 == 'equal': pairs(i1 + a1, i1 + a2, j1 + b1, j1 + b2, True)
                else: raw.append((i1 + a1, i1 + a2, j1 + b1, j1 + b2))
        else: raw.append((i1, i2, j1, j2))
    # an unpaired instruction counts as "moved" when it and its neighbours (3 in a row; the whole run when it is shorter)
    # also stand unpaired on the other side
    def grams(src, side):
        g = set()
        for i1, i2, j1, j2 in raw:
            ks = [x.k2 for x in (src[i1:i2] if side == 0 else src[j1:j2])]
            for n in (1, 2, 3):
                for k in range(len(ks) - n + 1): g.add(tuple(ks[k:k + n]))
        return g
    ga = grams(A, 0); gb = grams(B, 1)
    def moved(src, lo, hi, other):
        ks = [x.k2 for x in src[lo:hi]]; n = 3 if len(ks) > 3 else 1; hit = set()
        for k in range(len(ks) - n + 1):
            if tuple(ks[k:k + n]) in other: hit.update(range(lo + k, lo + k + n))
        return hit
    ma = set(); mb = set()
    for i1, i2, j1, j2 in raw: ma |= moved(A, i1, i2, gb); mb |= moved(B, j1, j2, ga)
    for i1, i2, j1, j2 in raw:
        X = A[i1:i2]; Y = B[j1:j2]; w = max(len(X), len(Y)); c = None; note = ''
        x0 = [x.k0 for x in X]; y0 = [y.k0 for y in Y]
        if c is None:
            sa = any(STRINGOP.match(k) for k in x0); sb = any(STRINGOP.match(k) for k in y0)
            fa = collections.Counter(canon_name(x.refs[0][1] or '?') if x.refs else '*' for x in X if x.mn == 'call')
            fb = collections.Counter(canon_name(x.refs[0][1] or '?') if x.refs else '*' for x in Y if x.mn == 'call')
            nmv = sum(1 for i in range(i1, i2) if i in ma) + sum(1 for j in range(j1, j2) if j in mb)
            if nmv >= 0.75 * (len(X) + len(Y)) and nmv >= 1:
                one = X or Y
                big = len(X) + len(Y) >= 6 or any((z[-1].mn == 'jmp' or z[-1].mn.startswith('ret')) for z in (X, Y) if z)
                c = 'LAYOUT' if big else 'MOVED'; note = 'exists on the other side elsewhere'
            elif sa != sb: c = 'IDIOM'; note = 'string instruction: ours %s, original %s' % ('yes' if sa else 'no', 'yes' if sb else 'no')
            elif fa != fb:
                c = 'CALL'; note = 'ours only: %s; original only: %s' % (' '.join(sorted((fa - fb).elements())) or '-', ' '.join(sorted((fb - fa).elements())) or '-')
            elif all(FRAMEOP.match(z.k2) for z in X + Y): c = 'SAVEREG'
            elif X and Y: c = 'REPLACE'
            else: c = 'EXTRA'; note = 'ours only' if X else 'original only'
        segs.append((c, note, i1, i2, j1, j2, w))
    segs.sort(key=lambda s: (s[2], s[4]))
    return segs

# ---------------------------------------------------------------- per-function metrics
HILL_CLASSES = ('CMPFORM', 'FLOATK')      # what hill.py's rewrite rules can change
INTRINSIC = set('strlen strcpy strcmp strcat memset memcpy memcmp'.split())   # /O2 expands these inline: a difference is source form

def callseq(src):
    """direct calls, tail jumps to another function, calls through the import table; '*' = through a register"""
    out = []
    for x in src:
        if x.refs and x.refs[0][0] in ('call', 'tail'): out.append(canon_name(x.refs[0][1]))
        elif x.mn == 'call': out.append(canon_name(x.refs[0][1]) if x.refs and x.refs[0][1] else '*')
    return out

def measure(mod, fn, status, addr, ours, orig):
    r = collections.OrderedDict(module=mod, func=fn, addr='0x%08x' % addr, status=status)
    if status == 'NOADDR' or addr == 0:
        r['tier'] = '-'; r['verdict'] = 'OUT-NO-ORIGINAL'; r['why'] = 'no address in tools/functions.tsv'; return r, None
    if ours is None:
        r['tier'] = '-'; r['verdict'] = 'NO-OBJECT'; r['why'] = 'function not found in the object'; return r, None
    A, asz, acase = ours
    B, bsz, bcase = orig
    r['bytes'] = [asz, bsz]; r['insn'] = [len(A), len(B)]
    A, pa = strip_align(A); B, pb = strip_align(B)          # alignment artefacts are counted apart (class ALIGN)
    r['align'] = [len(pa), len(pb)]
    n = max(len(A), len(B), 1)
    r['hill'] = edit([x.k0 for x in A], [x.k0 for x in B])                  # the score hill.py minimises
    r['sim'] = round(1 - bag([x.k2 for x in A], [x.k2 for x in B]) / float(n), 3)
    ba, ea, la = blocks(A, acase); bb, eb, lb = blocks(B, bcase)
    r['blocks'] = [len(ba), len(bb)]; r['loops'] = [la, lb]
    ca = callseq(A); cb = callseq(B)
    r['calls'] = [len(ca), len(cb)]
    r['call_dist'] = lcs_dist([c for c in ca if c not in INTRINSIC], [c for c in cb if c not in INTRINSIC])
    r['intrinsic_dist'] = lcs_dist([c for c in ca if c in INTRINSIC], [c for c in cb if c in INTRINSIC])
    refmis = []
    for t, i1, i2, j1, j2 in opcodes([x.k2 for x in A], [x.k2 for x in B]):
        if t != 'equal': continue
        for x, y in zip(A[i1:i2], B[j1:j2]):
            for (kx, nx), (ky, ny) in zip(x.refs, y.refs):
                if nx and ny and canon_name(nx) != canon_name(ny): refmis.append('%s: ours %s, original %s' % (x.k0, nx, ny))
    r['ref_mismatch'] = len(refmis); r['ref_mismatch_list'] = refmis[:12]
    segs = classify(A, B)
    byclass = collections.Counter(); lever = collections.Counter()
    for c, note, i1, i2, j1, j2, w in segs: byclass[c] += w; lever[LEVER[c]] += w
    for cls_, test in (('ALIGN', lambda x: x.k0 in ('nop', 'int3') or x.mn == 'jmp'), ('NPAD', lambda x: not (x.k0 in ('nop', 'int3') or x.mn == 'jmp'))):
        xa = [x for x in pa if test(x)]; xb = [x for x in pb if test(x)]
        if len(xa) != len(xb):
            w = abs(len(xb) - len(xa)); byclass[cls_] += w; lever[LEVER[cls_]] += w
            segs.append((cls_, 'ours %d, original %d: %s' % (len(xa), len(xb), ' | '.join(x.k0 for x in (xb or xa)[:4])), 0, 0, 0, 0, w))
    r['W'] = sum(byclass.values()); r['Wfrac'] = round(r['W'] / float(n), 3); r['sites'] = len(segs)
    r['lever'] = dict((k, lever.get(k, 0)) for k in 'TAFSU'); r['classes'] = dict(byclass)
    r['hill_w'] = sum(byclass.get(k, 0) for k in HILL_CLASSES)
    r['hill_fit'] = round(r['hill_w'] / float(r['W']), 2) if r['W'] else 0.0
    decide(r)
    return r, (A, B, segs)

def decide(r):
    W = r['W']; lev = r['lever']; cls = r['classes']; mod = r['module']
    top = ', '.join('%s %d' % kv for kv in sorted(cls.items(), key=lambda kv: -kv[1])[:4])
    if r['status'] == 'IDENT':
        r['tier'] = '-'; r['verdict'] = 'MATCHED'
        r['why'] = 'identical' + ('; CHECK: %d masked operand(s) name another symbol' % r['ref_mismatch'] if r['ref_mismatch'] else ''); return
    dblk = abs(r['blocks'][0] - r['blocks'][1])
    r['tier'] = 'C' if r['call_dist'] else ('B' if dblk else 'A')
    notes = []
    if r['call_dist']: notes.append('calls differ by %d' % r['call_dist'])
    if dblk: notes.append('blocks %d/%d' % tuple(r['blocks']))
    if r['ref_mismatch']: notes.append('%d symbol mismatch' % r['ref_mismatch'])
    if mod in CXX: notes.append('C++ module')
    r['why'] = '; '.join(notes + [top])
    if W and lev['T'] and lev['T'] + cls.get('NPAD', 0) == W:
        r['verdict'] = 'BLOCKED-TOOLCHAIN'; r['why'] = 'only alignment padding differs (%d instructions): build setup, not source' % W; return
    if r['sim'] < T_DIVERGE_SIM and r['call_dist']:
        r['verdict'] = 'OUT-DIVERGENT'
        r['why'] = '%d%% of the instructions have a counterpart, %d/%d calls: another implementation' % (round(100 * r['sim']), r['calls'][0], r['calls'][1]); return
    big = r['insn'][1] >= T_BIG_INSN
    if r['tier'] == 'C':
        r['verdict'] = 'REVIEW-CALLS' if (r['call_dist'] <= T_REVIEW_CALLS and W <= T_FAR_W and not big) else 'POSTPONE'
    elif r['tier'] == 'B':
        r['verdict'] = 'SECOND-PASS' if (W <= T_FAR_W and not big) else 'POSTPONE'
    else:
        r['verdict'] = 'TRY-MANUAL' if (W <= T_AUTO_W or (W <= T_NEAR_W and not big)) else 'POSTPONE'
    if r['verdict'] in ('TRY-MANUAL', 'SECOND-PASS') and mod not in CXX and (r['hill_fit'] >= T_AUTO_FIT or (W <= T_AUTO_W and r['hill_fit'] > 0)):
        r['verdict'] = 'TRY-AUTO'
    if lev['T']: r['why'] = 'ALIGN %d stays after any source work; ' % lev['T'] + r['why']
    if r['verdict'] == 'POSTPONE':
        r['why'] = ('tier %s, W %d, original %d instructions; ' % (r['tier'], W, r['insn'][1])) + r['why']

ORDER = ['TRY-AUTO', 'TRY-MANUAL', 'SECOND-PASS', 'REVIEW-CALLS', 'POSTPONE', 'BLOCKED-TOOLCHAIN', 'OUT-DIVERGENT', 'OUT-NO-ORIGINAL', 'NO-OBJECT', 'MATCHED']
EASY = ('TRY-AUTO', 'TRY-MANUAL'); SOFT = ('SECOND-PASS', 'REVIEW-CALLS'); HARD = ('BLOCKED-TOOLCHAIN', 'OUT-DIVERGENT', 'NO-OBJECT')
# share of the functions with this verdict in build `ob` (19:52) that were identical in `cur` (21:00): triage.py --out cur --calib ob
YIELD = {'TRY-AUTO': 0.34, 'TRY-MANUAL': 0.34, 'SECOND-PASS': 0.10, 'REVIEW-CALLS': 0.02, 'POSTPONE': 0.02}

def module_summary(rows):
    mods = collections.OrderedDict()
    for r in rows: mods.setdefault(r['module'], []).append(r)
    out = []
    for m, rs in mods.items():
        scope = [r for r in rs if r['verdict'] != 'OUT-NO-ORIGINAL']
        c = collections.Counter(r['verdict'] for r in rs)
        left = [r for r in scope if r['verdict'] != 'MATCHED']
        easy = sum(c[v] for v in EASY); soft = sum(c[v] for v in SOFT); hard = sum(c[v] for v in HARD); park = c['POSTPONE']
        resid = [r for r in left if r.get('lever', {}).get('T') and r['verdict'] not in HARD and r['verdict'] != 'POSTPONE']
        hard += len(resid)
        bt = sum(r['bytes'][1] for r in scope if 'bytes' in r) or 1
        bm = sum(r['bytes'][1] for r in scope if r['verdict'] == 'MATCHED')
        pclose = 1.0
        for r in left: pclose *= 0.0 if r.get('lever', {}).get('T') else YIELD.get(r['verdict'], 0.0)
        if not scope: v = 'PORT-ONLY'
        elif not left: v = 'CLOSED'
        elif hard >= 2 and hard * 2 >= len(left): v = 'BLOCKED'
        elif hard + park == 0: v = 'CLOSABLE' if len(left) <= T_MOD_LEFT else 'OPEN'
        elif hard + park == 1: v = 'ONE-BLOCKER'
        elif (hard + park) * 2 >= len(left): v = 'PARK'
        else: v = 'MIXED'
        block = [r for r in left if r['verdict'] in HARD or r['verdict'] == 'POSTPONE' or r in resid]
        out.append(collections.OrderedDict(module=m, verdict=v, functions=len(scope), matched=c['MATCHED'], matched_bytes=round(bm / float(bt), 3),
                   easy=easy, soft=soft, postponed=park, hard=hard, no_original=c['OUT-NO-ORIGINAL'], W_left=sum(r.get('W', 0) for r in left),
                   expected_new=round(sum(YIELD.get(r['verdict'], 0.0) for r in left), 2), p_close=round(pclose, 3), cxx=m in CXX,
                   blockers=['%s:%s' % (r['func'], 'ALIGN-RESIDUE' if r in resid else r['verdict']) for r in sorted(block, key=lambda r: -r.get('W', 0))]))
    return out

def hist(vals, edges, label):
    print('%s (n=%d)' % (label, len(vals)))
    tot = 0
    for lo, hi in zip(edges, edges[1:] + [None]):
        c = sum(1 for v in vals if v >= lo and (hi is None or v < hi)); tot += c
        print('  %8s %-8s %4d  cum %3d%%  %s' % (lo, ('.. <%s' % hi) if hi is not None else '+', c, round(100.0 * tot / max(len(vals), 1)), '#' * min(c, 70)))

def explain(r, extra):
    print('%s %s %s  %s' % (r['module'], r['func'], r['addr'], r['status']))
    for k in ('bytes', 'insn', 'align', 'W', 'Wfrac', 'hill', 'hill_w', 'hill_fit', 'sites', 'lever', 'classes', 'sim', 'blocks', 'loops', 'calls', 'call_dist', 'intrinsic_dist',
              'ref_mismatch', 'tier', 'verdict', 'why'):
        if k in r: print('  %-14s %s' % (k, r[k]))
    for x in r.get('ref_mismatch_list', []): print('  symbol!        ' + x)
    if not extra: return
    A, B, segs = extra
    for c, note, i1, i2, j1, j2, w in segs:
        if i1 == i2 == j1 == j2 == 0: print('@ %s (%s)  %s' % (c, LEVER[c], note)); continue
        print('@ ours[%d:%d] original[%d:%d]  %s (%s)%s' % (i1, i2, j1, j2, c, LEVER[c], '  ' + note if note else ''))
        for x in A[max(0, i1 - 1):i1]: print('    ', x.k0)
        for x in A[i1:i2]: print('  - ', x.k0)
        for y in B[j1:j2]: print('  + ', y.k0)

def analyse(out, fmod=None, ffunc=None):
    d = '%s/out/%s' % (WORK, out)
    entries = []
    for ln in open(d + '/result.txt'):
        p = ln.split()
        if len(p) < 4 or p[0] == 'SUMMARY': continue
        mod = p[0][:-4]
        if (fmod and mod != fmod) or (ffunc and p[1] != ffunc): continue
        entries.append((mod, p[1], int(p[2], 16), ' '.join(p[3:])))
    mods = sorted(set(e[0] for e in entries))
    missing = [m for m in mods if not os.path.exists('%s/%s.obj' % (d, m))]
    if missing: sys.stderr.write('warning: %d object(s) missing in %s (run build.sh): %s\n' % (len(missing), d, ' '.join(missing[:8])))
    objs = {}
    for m in mods: objs[m] = {f[0]: f for f in coff_read('%s/%s.obj' % (d, m))} if m not in missing else {}
    chunks = []; slot = {}
    for mod, fn, addr, st in entries:
        f = objs[mod].get(fn)
        if f is None or not addr or st == 'NOADDR': continue
        slot[(mod, fn)] = len(chunks)
        chunks.append(f[1]); chunks.append(RD(addr, exe_range(addr) - addr))
    dis = disassemble(chunks) if chunks else []
    res = []
    for mod, fn, addr, st in entries:
        k = slot.get((mod, fn))
        if k is None: res.append(measure(mod, fn, st, addr, None, None)); continue
        f = objs[mod][fn]
        res.append(measure(mod, fn, st, addr, load_ours(fn, f[1], f[2], f[3], dis[k]), load_exe(addr, dis[k + 1])))
    return res

def rate(rows, key, label):
    print(label)
    g = collections.OrderedDict()
    for r, fixed in rows: g.setdefault(key(r), []).append(fixed)
    for k in sorted(g, key=str): print('  %-22s fixed %3d of %3d  %3d%%' % (k, sum(g[k]), len(g[k]), round(100.0 * sum(g[k]) / len(g[k]))))

def bucket(v, edges):
    for lo, hi in zip(edges, edges[1:] + [None]):
        if v >= lo and (hi is None or v < hi): return '%5s..%s' % (lo, '' if hi is None else hi)

def calibrate(old, new):
    now = {(r['module'], r['func']): r['status'] for r, _ in analyse(new)}
    rows = [(r, now.get((r['module'], r['func'])) == 'IDENT') for r, _ in analyse(old) if 'W' in r and r['status'] != 'IDENT' and (r['module'], r['func']) in now]
    print('functions not identical in %s: %d, identical in %s: %d' % (old, len(rows), new, sum(f for _, f in rows)))
    rate(rows, lambda r: r['verdict'], 'by verdict (in %s)' % old)
    rate(rows, lambda r: 'tier ' + r['tier'], 'by tier: A calls and block count equal, B calls equal, C calls differ')
    rate(rows, lambda r: 'call_dist ' + bucket(r['call_dist'], [0, 1, 3]), 'by call_dist')
    ta = [x for x in rows if x[0]['tier'] == 'A']
    rate(ta, lambda r: 'W ' + bucket(r['W'], [1, 7, 13, 26, 41, 81]), 'tier A by W')
    rate(ta, lambda r: 'insn ' + bucket(r['insn'][1], [0, 40, 100, 250]), 'tier A by size of the original (instructions)')
    tb = [x for x in rows if x[0]['tier'] == 'B']
    rate(tb, lambda r: 'W ' + bucket(r['W'], [1, 26, 81, 161]), 'tier B by W')
    rate([x for x in rows if x[0]['tier'] != 'C'], lambda r: 'insn ' + bucket(r['insn'][1], [0, 100, 250]), 'tier A+B by size of the original (instructions)')
    rate(rows, lambda r: 'sim ' + bucket(r['sim'], [0, .5, .7, .8, .9]), 'by sim')
    rate(rows, lambda r: 'lever ' + max('TAFSU', key=lambda k: r['lever'][k]), 'by dominant lever')

def main():
    av = sys.argv[1:]
    def opt(name):
        if name in av:
            i = av.index(name); v = av[i + 1]; del av[i:i + 2]; return v
        return None
    out = opt('--out') or 'cur'; fmod = opt('--module'); ffunc = opt('--func'); exf = opt('--explain'); cal = opt('--calib')
    flags = set(a for a in av if a.startswith('--'))
    if flags - {'--json', '--hist', '--all'} or [a for a in av if not a.startswith('--')]: sys.exit(__doc__)
    if cal: return calibrate(cal, out)
    res = analyse(out, fmod, exf or ffunc)
    rows = [r for r, _ in res]
    if exf:
        for r, extra in res: explain(r, extra)
        return
    msum = module_summary(rows)
    if '--json' in flags:
        json.dump(dict(functions=rows, modules=msum, thresholds=dict(T_AUTO_FIT=T_AUTO_FIT, T_AUTO_W=T_AUTO_W, T_NEAR_W=T_NEAR_W, T_FAR_W=T_FAR_W, T_BIG_INSN=T_BIG_INSN,
                  T_DIVERGE_SIM=T_DIVERGE_SIM, T_REVIEW_CALLS=T_REVIEW_CALLS, T_MOD_LEFT=T_MOD_LEFT), yields=YIELD), sys.stdout, indent=1)
        return
    rank = {v: i for i, v in enumerate(ORDER)}
    rows.sort(key=lambda r: (rank[r['verdict']], r.get('W', 0)))
    fmt = '%-13s %-32s %-17s %1s %4s %5s %9s %-17s %4s %7s %5s  %s'
    print(fmt % ('module', 'function', 'verdict', 't', 'W', 'Wfrac', 'insn', 'T/A/F/S/U', 'sim', 'blocks', 'calls', 'why'))
    for r in rows:
        if r['verdict'] in ('MATCHED', 'OUT-NO-ORIGINAL') and '--all' not in flags and not ffunc: continue
        if 'W' not in r: print(fmt % (r['module'], r['func'][:32], r['verdict'], '-', '-', '-', '-', '-', '-', '-', '-', r['why'])); continue
        print(fmt % (r['module'], r['func'][:32], r['verdict'], r['tier'], r['W'], '%.2f' % r['Wfrac'], '%d/%d' % tuple(r['insn']),
              '/'.join(str(r['lever'][k]) for k in 'TAFSU'), '%.2f' % r['sim'], '%d/%d' % tuple(r['blocks']),
              '=' if r['call_dist'] == 0 else '%+d' % r['call_dist'], r['why'][:110]))
    if ffunc: return
    print()
    mfmt = '%-15s %-14s %7s %6s %4s %4s %4s %4s %4s %6s %5s %6s  %s'
    print(mfmt % ('module', 'verdict', 'matched', 'bytes%', 'easy', 'soft', 'post', 'hard', 'n/a', 'W left', 'E new', 'Pclose', 'blockers (largest first)'))
    mrank = ['CLOSABLE', 'ONE-BLOCKER', 'OPEN', 'MIXED', 'PARK', 'BLOCKED', 'PORT-ONLY', 'CLOSED']
    for m in sorted(msum, key=lambda m: (mrank.index(m['verdict']), m['W_left'])):
        print(mfmt % (m['module'], m['verdict'], '%d/%d' % (m['matched'], m['functions']), '%d%%' % round(100 * m['matched_bytes']), m['easy'], m['soft'],
              m['postponed'], m['hard'], m['no_original'], m['W_left'], '%.1f' % m['expected_new'], '%.0f%%' % (100 * m['p_close']), ' '.join(m['blockers'][:3])))
    print()
    c = collections.Counter(r['verdict'] for r in rows)
    print('functions %d: ' % len(rows) + ', '.join('%s %d' % (k, c[k]) for k in ORDER if c[k]))
    ct = collections.Counter(r['tier'] for r in rows if r['verdict'] not in ('MATCHED', 'OUT-NO-ORIGINAL'))
    print('tiers of the %d open functions: ' % sum(ct.values()) + ', '.join('%s %d' % (k, ct[k]) for k in 'ABC'))
    cm = collections.Counter(m['verdict'] for m in msum)
    print('modules %d: ' % len(msum) + ', '.join('%s %d' % (k, cm[k]) for k in mrank if cm[k]))
    insc = [r for r in rows if 'bytes' in r]
    tb = float(sum(r['bytes'][1] for r in insc) or 1)
    def share(vs): return 100.0 * sum(r['bytes'][1] for r in insc if r['verdict'] in vs) / tb
    print('original code bytes in scope %d: matched %.1f%%, easy %.1f%%, soft %.1f%%, postponed %.1f%%, blocked/divergent %.1f%%' % (
          tb, share(('MATCHED',)), share(EASY), share(SOFT), share(('POSTPONE',)), share(HARD)))
    print('expected new matches in the next pass (historical yield per verdict): %.1f functions' % sum(YIELD.get(r['verdict'], 0) for r in rows))
    hc = sorted([r for r in rows if r.get('hill_w', 0) >= 2 and r['module'] not in CXX and r['verdict'] not in ('MATCHED', 'OUT-DIVERGENT')], key=lambda r: -r['hill_w'])
    if hc: print('hill.py can lower W (classes %s; instructions it can reach / W): ' % '+'.join(HILL_CLASSES) + ', '.join('%s %d/%d' % (r['func'], r['hill_w'], r['W']) for r in hc))
    rm = [r for r in rows if r.get('ref_mismatch') and r['verdict'] == 'MATCHED']
    if rm: print('MATCHED but a masked operand names another symbol (check source or symbol names): ' + ' '.join(r['func'] for r in rm))
    if '--hist' in flags:
        nd = [r for r in rows if r.get('W')]
        print()
        hist([r['W'] for r in nd], [1, 3, 7, 13, 26, 41, 81, 161, 321], 'W: differing instructions, non-identical functions')
        hist([r['Wfrac'] for r in nd], [0, .05, .1, .2, .3, .5, .75, 1.0], 'Wfrac: W / instructions')
        hist([r['sim'] for r in nd], [0, .25, .5, .7, .8, .9, .95, 1.0], 'sim: share of instructions with a counterpart (register- and order-blind)')
        hist([r['call_dist'] for r in nd], [0, 1, 2, 3, 5, 9, 17], 'call_dist: call sequence insertions+deletions (inline-expanded CRT routines excluded)')
        hist([abs(r['blocks'][0] - r['blocks'][1]) for r in nd], [0, 1, 2, 3, 5, 9, 17], '|basic blocks ours - original|')
        hist([r['insn'][1] for r in nd], [0, 20, 40, 100, 250, 500, 1000], 'size of the original function (instructions)')
        hist([r['sites'] for r in nd], [1, 2, 4, 7, 13, 26, 51, 101], 'sites (classified differences)')
        tot = collections.Counter(); nf = collections.Counter()
        for r in nd:
            for k, v in r['classes'].items(): tot[k] += v; nf[k] += 1
        s = float(sum(tot.values()) or 1)
        print('difference classes: instructions and number of functions, all non-identical functions')
        for k in CLASS_DOC: print('  %-9s %s %6d %5.1f%% %4d fn  %s' % (k, LEVER[k], tot[k], 100.0 * tot[k] / s, nf[k], CLASS_DOC[k]))
        lv = collections.Counter()
        for k, v in tot.items(): lv[LEVER[k]] += v
        print('by lever: ' + ', '.join('%s %d (%.0f%%)' % (k, lv[k], 100.0 * lv[k] / s) for k in 'TAFSU'))

if __name__ == '__main__':
    main()
