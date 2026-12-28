#!/usr/bin/env python3
"""patch_pe_header.py ORIGINAL_EXE LINKED_EXE [OUT_EXE]
Post-link step: copy the two header items a link cannot reproduce from ORIGINAL_EXE into LINKED_EXE (in place, or to
OUT_EXE). THIS IS A COPY FROM THE ORIGINAL, not a result of the build:
  TimeDateStamp   the time of the original link (0x3f3ad685 = 2003-08-14 00:23:33 UTC). VC6 LINK 6.0 always writes the
                  current time; it has no option to set it.
  Rich header     file 0x80 up to the PE signature: the linker's record of the tools that made the objects and
                  libraries of the link (product id, build number, count of objects), XOR-encoded with a checksum of
                  the DOS header. It reflects the original's object files (how many came from which compiler build);
                  this link has other objects (one per function, generated data objects), so its own record differs.
Nothing else is touched. CheckSum is 0 in both files (VC6 LINK leaves it 0 without /RELEASE), so it needs no update;
the script refuses to run if either file has a nonzero checksum or if the header layouts differ.
After this step the linked EXE differs from bin/PIU32.EXE only at the PC-hack patch sites (tools/link/apply_pchack.py)."""
import struct, sys, time

def main():
    if len(sys.argv) not in (3, 4): raise SystemExit(__doc__)
    a = open(sys.argv[1], 'rb').read(); b = bytearray(open(sys.argv[2], 'rb').read()); out = sys.argv[3] if len(sys.argv) == 4 else sys.argv[2]
    ea, = struct.unpack_from('<I', a, 0x3c); eb, = struct.unpack_from('<I', b, 0x3c)
    if ea != eb or a[ea:ea + 4] != b'PE\0\0' or b[eb:eb + 4] != b'PE\0\0':
        raise SystemExit('patch_pe_header: the PE headers are not at the same offset (%#x, %#x): nothing written' % (ea, eb))
    if a[:0x80] != bytes(b[:0x80]): raise SystemExit('patch_pe_header: DOS header or stub differ: nothing written')
    for d, nm in ((a, sys.argv[1]), (b, sys.argv[2])):
        if struct.unpack_from('<I', d, ea + 24 + 64)[0]: raise SystemExit('patch_pe_header: %s has a checksum: it would have to be recomputed' % nm)
    ta, = struct.unpack_from('<I', a, ea + 8); tb, = struct.unpack_from('<I', b, eb + 8)
    rich_same = a[0x80:ea] == bytes(b[0x80:eb])
    b[0x80:eb] = a[0x80:ea]; struct.pack_into('<I', b, eb + 8, ta)
    open(out, 'wb').write(b)
    f = lambda t: time.strftime('%Y-%m-%d %H:%M:%S UTC', time.gmtime(t))
    print('patch_pe_header: TimeDateStamp %08x (%s) -> %08x (%s); Rich header (%d bytes) %s' % (
        tb, f(tb), ta, f(ta), ea - 0x80, 'already equal' if rich_same else 'copied from the original'))

main()
