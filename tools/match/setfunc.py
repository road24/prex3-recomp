#!/usr/bin/env python3
"""tools/match/setfunc.py FILE 0xADDR < newtext : replace the function that follows the marker comment /* 0xADDR */
(up to the next /* 0x... */ marker or end of file) with stdin. The marker line is kept.

A function wrapped as `#ifdef PIU_ORIGINAL <original body> #else <port body> #endif` keeps its wrapper and its port
body: only the original body (the part the matching build compiles) is replaced. Edit the port body by hand."""
import re, sys
f, addr = sys.argv[1], sys.argv[2].lower().replace('0x', '')
s = open(f).read()
m = re.search(r'/\* 0x0*%s \*/\n' % addr, s)
if not m: sys.exit('marker for 0x%s not found in %s' % (addr, f))
n = re.search(r'\n/\* 0x[0-9a-fA-F]+ \*/\n', s[m.end():])
end = m.end() + (n.start() + 1 if n else len(s) - m.end())
new = sys.stdin.read().rstrip('\n') + '\n'
if new.endswith('#else\n'): new = new[:-len('#else\n')]          # tolerate a variant that carries the wrapper line
region = s[m.end():end]
w = re.match(r'#ifdef PIU_ORIGINAL\n', region)
e = region.find('\n#else\n')
# a whole-function wrapper has its #else before any #endif; a small #ifdef (a #define, a declaration) closes first
if w and (e < 0 or '\n#endif' in region[:e]): w = None
if w:
    out = s[:m.end()] + '#ifdef PIU_ORIGINAL\n' + new.rstrip('\n') + region[e:] + s[end:]
else:
    # the marker may sit inside the wrapper: then the region ends with its #else / #endif line(s), which must survive
    k = region.rfind('\n}\n')
    tail = region[k + 3:] if k >= 0 else ''
    if tail.lstrip('\n').startswith('#'):
        out = s[:m.end()] + new.rstrip('\n') + '\n' + tail + s[end:]
    else:
        if n: new += '\n'
        out = s[:m.end()] + new + s[end:]
open(f, 'w').write(out)
