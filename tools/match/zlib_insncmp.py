#!/usr/bin/env python3
"""fcmp.py OBJDIR  : per-function instruction-stream comparison obj vs EXE using the real function bounds."""
import re, subprocess, sys, difflib, glob
import os
EXE=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','bin','PIU32.EXE')
FUNCS=[(0x41e5cc,'uncompr','_uncompress'),(0x41e64b,'inflate','_inflateReset'),(0x41e68a,'inflate','_inflateEnd'),
(0x41e6c8,'inflate','_inflateInit2_'),(0x41e7ad,'inflate','_inflateInit_'),(0x41e7c4,'inflate','_inflate'),
(0x41eb2b,'infblock','_inflate_blocks_reset'),(0x41eb96,'infblock','_inflate_blocks_new'),(0x41ec23,'infblock','_inflate_blocks'),
(0x41f39b,'infblock','_inflate_blocks_free'),(0x41f3cf,'adler32','_adler32'),(0x41f4e8,'zutil','_zcalloc'),(0x41f4f8,'zutil','_zcfree'),
(0x41f503,'infcodes','_inflate_codes_new'),(0x41f537,'infcodes','_inflate_codes'),(0x41fa9b,'infcodes','_inflate_codes_free'),
(0x41faac,'inftrees','_huft_build'),(0x41fe29,'inftrees','_inflate_trees_bits'),(0x41fea8,'inftrees','_inflate_trees_dynamic'),
(0x41ffab,'inftrees','_inflate_trees_fixed'),(0x41ffda,'infutil','_inflate_flush'),(0x4200c6,'inffast','_inflate_fast')]
END=0x420386
def norm(line):
    m=re.match(r'\s*[0-9a-f]+:\t(?:[0-9a-f]{2} )+\s*\t(.*)',line)
    if not m: return None
    t=m.group(1).strip()
    t=re.sub(r'^(j\w+|call|loop\w*)\s+.*$',lambda x:x.group(1)+' L',t)     # branch targets: layout dependent
    t=re.sub(r'0x[0-9a-f]{6,}','ADDR',t)                                  # data/relocated addresses
    t=re.sub(r'\s+',' ',t)
    return t
def dis_exe(a,b):
    out=subprocess.run(['objdump','-d','-M','intel','--start-address=%#x'%a,'--stop-address=%#x'%b,EXE],capture_output=True,text=True).stdout
    return [x for x in map(norm,out.splitlines()) if x]
def dis_obj(path,fn):
    out=subprocess.run(['objdump','-dr','-M','intel',path],capture_output=True,text=True).stdout
    keep=False; res=[]
    for l in out.splitlines():
        m=re.match(r'[0-9a-f]+ <(.+)>:',l)
        if m:
            if not m.group(1).startswith('$'): keep=(m.group(1)==fn)
            continue
        if not keep: continue
        if re.match(r'\s+[0-9a-f]+:\s+(?:R_386_|dir32|rel32|dir32nb)',l):
            if res: res[-1]=re.sub(r'0x[0-9a-f]+(?!.*0x[0-9a-f])','ADDR',res[-1])   # relocated operand: value unknown in the obj
            continue
        n=norm(l)
        if n: res.append(n)
    while res and res[-1] in ('nop','int3'): res.pop()
    return res
objdir=sys.argv[1]; show=sys.argv[2] if len(sys.argv)>2 else None
tot=0; same=0
for i,(a,o,fn) in enumerate(FUNCS):
    b=FUNCS[i+1][0] if i+1<len(FUNCS) else END
    e=dis_exe(a,b)
    while e and e[-1] in ('nop','int3'): e.pop()
    c=dis_obj('%s/%s.obj'%(objdir,o),fn)
    sm=difflib.SequenceMatcher(None,c,e,autojunk=False)
    ndiff=sum(max(i2-i1,j2-j1) for t,i1,i2,j1,j2 in sm.get_opcodes() if t!='equal')
    tot+=1; same+= (ndiff==0)
    print('%-26s exe=%4d insn obj=%4d insn  differing=%4d %s'%(fn,len(e),len(c),ndiff,'IDENTICAL' if ndiff==0 else ''))
    if show==fn:
        for t,i1,i2,j1,j2 in sm.get_opcodes():
            if t!='equal':
                print('  @obj%d/exe%d'%(i1,j1)); 
                for x in c[i1:i2][:6]: print('    OBJ',x)
                for x in e[j1:j2][:6]: print('    EXE',x)
print('identical (instruction level, targets normalised): %d/%d'%(same,tot))
