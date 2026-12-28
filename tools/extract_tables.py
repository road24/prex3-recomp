#!/usr/bin/env python3
"""Emit the initialized game tables of PIU32.EXE as C (plan A, DATA.md).

Reads the original executable and writes:
  <out>/game_tables.c   initializers for the tables named in DATA.md
  <out>/game_tables.h   declarations of the tables piu32.h does not declare
  <out>/lockchip_vectors.c  the lockchip self-test vectors (for a unit test)

Types come from src/generated/piu32.h: a table the
header declares is defined with exactly the header's declarator, and its
element count must match the spec. Only tables the decompiled code does not
name (unreferenced, or reached through another symbol) get their own
declaration in game_tables.h.

Every byte of the game's initialized .data (0x43a000-0x442600) that is
non-zero and not part of a string must be covered by a spec below or end up
in a raw "unidentified" blob; the script prints a coverage report so nothing
is dropped silently. Raw blobs that contain dwords looking like addresses
inside the image are flagged, because the EXE has no relocation table and
such values would be wrong in a rebuild.

Usage: tools/extract_tables.py [--exe bin/PIU32.EXE] [--header src/generated/piu32.h]
                              [--out src/generated]
"""
import argparse
import os
import re
import struct
import sys

GAME_DATA = (0x43A000, 0x442600)
# compiler-generated CRT/C++ initializer pointer tables (_initterm); not emitted
SKIP = [(0x43A000, 0x43A0A0)]
IMAGE = (0x401000, 0x1315EC8)
TEXT = (0x401000, 0x437000)


class Exe:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', self.d, 0x3C)[0]
        nsec = struct.unpack_from('<H', self.d, pe + 6)[0]
        opt = struct.unpack_from('<H', self.d, pe + 20)[0]
        self.base = struct.unpack_from('<I', self.d, pe + 24 + 28)[0]
        self.secs = []
        o = pe + 24 + opt
        for i in range(nsec):
            name, vs, va, rs, ro = struct.unpack_from('<8sIIII', self.d, o + 40 * i)
            self.secs.append((self.base + va, vs, rs, ro))

    def read(self, addr, n):
        for va, vs, rs, ro in self.secs:
            if va <= addr and addr + n <= va + max(vs, rs):
                out = bytearray()
                for a in range(addr, addr + n):
                    off = a - va
                    out.append(self.d[ro + off] if off < rs else 0)
                return bytes(out)
        raise ValueError('address %#x not in image' % addr)

    def u8(self, a): return self.read(a, 1)[0]
    def u16(self, a): return struct.unpack('<H', self.read(a, 2))[0]
    def i32(self, a): return struct.unpack('<i', self.read(a, 4))[0]
    def u32(self, a): return struct.unpack('<I', self.read(a, 4))[0]
    def f32(self, a): return struct.unpack('<f', self.read(a, 4))[0]

    def cstr(self, a):
        out = bytearray()
        while True:
            c = self.u8(a)
            if c == 0:
                return bytes(out)
            out.append(c)
            a += 1


def load_functions(path):
    names = {}
    for line in open(path):
        if line.startswith('#') or not line.strip():
            continue
        a, n = line.split('\t')
        names[int(a, 16)] = n.strip()
    return names


def c_string(b):
    """C string literal for raw bytes (EUC-KR text kept as hex escapes)."""
    out = '"'
    prev_hex = False
    for c in b:
        ch = chr(c)
        if c == 0x5C:
            s = '\\\\'
        elif c == 0x22:
            s = '\\"'
        elif c == 0x0A:
            s = '\\n'
        elif c == 0x0D:
            s = '\\r'
        elif c == 0x09:
            s = '\\t'
        elif 32 <= c < 127:
            # a hex escape would swallow a following hex digit
            s = ('""' + ch) if prev_hex and ch in '0123456789abcdefABCDEF' else ch
        else:
            s = '\\x%02x' % c
        prev_hex = s.startswith('\\x')
        out += s
    return out + '"'


def c_float(v):
    r = repr(float(v))
    if 'e' not in r and '.' not in r:
        r += '.0'
    return r + 'f'


# --- table specs -----------------------------------------------------------
# kind: u8 i8 u16 i32 u32 f32 char (byte array emitted as numbers),
#       str (char* to a string), fn (pointer to a game function),
#       struct:<Name> (fields listed in STRUCTS)

