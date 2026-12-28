import struct
class PE:
    def __init__(s, path):
        s.d = d = open(path,'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]; s.pe=pe
        n = struct.unpack_from('<H', d, pe+6)[0]; so = struct.unpack_from('<H', d, pe+20)[0]
        s.base, = struct.unpack_from('<I', d, pe+24+28)
        s.secs = []
        for i in range(n):
            nm, vs, va, rs, rp = struct.unpack_from('<8sIIII', d, pe+24+so+40*i)
            s.secs.append((nm.rstrip(b'\0').decode(), s.base+va, vs, rs, rp))
        s.dirs = [struct.unpack_from('<II', d, pe+24+96+8*i) for i in range(16)]
    def off(s, va):
        for nm, a, vs, rs, rp in s.secs:
            if a <= va < a+rs: return rp + va - a
        raise KeyError(hex(va))
    def get(s, va, n):
        o = s.off(va); return s.d[o:o+n]
    def sec(s, name):
        for x in s.secs:
            if x[0]==name: return x
