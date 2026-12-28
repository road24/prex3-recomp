#!/usr/bin/env python3
"""gen_alias.py OUT_OBJ OUT_LIST OBJ...
The matching build compiles the 13 class modules as C++ (/TP) with piu32.h's `extern "C"` block removed (so that
create_media_player gets its exception frame, as in the original), and the other modules as C. The objects therefore
disagree on decorated names: a C++ module references `?tm_init@@YAXXZ` or `?g_scene_state@@3HA`, the C module defines
`_tm_init` / `_g_scene_state`, and the other way round (`_music_stop` against `?music_stop@@YAXXZ`).
The original program had one linkage for each of them; which one is not recoverable from the EXE (no symbols).
Instead of recompiling with other linkage (which changes the code of create_media_player), this script writes a COFF
object that holds one WEAK EXTERNAL ALIAS per unresolved decorated name, pointing to the one defined symbol with the same
plain name (IMAGE_SYM_CLASS_WEAK_EXTERNAL, IMAGE_WEAK_EXTERN_SEARCH_ALIAS: the mechanism of oldnames.lib).
So the objects that are linked are byte for byte the ones the matching build verifies.
OUT_LIST gets one `alias target` line per alias. Names without a unique counterpart are left for the linker to report."""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coffsyms import externals, plain

out, lst, objs = sys.argv[1], sys.argv[2], sys.argv[3:]
defined, undefined = set(), set()
for p in objs:
    de, un, co = externals(p)
    defined |= de | set(co); undefined |= un
byplain = {}
for d in defined:
    byplain.setdefault(plain(d), set()).add(d)
pairs, ambiguous = [], []
for u in sorted(undefined - defined):
    c = byplain.get(plain(u))
    if not c:
        continue
    if len(c) > 1:
        ambiguous.append((u, sorted(c))); continue
    pairs.append((u, next(iter(c))))

strtab = bytearray()
def name8(n):
    b = n.encode('latin-1')
    if len(b) <= 8:
        return b.ljust(8, b'\0')
    off = len(strtab) + 4
    strtab.extend(b + b'\0')
    return struct.pack('<II', 0, off)
syms = bytearray(); n = 0
for alias, target in pairs:
    # target: undefined external (index n); alias: weak external with one aux record (index n+1, n+2)
    syms += name8(target) + struct.pack('<IhHBB', 0, 0, 0, 2, 0)
    syms += name8(alias) + struct.pack('<IhHBB', 0, 0, 0, 105, 1)
    syms += struct.pack('<II', n, 3) + b'\0' * 10
    n += 3
hdr = struct.pack('<HHIIIHH', 0x14c, 0, 0, 20, n, 0, 0)
open(out, 'wb').write(hdr + bytes(syms) + struct.pack('<I', len(strtab) + 4) + bytes(strtab))
with open(lst, 'w') as f:
    for a, t in pairs:
        f.write('%s %s\n' % (a, t))
print('gen_alias: %d aliases, %d ambiguous' % (len(pairs), len(ambiguous)))
for u, c in ambiguous:
    print('  ambiguous', u, c)