# Field kinds in declaration order; the struct types themselves are in piu32.h
# (game structs) or the SDK headers (PIXELFORMATDESCRIPTOR).
STRUCTS = {
    'ConsoleCommand': [('name', 'str'), ('handler', 'fn')],
    'SongBanner': [('tga_name', 'str'), ('texture', 'i32'), ('song_ids[0]', 'i32'), ('song_ids[1]', 'i32')],
    'PIXELFORMATDESCRIPTOR': [('nSize', 'u16'), ('nVersion', 'u16'), ('dwFlags', 'u32')]
                             + [('c%d' % i, 'u8') for i in range(20)]
                             + [('dwLayerMask', 'u32'), ('dwVisibleMask', 'u32'), ('dwDamageMask', 'u32')],
}
SIZES = {'u8': 1, 'i8': 1, 'char': 1, 'u16': 2, 'i32': 4, 'u32': 4, 'f32': 4, 'str': 4, 'fn': 4}
CTYPE = {'u8': 'unsigned char', 'i8': 'signed char', 'char': 'char', 'u16': 'unsigned short',
         'i32': 'int', 'u32': 'unsigned int', 'f32': 'float', 'str': 'char *', 'fn': 'void *'}

# (name, address, kind, count or None for a scalar, comment)
SPECS = [
    # sgl / BGA / scene
    ('g_bga_color_scale', 0x43A500, 'f32', None, 'BGA RGB multiplier'),
    ('g_bga_alpha_scale', 0x43A504, 'f32', None, 'BGA alpha multiplier'),
    ('g_scene_state', 0x43A59C, 'i32', None, 'initial scene: 1 = warning screen'),
    ('g_dir_suffixes', 0x43A5A0, 'str', 2, 'pump_set_dir suffixes (both "")'),
    ('g_unreferenced_string_ptrs', 0x43A5A8, 'str', 3, 'unused: "\\\\DATA2", "\\\\DATA1", message'),
    ('g_console_commands', 0x43A848, 'struct:ConsoleCommand', 16, 'debug console commands, NULL terminated'),
    # fonts
    ('g_ascii_font_8x16', 0x43ACF8, 'u8', 4096, '8x16 ASCII font, 256 glyphs'),
    ('g_hangul_initial_glyphs', 0x43BCF8, 'u8', 5120, 'Hangul initial consonants, 8 sets x 20 x 32'),
    ('g_hangul_vowel_glyphs', 0x43D0F8, 'u8', 2816, 'Hangul vowels, 4 sets x 22 x 32'),
    ('g_hangul_final_glyphs', 0x43DBF8, 'u8', 3584, 'Hangul final consonants, 4 sets x 28 x 32'),
    ('g_ks_to_johab', 0x43E9F8, 'u16', 2350, 'KS X 1001 syllable -> Johab code'),
    ('g_johab_initial_index', 0x43FC54, 'u8', 32, 'Johab initial field -> glyph'),
    ('g_johab_vowel_index', 0x43FC74, 'u8', 32, 'Johab vowel field -> glyph'),
    ('g_johab_final_index', 0x43FC94, 'u8', 32, 'Johab final field -> glyph'),
    ('g_hangul_initial_set_no_final', 0x43FCB4, 'u8', 24, 'initial glyph set by vowel, no final'),
    ('g_hangul_initial_set_with_final', 0x43FCCC, 'u8', 24, 'initial glyph set by vowel, with final'),
    ('g_hangul_final_set', 0x43FCE4, 'u8', 24, 'final glyph set by vowel'),
    ('g_big_font_glyph_col', 0x43FCFC, 'i8', 60, 'big font glyph column'),
    ('g_big_font_glyph_row', 0x43FD38, 'i8', 60, 'big font glyph row'),
    ('g_big_font_charset', 0x43FD74, 'char', 60, 'big font / name wheel characters'),
    # name entry, attract, gameplay
    ('g_name_wheel_scroll_enabled', 0x43FDB0, 'i32', None, ''),
    ('g_name_wheel_x', 0x43FDB4, 'f32', 6, ''),
    ('g_name_wheel_y', 0x43FDCC, 'f32', 6, ''),
    ('g_name_wheel_scale', 0x43FDE4, 'f32', 5, ''),
    ('g_attract_light_patterns', 0x43FE90, 'u32', 8, ''),
    ('g_start_screen_frame_base', 0x43FEB0, 'i32', 16, '4 tables x 4 languages'),
    ('g_p1_scroll_speed', 0x43FF28, 'i32', None, ''),
    ('g_p2_scroll_speed', 0x43FF2C, 'i32', None, ''),
    ('g_p1_high_speed', 0x43FF30, 'i32', None, ''),
    ('g_p2_high_speed', 0x43FF34, 'i32', None, ''),
    ('g_game_flags', 0x43FF38, 'u32', None, ''),
    ('g_panel_flash_alpha', 0x43FF3C, 'f32', 9, ''),
    ('g_judgment_x', 0x43FF68, 'i32', 3, ''),
    ('g_judgment_popin_scale', 0x43FF74, 'f32', 14, 'read backwards by display timer'),
    ('g_judgment_stepgw_scale', 0x43FFAC, 'f32', None, 'fixed STEPG/STEPW scale'),
    ('g_judgment_fade_x_scale', 0x43FFB0, 'f32', 8, ''),
    ('g_panel_column', 0x43FFD0, 'i32', 10, 'chart column by numpad panel position'),
    ('g_panel_input_mask', 0x43FFF8, 'u32', 20, 'input bit per player and panel position'),
    ('g_p1_speed_step', 0x440048, 'i32', None, ''),
    ('g_p2_speed_step', 0x44004C, 'i32', None, ''),
    ('g_gauge_beat_pulse', 0x440050, 'f32', 60, '60 - g_beat_phase; the last 20 entries are 0'),
    ('g_step_codes_9', 0x4402F0, 'u8', 45, ''),
    ('g_step_codes_5', 0x440320, 'u8', 10, ''),
    ('g_step_code_reset', 0x44032C, 'u8', 6, ''),
    ('g_song_list_mode', 0x44033C, 'i32', None, ''),
    ('g_prev_select_channel', 0x440340, 'i32', None, ''),
    ('g_stage_cfg_delimiters', 0x440344, 'str', 1, 'STAGE.CFG T-record delimiters ":\\n\\r"'),
    ('g_unreferenced_44034c', 0x44034C, 'u8', 8, 'no references in this build'),
    ('g_unreferenced_440354', 0x440354, 'f32', 20, 'no references in this build (song select layout floats?)'),
    ('g_unreferenced_4403a4', 0x4403A4, 'i32', 6, 'no references in this build (540..640)'),
    ('g_song_select_layer_frame_base', 0x4403BC, 'i32', 8, 'BGA frame offsets of song select layers'),
    ('g_song_banners', 0x4403E0, 'struct:SongBanner', 45, ''),
    ('g_title_card_color', 0x4406B0, 'u8', 4, 'RGBA for show_fullscreen_rgb_640x480'),
    ('g_screen_test_colors', 0x4409C8, 'f32', 24, '8 RGB colours'),
    ('g_sound_test_wave', 0x440A28, 'i32', None, ''),
    ('g_sound_test_song', 0x440A2C, 'i32', None, ''),
    ('g_eeprom_test_passed', 0x440A58, 'i32', None, ''),
    ('g_sound_test_menu_text', 0x440A5C, 'str', 6, '{Korean, English} pairs'),
    ('g_clear_bookkeeping_text', 0x440A74, 'str', 4, '{Korean, English} pairs'),
    ('g_bookkeeping_menu_text', 0x440A84, 'str', 4, '{Korean, English} pairs'),
    ('g_port_2ae_eeprom_shadow', 0x441360, 'u16', None, ''),
    ('g_window_mode', 0x441364, 'i32', None, '0 fullscreen, 1 window, 2 borderless'),
    ('g_pixel_format_template', 0x441368, 'struct:PIXELFORMATDESCRIPTOR', None, 'init_gl_window static (nSize, nVersion, dwFlags set)'),
    ('g_coin1_debounce', 0x44130C, 'u16', None, 'ticks since the last coin 1 pulse'),
    ('g_coin2_debounce', 0x44130E, 'u16', None, 'ticks since the last coin 2 pulse'),
    ('g_port_2ae_shadow', 0x441648, 'u16', None, ''),
    ('g_current_res_pack', 0x442454, 'i32', None, ''),
    # .rdata: one-slot vtables (scalar deleting destructor only)
    ('g_log_object_vtable', 0x4372F8, 'fn', 1, 'LogObject vtable'),
    ('g_han_vtable', 0x437304, 'fn', 1, 'Han vtable'),
    ('g_media_player_vtable', 0x437588, 'fn', 1, 'MediaPlayer vtable'),
]
LOCKCHIP = [
    ('g_lockchip_test_challenges', 0x441650, 'u8', 1700, ''),
    ('g_lockchip_test_responses', 0x441CF8, 'u8', 1700, ''),
    ('g_lockchip_test_lengths', 0x4423A0, 'u8', 100, ''),
]


