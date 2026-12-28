"""coff.py: minimal reader for i386 COFF objects and `ar` libraries (VC6 .obj / .lib), and a writer for generated objects.
Used by the tools/link/layout_data scripts. Only what those scripts need: sections with raw data and relocations,
the symbol table, COMDAT selection, archive members."""
import struct

class Sym:
    __slots__ = ('name', 'value', 'sec', 'type', 'scl', 'naux', 'aux', 'index')
    def __repr__(s): return 'Sym(%s,%#x,sec=%d,scl=%d)' % (s.name, s.value, s.sec, s.scl)

class Sec:
    __slots__ = ('name', 'vsize', 'size', 'data', 'relocs', 'flags', 'index', 'comdat_sel', 'comdat_assoc')
    @property
    def align(s):
        a = (s.flags >> 20) & 0xf
        return 1 << (a - 1) if a else 16
    @property
    def is_comdat(s): return bool(s.flags & 0x1000)
    @property
    def is_bss(s): return bool(s.flags & 0x80)

class Coff:
    def __init__(s, data, name=''):
        s.name = name; s.raw = data
        mach, nsec, _ts, symoff, nsym, optsz, _ch = struct.unpack_from('<HHIIIHH', data, 0)
        s.ok = mach == 0x14c and nsec < 0xfff0
        s.secs = []; s.syms = []; s.symidx = {}
        if not s.ok: return
        stroff = symoff + 18 * nsym
        def cstr(off):
            e = data.index(b'\0', stroff + off); return data[stroff + off:e].decode('latin-1')
        for i in range(nsec):
            nm, vs, va, sz, ptr, rptr, lptr, nrel, nlin, fl = struct.unpack_from('<8sIIIIIIHHI', data, 20 + optsz + 40 * i)
            nm = nm.rstrip(b'\0').decode('latin-1')
            if nm.startswith('/'): nm = cstr(int(nm[1:]))
            sec = Sec(); sec.name = nm; sec.vsize = vs; sec.size = sz; sec.flags = fl; sec.index = i + 1
            sec.comdat_sel = 0; sec.comdat_assoc = 0
            sec.data = b'' if (fl & 0x80 or ptr == 0) else data[ptr:ptr + sz]
            sec.relocs = [struct.unpack_from('<IIH', data, rptr + 10 * k) for k in range(nrel)]   # (offset, symindex, type)
            s.secs.append(sec)
        i = 0
        while i < nsym:
            nm, val, sc, ty, scl, naux = struct.unpack_from('<8sIhHBB', data, symoff + 18 * i)
            if nm[:4] == b'\0\0\0\0': nm = cstr(struct.unpack_from('<I', nm, 4)[0])
            else: nm = nm.rstrip(b'\0').decode('latin-1')
            y = Sym(); y.name = nm; y.value = val; y.sec = sc; y.type = ty; y.scl = scl; y.naux = naux; y.index = i
            y.aux = data[symoff + 18 * (i + 1): symoff + 18 * (i + 1 + naux)]
            s.syms.append(y); s.symidx[i] = y
            if scl == 3 and naux and val == 0 and sc > 0 and nm == s.secs[sc - 1].name:      # section definition aux
                ln, nr, nl, chk, num, sel = struct.unpack_from('<IHHIHB', y.aux, 0)
                s.secs[sc - 1].comdat_sel = sel; s.secs[sc - 1].comdat_assoc = num
            i += 1 + naux
    def sec_syms(s, secindex):
        return [y for y in s.syms if y.sec == secindex and y.scl in (2, 3)]
    def comdat_symbol(s, sec):
        """the symbol a COMDAT section is known by: the first non-section symbol defined in it"""
        for y in s.syms:
            if y.sec == sec.index and not (y.scl == 3 and y.naux and y.name == sec.name): return y
        return None

