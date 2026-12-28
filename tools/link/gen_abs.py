#!/usr/bin/env python3
"""gen_abs.py STATIC_INIT_UNUSED_H OUT_OBJ
Write a COFF object that gives the 23 globals of src/game/static_init_unused.h their original addresses, as absolute
symbols (`_g_unused_int30_<address>`, `_g_unused_f4096_<address>`). Nothing reads these variables and no data
definition of the repository contains them; the initializers of static_init_unused.c store into them. Twenty-one lie
in the zero-initialised range of .data (inside the page-aligned .bss object of gen_defs.py), two in the last page of
the initialised data (0x004481a0, 0x004481a4), which the original leaves zero."""
import re, struct, sys
src = open(sys.argv[1]).read()
syms = []
for kind, macro in (('int30', 'STATIC_INIT_UNUSED_INT30'), ('f4096', 'STATIC_INIT_UNUSED_F4096')):
    body = src[src.index('#define %s(X)' % macro):]
    body = body[:body.index('\n\n')]
    for fn, var in re.findall(r'X\(([0-9a-f]{8}),([0-9a-f]{8})\)', body):
        syms.append(('_g_unused_%s_%s' % (kind, var), int(var, 16)))
strtab = bytearray(b'\0\0\0\0'); recs = []
for name, value in syms:
    off = len(strtab); strtab += name.encode() + b'\0'
    recs.append(struct.pack('<IIIhHBB', 0, off, value, -1, 0, 2, 0))     # IMAGE_SYM_ABSOLUTE, external
struct.pack_into('<I', strtab, 0, len(strtab))
with open(sys.argv[2], 'wb') as f:
    f.write(struct.pack('<HHIIIHH', 0x14c, 0, 0, 20, len(recs), 0, 0)); f.write(b''.join(recs)); f.write(strtab)
print('gen_abs: %d absolute symbols' % len(syms))