def kind_size(kind):
    if kind.startswith('struct:'):
        return sum(SIZES[k] for _, k in STRUCTS[kind[7:]])
    return SIZES[kind]


def load_header_decls(path):
    """name -> C declarator for every extern in piu32.h."""
    decls = {}
    for m in re.finditer(r'^extern (.*?);  /\*', open(path).read(), re.M):
        decl = m.group(1)
        name = re.search(r'(\w+)\s*((\[\d+\])*)$', decl).group(1)
        decls[name] = decl
    return decls


class Emitter:
    def __init__(self, exe, funcs, header):
        self.exe = exe
        self.funcs = funcs
        self.header = header
        self.used_funcs = set()
        self.warnings = []

    def value(self, kind, addr, name):
        e = self.exe
        if kind in ('u8', 'char'):
            return '0x%02x' % e.u8(addr)
        if kind == 'i8':
            return str(struct.unpack('<b', e.read(addr, 1))[0])
        if kind == 'u16':
            return '0x%04x' % e.u16(addr)
        if kind == 'i32':
            return str(e.i32(addr))
        if kind == 'u32':
            return '0x%08x' % e.u32(addr)
        if kind == 'f32':
            return c_float(e.f32(addr))
        if kind == 'str':
            p = e.u32(addr)
            return 'NULL' if p == 0 else c_string(e.cstr(p))
        if kind == 'fn':
            p = e.u32(addr)
            if p == 0:
                return 'NULL'
            if p not in self.funcs:
                self.warnings.append('%s: function pointer %#x has no name' % (name, p))
                return '(void *)0x%08x /* unknown */' % p
            self.used_funcs.add(self.funcs[p])
            return '(void *)%s' % self.funcs[p]
        raise ValueError(kind)

    def element(self, kind, addr, name):
        if kind.startswith('struct:'):
            parts = []
            off = 0
            for _, fk in STRUCTS[kind[7:]]:
                parts.append(self.value(fk, addr + off, name))
                off += SIZES[fk]
            return '{ ' + ', '.join(parts) + ' }'
        return self.value(kind, addr, name)

    def ctype(self, kind):
        return kind[7:] if kind.startswith('struct:') else CTYPE[kind]

    def declarator(self, spec):
        """The C declarator: piu32.h's when the header declares the table."""
        name, addr, kind, count, _ = spec
        if name not in self.header:
            return '%s %s%s' % (self.ctype(kind), name, '' if count is None else '[%d]' % count)
        decl = self.header[name]
        dims = re.findall(r'\[(\d+)\]', decl[decl.index(name):])
        if len(dims) > 1 or (dims and int(dims[0]) != count) or (not dims and count not in (None, 1)):
            raise SystemExit('%s: piu32.h declares "%s" but the spec has count %s' % (name, decl, count))
        return decl

    def definition(self, spec):
        name, addr, kind, count, comment = spec
        size = kind_size(kind)
        head = '/* %#010x%s */\n' % (addr, (' ' + comment) if comment else '')
        decl = self.declarator(spec)
        if not decl.endswith(']'):
            return head + '%s = %s;\n' % (decl, self.element(kind, addr, name))
        items = [self.element(kind, addr + i * size, name) for i in range(count)]
        per_line = 16 if kind in ('u8', 'i8', 'char') else (8 if kind in ('u16', 'i32', 'u32', 'f32') else 1)
        lines = []
        for i in range(0, len(items), per_line):
            lines.append('    ' + ', '.join(items[i:i + per_line]) + ',')
        return head + '%s = {\n%s\n};\n' % (decl, '\n'.join(lines))

    def declaration(self, spec):
        return 'extern %s;' % self.declarator(spec)


