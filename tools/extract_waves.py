#!/usr/bin/env python3
"""Extract the WAVE resources of PIU32.EXE to files.

The EXE embeds 35 sound effects as resources of type "WAVE" (ids 0x94-0xb6),
which init_direct_sound loads through load_wave_resource_or_file. The rebuild
loads them from files instead. Each resource is written byte for byte to
  assets/wave/wave_<id>.wav      (id in lowercase hex, e.g. wave_94.wav)
and assets/wave/index.tsv lists id, file, size and the RIFF format.

Usage: tools/extract_waves.py [--exe bin/PIU32.EXE] [--out assets/wave]
"""
import argparse
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Image:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        pe, = struct.unpack_from('<I', self.d, 0x3C)
        nsec, = struct.unpack_from('<H', self.d, pe + 6)
        opt_size, = struct.unpack_from('<H', self.d, pe + 20)
        opt = pe + 24
        # data directory 2 = resource table (RVA, size)
        self.rsrc_rva, _ = struct.unpack_from('<II', self.d, opt + 96 + 8 * 2)
        self.secs = []
        for i in range(nsec):
            o = opt + opt_size + 40 * i
            vsize, va, rsize, rptr = struct.unpack_from('<IIII', self.d, o + 8)
            self.secs.append((va, max(vsize, rsize), rptr))

    def off(self, rva):
        for va, size, ptr in self.secs:
            if va <= rva < va + size:
                return ptr + rva - va
        raise ValueError('RVA %#x not in a section' % rva)

    def res_dir(self, rel):
        """Entries of the resource directory at offset rel: (name or id, is_dir, rel)."""
        base = self.off(self.rsrc_rva)
        named, ids = struct.unpack_from('<HH', self.d, base + rel + 12)
        out = []
        for i in range(named + ids):
            name, target = struct.unpack_from('<II', self.d, base + rel + 16 + 8 * i)
            if name & 0x80000000:
                o = base + (name & 0x7FFFFFFF)
                n, = struct.unpack_from('<H', self.d, o)
                name = self.d[o + 2:o + 2 + 2 * n].decode('utf-16-le')
            out.append((name, bool(target & 0x80000000), target & 0x7FFFFFFF))
        return out

    def resources(self, rtype):
        """{id: bytes} for every resource of the given type name."""
        base = self.off(self.rsrc_rva)
        found = {}
        for tname, _, trel in self.res_dir(0):
            if tname != rtype:
                continue
            for rid, _, irel in self.res_dir(trel):
                for _lang, _, drel in self.res_dir(irel):
                    rva, size = struct.unpack_from('<II', self.d, base + drel)
                    found[rid] = self.d[self.off(rva):self.off(rva) + size]
        return found


def wave_format(data):
    """(channels, rate, bits) from a RIFF/WAVE fmt chunk; raises if malformed."""
    if data[:4] != b'RIFF' or data[8:12] != b'WAVE':
        raise ValueError('not a RIFF/WAVE file')
    pos = 12
    while pos + 8 <= len(data):
        cid, size = struct.unpack_from('<4sI', data, pos)
        if cid == b'fmt ':
            _tag, ch, rate, _bps, _align, bits = struct.unpack_from('<HHIIHH', data, pos + 8)
            return ch, rate, bits
        pos += 8 + size + (size & 1)
    raise ValueError('no fmt chunk')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--exe', default=os.path.join(ROOT, 'bin', 'PIU32.EXE'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'assets', 'wave'))
    args = ap.parse_args()

    waves = Image(args.exe).resources('WAVE')
    os.makedirs(args.out, exist_ok=True)
    rows = []
    for rid in sorted(waves):
        data = waves[rid]
        ch, rate, bits = wave_format(data)
        fname = 'wave_%x.wav' % rid
        with open(os.path.join(args.out, fname), 'wb') as f:
            f.write(data)
        rows.append((rid, fname, len(data), ch, rate, bits))

    with open(os.path.join(args.out, 'index.tsv'), 'w') as f:
        f.write('# id\tfile\tbytes\tchannels\trate\tbits\n')
        for rid, fname, size, ch, rate, bits in rows:
            f.write('0x%x\t%s\t%d\t%d\t%d\t%d\n' % (rid, fname, size, ch, rate, bits))
    total = sum(r[2] for r in rows)
    formats = sorted({(r[3], r[4], r[5]) for r in rows})
    print('wrote %d WAVE files (%d bytes), ids 0x%x-0x%x, formats (channels, rate, bits): %s'
          % (len(rows), total, rows[0][0], rows[-1][0], formats))
    return 0


if __name__ == '__main__':
    sys.exit(main())
