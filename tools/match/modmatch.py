#!/usr/bin/env python3
"""modmatch.py OBJ... [--list] : compare each function of COFF objects with PIU32.EXE at the address
tools/functions.tsv gives for its name. Relocation sites are masked. Prints one line per function and a summary.
status: IDENT (all bytes equal), DIFF n (same length, n bytes differ), LEN a/b (lengths differ), NOADDR."""
import re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coffcmp as c

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EXE = ROOT + '/bin/PIU32.EXE'
d, secs = c.pe_text(EXE)

addr_of = {}; starts = []
for ln in open(ROOT + '/tools/functions.tsv'):
    if ln.startswith('#') or not ln.strip(): continue
    a, n = ln.split()[:2]
    a = int(a, 16); starts.append(a)
    addr_of.setdefault(n, []).append(a)
starts = sorted(set(starts))

def exe_bytes(a):
    nxt = [s for s in starts if s > a]
    end = nxt[0] if nxt else a + 0x1000
    b = c.va_bytes(d, secs, a, end)
    b = bytearray(b)
    while b and b[-1] in (0xcc, 0x90): b.pop()
    return bytes(b)

# functions the compiler makes for a class (constructor ?0, destructor ?1, scalar deleting destructor ?_G) have no name in the source
COMPILER_MADE = {'?0MediaPlayer': 'media_player_ctor', '?1MediaPlayer': 'media_player_dtor', '?_GMediaPlayer': 'media_player_scalar_dtor',
                '?0Han': 'han_ctor', '?1Han': 'han_dtor', '?_GHan': 'han_scalar_deleting_dtor',
                '?0LogObject': 'log_object_ctor', '?1LogObject': 'log_object_dtor', '?_GLogObject': 'log_object_scalar_deleting_dtor'}

# The PC-hack binary has the lockchip self-test call patched to `mov eax,1` (PIU32.dif): the VA of each patched 5-byte site.
# The source keeps the call; the compare ignores these bytes.
PATCHED_SITES = [0x404543, 0x410d60, 0x417a06]
# One-byte patches of PIU32.dif (set_default_coin_options writes 0 and 0 instead of 5 and 1: free play): the VA of each byte.
PATCHED_BYTES = [0x4174bd, 0x4174c4, 0x418871, 0x41888c, 0x41889d]  # 0x418871/0x41888c: inc al -> xor al,al, 0x41889d: imm 1 -> 0 (free-play patches, PIU32.dif)
# Bytes the patched binary has that no compiler output of the source can have: VA -> byte count to cut out of the original
# before comparing. eeprom_write_word: `jmp +8; nop x8` (13 bytes) right after the eeprom_end_command call.
EXE_EXTRA = {}
def cut_patched_nops(e):
    """The EXE has blocks written as `jmp +N; nop x N` (e9 NN 00 00 00 + N x 0x90). Between functions they are the 16-byte
    alignment fill (static_init_* at 0x401000...); inside eeprom_write_word and eeprom_select they sit mid-function. No
    flag I tried makes this compiler emit them (/G3 /G5 /G6 /GB), so the origin is unproven (alignment from the original
    build, or a patch). The comparison cuts the block (5 + N bytes) from the original: a function matching only this way
    is identical modulo this padding."""
    i = 0
    while i + 5 <= len(e):
        if e[i] == 0xe9 and e[i+2:i+5] == b'\x00\x00\x00' and e[i+1] >= 4 and e[i+5:i+5+e[i+1]] == b'\x90' * e[i+1] and i + 5 + e[i+1] <= len(e):
            e = e[:i] + e[i + 5 + e[i+1]:]
        else:
            i += 1
    return e

def undecorate(s):
    s = re.sub(r'@\d+$', '', s)
    s = re.sub(r'^[_@]', '', s)
    return s

tot = ident = diff = lenm = noaddr = 0
rows = []
for o in sys.argv[1:]:
    if o.startswith('--'): continue
    for nm, code, mask in c.coff_funcs(o):
        name = undecorate(nm)
        name = COMPILER_MADE.get(name, name)
        tot += 1
        al = addr_of.get(name)
        if not al or len(al) != 1:
            noaddr += 1; rows.append((o, name, 'NOADDR', 0)); continue
        e = exe_bytes(al[0])
        e = cut_patched_nops(e)
        if len(e) != len(code):
            lenm += 1; rows.append((o, name, 'LEN %d/%d' % (len(code), len(e)), al[0])); continue
        mask = bytearray(mask)
        for site in PATCHED_SITES:
            if al[0] <= site < al[0] + len(code):
                for k in range(site - al[0], min(site - al[0] + 5, len(mask))): mask[k] = 0
        for site in PATCHED_BYTES:
            if al[0] <= site < al[0] + len(code): mask[site - al[0]] = 0
        nd = sum(1 for i in range(len(code)) if mask[i] and code[i] != e[i])
        if nd == 0:
            ident += 1; rows.append((o, name, 'IDENT', al[0]))
        else:
            diff += 1; rows.append((o, name, 'DIFF %d' % nd, al[0]))
for o, n, st, a in rows:
    print('%-14s %-40s 0x%08x %s' % (os.path.basename(o), n, a, st))
print('SUMMARY functions=%d IDENT=%d DIFF=%d LEN=%d NOADDR=%d' % (tot, ident, diff, lenm, noaddr))