def string_mask(exe, lo, hi):
    """Bytes that belong to NUL-terminated printable strings (>= 3 chars)."""
    data = exe.read(lo, hi - lo)
    mask = bytearray(len(data))
    i = 0
    while i < len(data):
        j = i
        while j < len(data) and (32 <= data[j] < 127 or data[j] in (9, 10, 13) or data[j] >= 0xA1):
            j += 1
        if j < len(data) and data[j] == 0 and (j - i >= 2 or (j - i == 1 and (lo + i) % 4 == 0)):
            for k in range(i, j + 1):
                mask[k] = 1
            i = j + 1
        else:
            i = max(i + 1, j)
    return data, mask


def coverage(exe, specs):
    lo, hi = GAME_DATA
    data, mask = string_mask(exe, lo, hi)
    covered = bytearray(len(data))
    for s0, e0 in SKIP:
        for a in range(s0, e0):
            covered[a - lo] = 1
    for name, addr, kind, count, _ in specs:
        n = kind_size(kind) * (1 if count is None else count)
        for a in range(addr, addr + n):
            if lo <= a < hi:
                covered[a - lo] = 1
                mask[a - lo] = 0  # a spec overrides the string guess
    runs = []
    i = 0
    while i < len(data):
        if data[i] and not covered[i] and not mask[i]:
            s = i
            while i < len(data) and not covered[i] and not mask[i] and (data[i] or (i + 1 < len(data) and data[i + 1] and not covered[i + 1] and not mask[i + 1])):
                i += 1
            runs.append((lo + s, lo + i))
        else:
            i += 1
    return runs


