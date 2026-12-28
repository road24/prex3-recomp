"""datarefs.py: where the original EXE keeps each data symbol the game objects refer to.
Every function of the game objects that is byte-identical to the original (relocation sites masked, the rule of
tools/match/modmatch.py) carries, at each DIR32 relocation site, the absolute address the ORIGINAL linker resolved the
symbol to. symbol address = original operand - addend stored in the object. This is exact evidence for string literals
(??_C@...), floating constants (__real@...), vtables (??_7...), named globals and statics alike."""
import re, struct, os
from coff import Coff

COMPILER_MADE = {'?0MediaPlayer': 'media_player_ctor', '?1MediaPlayer': 'media_player_dtor', '?_GMediaPlayer': 'media_player_scalar_dtor',
                 '?0Han': 'han_ctor', '?1Han': 'han_dtor', '?_GHan': 'han_scalar_deleting_dtor',
                 '?0LogObject': 'log_object_ctor', '?1LogObject': 'log_object_dtor', '?_GLogObject': 'log_object_scalar_deleting_dtor'}
PATCHED_SITES = [0x404543, 0x410d60, 0x417a06]          # 5-byte lock-check patches of the PC-hack binary (tools/match/modmatch.py)

def plain(nm):
    if nm.startswith('?'): nm = '_' + nm[1:].split('@')[0]
    nm = re.sub(r'@\d+$', '', nm); nm = re.sub(r'^[_@]', '', nm)
    return COMPILER_MADE.get(nm, nm)

def load_functions(tsv):
    addr = {}
    for ln in open(tsv):
        if ln.startswith('#') or not ln.strip(): continue
        a, n = ln.split()[:2]; addr.setdefault(n, []).append(int(a, 16))
    return {n: a[0] for n, a in addr.items() if len(a) == 1}

def collect(pe, func_addr, obj_paths):
    """returns (refs, stats): refs[(objname or None, symname)] = {address: count}. Key objname is None for external
    symbols (one address for the whole program) and the object's name for statics and section symbols."""
    refs = {}; nfun = nused = 0
    for path in obj_paths:
        c = Coff(open(path, 'rb').read(), os.path.basename(path))
        if not c.ok: continue
        for sec in c.secs:
            if not (sec.flags & 0x20) or not sec.data: continue
            funcs = sorted((y.value, y.name) for y in c.syms if y.sec == sec.index and (y.type & 0xf0) == 0x20)
            for k, (val, nm) in enumerate(funcs):
                nfun += 1
                end = funcs[k + 1][0] if k + 1 < len(funcs) else sec.size
                a = func_addr.get(plain(nm))
                if a is None: continue
                code = sec.data[val:end]
                try: orig = pe.get(a, len(code))
                except KeyError: continue
                rl = [(off - val, si, ty) for off, si, ty in sec.relocs if val <= off < end]
                mask = bytearray(b'\1' * len(code))
                for off, si, ty in rl:
                    if ty in (6, 7, 0x14): mask[off:off + 4] = b'\0\0\0\0'
                for site in PATCHED_SITES:
                    for j in range(site - a, site - a + 5):
                        if 0 <= j < len(mask): mask[j] = 0
                # trailing alignment bytes of the object are not compared
                n = len(code)
                while n and code[n - 1] in (0x90, 0xcc): n -= 1
                if any(mask[i] and code[i] != orig[i] for i in range(n)): continue
                nused += 1
                for off, si, ty in rl:
                    if ty != 6: continue
                    y = c.symidx[si]
                    target = struct.unpack_from('<I', orig, off)[0]; addend = struct.unpack_from('<I', code, off)[0]
                    key = (None if y.scl == 2 else c.name, y.name)
                    d = refs.setdefault(key, {}); v = (target - addend) & 0xffffffff
                    d[v] = d.get(v, 0) + 1
    return refs, (nfun, nused)
