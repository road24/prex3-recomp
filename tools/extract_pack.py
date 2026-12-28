#!/usr/bin/env python3
"""Extract the files of a PIU32 resource pack (RES, BGA\\*.DAT).

Format (res_load in src/game/respack.c, FINDINGS.md "resource packs"):
  header   0x18 bytes: "RES\\0", version 3, entry_count, data_size, ?, Adler-32 of data
  entries  entry_count * 0x2c bytes, XOR-scrambled with a running key
           (0x5c, minus 0x3f per byte): name[16], size, offset, Adler-32, key[16]
  data     data_size bytes; each entry is XORed with 16 bytes the lockchip
           returns for the entry's key, each key byte growing by 0x54 per use

The lockchip result depends on how the pack was keyed:
  --chip none   all 0xff, what the game gets with no chip (assets/PIU packs)
  --chip prex3  the MK3 lockchip with the Prex 3 transform (original dumps)
  --chip auto   try none, then prex3, per entry (default)
Every entry is checked against its Adler-32, as the game does.

Usage: tools/extract_pack.py PACK.DAT [OUTDIR] [--chip auto|none|prex3] [--list]
"""
import argparse
import os
import struct
import sys

PREX3_TRANSFORM = (0xf0, 0xe1, 0xf9, 0x78, 0x7c, 0xfe, 0xc2, 0xc0)
INITIAL_SBOX = (0xff, 0xfe, 0xfc, 0xf8, 0xf0, 0xe0, 0xc0, 0x7f)


def adler32(data):
    a, b = 1, 0
    for x in data:
        a = (a + x) % 0xfff1
        b = (b + a) % 0xfff1
    return (b << 16) | a


class Lockchip:
    """Software MK3 lockchip (port of src/game/lockchip_emu.c, from pumptools)."""

    def __init__(self, transform=PREX3_TRANSFORM):
        self.transform = transform
        self.state = 0

    def coef(self, sel, bit):
        if not sel:
            return self.transform[bit]
        r = self.coef((sel - 1) & 7, (bit - 1) & 7)
        r = ((r << 1) | (((r >> 7) ^ (r >> 6)) & 1)) & 0xff
        return r if bit != 7 else r ^ self.coef(sel, 0)

    def apply(self, table_or_bit):
        r = 0
        for i in range(8):
            if self.state & (1 << i):
                r ^= INITIAL_SBOX[i] if table_or_bit is None else self.coef(table_or_bit, i)
        self.state = r

    def step(self, data):
        result = 0
        for bit in range(8):
            if bit == 0:
                self.apply(None)
            result ^= ((self.state >> bit) & 1) << bit
            if not (data >> bit) & 1:
                self.apply(bit)
        return result

    def dec_chunk(self, src):
        self.state = 0xfc
        out = []
        last = self.step(src[0] ^ 0xff)
        for x in src[1:]:
            r = self.step(x ^ 0xff)
            out.append(((last >> 3) ^ (r << 5)) & 0xff)
            last = r
        r = self.step(0)
        out.append(((last >> 3) ^ (r << 5)) & 0xff)
        return bytes(out)


def chip_key(mode, key16):
    return bytes([0xff] * 16) if mode == 'none' else Lockchip().dec_chunk(key16)


def decrypt(data, key):
    key = bytearray(key)
    out = bytearray(data)
    for i in range(len(out)):
        m = i & 15
        out[i] ^= key[m]
        key[m] = (key[m] + 0x54) & 0xff
    return bytes(out)


def read_pack(path):
    raw = open(path, 'rb').read()
    magic, version, count, data_size, _, checksum = struct.unpack_from('<4sIiiII', raw, 0)
    if magic != b'RES\0':
        sys.exit(f'{path}: not a RES pack ({magic!r})')
    directory = bytearray(raw[0x18:0x18 + count * 0x2c])
    k = 0x5c
    for i in range(len(directory)):
        directory[i] ^= k
        k = (k - 0x3f) & 0xff
    data = raw[0x18 + count * 0x2c:0x18 + count * 0x2c + data_size]
    if adler32(data) != checksum:
        print(f'warning: {path}: pack checksum mismatch', file=sys.stderr)
    entries = []
    for i in range(count):
        name, size, offset, csum, key = struct.unpack_from('<16siiI16s', directory, i * 0x2c)
        entries.append((name.split(b'\0')[0].decode('latin-1'), size, offset, csum, bytes(key)))
    return entries, data


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('pack')
    ap.add_argument('outdir', nargs='?')
    ap.add_argument('--chip', choices=('auto', 'none', 'prex3'), default='auto')
    ap.add_argument('--list', action='store_true')
    args = ap.parse_args()
    entries, data = read_pack(args.pack)
    outdir = args.outdir or os.path.splitext(os.path.basename(args.pack))[0]
    if not args.list:
        os.makedirs(outdir, exist_ok=True)
    bad = 0
    for name, size, offset, csum, key in entries:
        enc = data[offset:offset + size]
        modes = ('none', 'prex3') if args.chip == 'auto' else (args.chip,)
        for mode in modes:
            plain = decrypt(enc, chip_key(mode, key))
            if adler32(plain) == csum:
                break
        else:
            bad += 1
            mode = 'BAD'
        print(f'{name:16s} {size:8d}  {mode}')
        if not args.list and mode != 'BAD':
            open(os.path.join(outdir, name), 'wb').write(plain)
    if bad:
        print(f'{bad} entries failed the checksum', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