def pointer_like(exe, s, e):
    hits = []
    a = (s + 3) & ~3
    while a + 4 <= e:
        v = exe.u32(a)
        if IMAGE[0] <= v < IMAGE[1]:
            hits.append((a, v))
        a += 4
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--exe', default='bin/PIU32.EXE')
    ap.add_argument('--functions', default='tools/functions.tsv')
    ap.add_argument('--header', default='src/generated/piu32.h')
    ap.add_argument('--out', default='src/generated')
    args = ap.parse_args()

    exe = Exe(args.exe)
    em = Emitter(exe, load_functions(args.functions), load_header_decls(args.header))
    os.makedirs(args.out, exist_ok=True)

    runs = coverage(exe, SPECS + LOCKCHIP)
    raw = []
    for s, e in runs:
        name = 'g_unidentified_%06x' % s
        raw.append((name, s, 'u8', e - s, 'unidentified initialized data'))
        for a, v in pointer_like(exe, s, e):
            em.warnings.append('%s: dword at %#x = %#x looks like an image address (needs a real symbol)' % (name, a, v))

    body = [em.definition(s) for s in SPECS + raw]
    with open(os.path.join(args.out, 'game_tables.c'), 'w') as f:
        f.write('/* Generated by tools/extract_tables.py from PIU32.EXE. Do not edit. */\n')
        f.write('#include "game_tables.h"\n\n')
        f.write('\n'.join(body))
    with open(os.path.join(args.out, 'lockchip_vectors.c'), 'w') as f:
        f.write('/* Generated by tools/extract_tables.py from PIU32.EXE. Do not edit.\n'
                ' * lockchip self-test vectors: lengths[i] bytes of challenge/response per vector. */\n'
                '#include "game_tables.h"\n\n')
        f.write('\n'.join(em.definition(s) for s in LOCKCHIP))
    with open(os.path.join(args.out, 'game_tables.h'), 'w') as f:
        f.write('/* Generated by tools/extract_tables.py from PIU32.EXE. Do not edit. */\n')
        f.write('#ifndef GAME_TABLES_H\n#define GAME_TABLES_H\n\n#include "piu32.h"\n\n')
        f.write('/* Tables that piu32.h does not declare (the decompiled code does not name them). */\n')
        for s in SPECS + raw + LOCKCHIP:
            if s[0] not in em.header:
                f.write(em.declaration(s) + '\n')
        f.write('\n#endif\n')

    total = sum(kind_size(k) * (1 if c is None else c) for _, _, k, c, _ in SPECS)
    print('emitted %d tables (%d bytes), %d lockchip tables, %d unidentified blobs (%d bytes)' % (
        len(SPECS), total, len(LOCKCHIP), len(raw), sum(e - s for _, s, _, e, _ in [(r[0], r[1], 0, r[1] + r[3], 0) for r in raw])))
    for _, s, _, n, _ in raw:
        print('  unidentified %#x-%#x (%d bytes)' % (s, s + n, n))
    for w in em.warnings:
        print('WARNING:', w)
    return 0


if __name__ == '__main__':
    sys.exit(main())