def archive_members(path):
    """yield (member_name, bytes) for each object in an `ar` library, in file order"""
    d = open(path, 'rb').read()
    if d[:8] != b'!<arch>\n': raise SystemExit(path + ': not a library')
    p = 8; longnames = b''
    while p + 60 <= len(d):
        nm = d[p:p + 16].decode('latin-1').rstrip(); size = int(d[p + 48:p + 58]); body = d[p + 60:p + 60 + size]
        p += 60 + size + (size & 1)
        if nm == '/' : continue
        if nm == '//': longnames = body; continue
        if nm.startswith('/'):
            o = int(nm[1:]); nm = longnames[o:longnames.index(b'\0', o)].decode('latin-1')
        else: nm = nm.rstrip('/')
        yield nm, body

class Writer:
    """one generated COFF object: sections with data, relocations, external symbols and COMDAT sections"""
    def __init__(s):
        s.secs = []; s.syms = []; s.symindex = {}; s.strtab = bytearray(); s.nidx = 0
    def _name8(s, n):
        b = n.encode('latin-1')
        if len(b) <= 8: return b.ljust(8, b'\0')
        off = len(s.strtab) + 4; s.strtab.extend(b + b'\0'); return struct.pack('<II', 0, off)
    def section(s, name, data, flags, vsize=0):
        """data: bytes (or None with vsize for bss). returns the 1-based section number"""
        s.secs.append([name, data, flags, [], vsize]); return len(s.secs)
    def _add(s, name, value, sec, typ, scl, aux=b''):
        s.syms.append([name, value, sec, typ, scl, aux]); i = s.nidx; s.nidx += 1 + len(aux) // 18; return i
    def symbol(s, name, value=0, sec=0, scl=2, typ=0):
        """define (sec > 0) or declare (sec == 0) an external symbol; returns its symbol-table index"""
        if name in s.symindex:
            pos, i = s.symindex[name]
            if sec: s.syms[pos][1:5] = [value, sec, typ, scl]
            return i
        i = s._add(name, value, sec, typ, scl); s.symindex[name] = (len(s.syms) - 1, i); return i
    def comdat(s, name, data, flags, symname, selection=2):
        """a COMDAT section known by the external symbol symname (at offset 0)"""
        n = s.section(name, data, flags | 0x1000)
        s._add(name, 0, n, 0, 3, struct.pack('<IHHIHB3x', len(data), 0, 0, 0, 0, selection))
        s.symbol(symname, 0, n)
        return n
    def reloc(s, sec, offset, symname, typ=6):
        s.secs[sec - 1][3].append((offset, symname, typ))     # the symbol index is taken when the file is written
    def write(s, path):
        for sec in s.secs:                                    # undefined targets go after every defined symbol
            sec[3] = [(off, s.symbol(nm), ty) for off, nm, ty in sec[3]]
        nsec = len(s.secs); p = 20 + 40 * nsec; heads = b''; body = bytearray()
        for name, data, flags, relocs, vsize in s.secs:
            dptr = rptr = 0; size = vsize
            if data is not None:
                dptr = p + len(body); body += bytes(data); size = len(data)
                if len(body) & 1: body += b'\0'
            if relocs:
                if len(relocs) > 0xffff: raise SystemExit('too many relocations in ' + name)
                rptr = p + len(body); body += b''.join(struct.pack('<IIH', *r) for r in relocs)
            heads += struct.pack('<8sIIIIIIHHI', name.encode(), 0, 0, size, dptr, rptr, 0, len(relocs), 0, flags)
        symoff = p + len(body)
        st = b''.join(s._name8(n) + struct.pack('<IhHBB', v, sc, ty, scl, len(aux) // 18) + aux for n, v, sc, ty, scl, aux in s.syms)
        head = struct.pack('<HHIIIHH', 0x14c, nsec, 0, symoff, s.nidx, 0, 0)
        open(path, 'wb').write(head + heads + bytes(body) + st + struct.pack('<I', len(s.strtab) + 4) + bytes(s.strtab))
