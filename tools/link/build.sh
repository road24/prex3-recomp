#!/bin/bash
# tools/link/build.sh
# Link flavor: compile the PIU_ORIGINAL code path with the original compilers (same settings as tools/match/build.sh)
# and LINK it into a Windows EXE laid out like bin/PIU32.EXE: $LINK_WORK/PIU32_REBUILT.EXE (+ .map, .sym.tsv), the
# linker's output, and $LINK_WORK/PIU32_REBUILT.pchack.EXE = that file + the original's link time and Rich header
# (patch_pe_header.py, a COPY) + the PC-hack patch (apply_pchack.py), which is byte-identical to bin/PIU32.EXE.
# See tools/link/README.md.
# Everything happens in $LINK_WORK (default /mnt/c/msvc-link); nothing under tools/match or its work dir is written
# (tools/match/shim is read, tools/match/modmatch.py is run read-only as a check).
# Environment: VC6PP, VC7DIR (toolchains), LINK_WORK, LINK_ROOT (source root), LINK_JOBS.
# zlib and libpng are compiled once; delete $LINK_WORK/obj/zlib and $LINK_WORK/obj/png to recompile them.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); LD="$HERE/layout_data"; ROOT=${LINK_ROOT:-$(cd "$HERE/../.." && pwd)}
VC6=${VC6PP:-/mnt/c/msvc600pp-test}; VC7=${VC7DIR:-/mnt/c/msvc700-test}; WORK=${LINK_WORK:-/mnt/c/msvc-link}
SHIM="$ROOT/tools/match/shim"
[ -x "$VC6/VC98/Bin/CL.EXE" ] || { echo "VC6 SP5 PP not found at $VC6 (see tools/match/README.md)"; exit 2; }
VC7CL=$(ls "$VC7"/Vc7/bin/cl.exe "$VC7"/Vc7/bin/CL.EXE 2>/dev/null | head -1)
mkdir -p "$WORK"/{tree,shim,obj/game,obj/data,obj/zlib,obj/png,obj/misc,gen}
WW=$(wslpath -w "$WORK"); WV=$(wslpath -w "$VC6"); WV7=$(wslpath -w "$VC7")
CL6="$VC6/VC98/Bin/CL.EXE"; LINK6="$VC6/VC98/Bin/LINK.EXE"; RC6=$(ls "$VC6"/Common/MSDev98/Bin/RC.EXE 2>/dev/null | head -1)
chmod +x "$VC6"/VC98/Bin/*.EXE "$VC6"/VC98/Bin/*.DLL 2>/dev/null || true

# ---- 1. source copy with the same compatibility edits as the matching build (tools/match/build.sh) -------------------
rsync -a --delete --exclude '*.o' "$ROOT/src/" "$WORK/tree/src/"
mkdir -p "$WORK/tree/third_party"
rsync -a "$ROOT/third_party/libpng-1.2.5" "$ROOT/third_party/zlib-1.1.4" "$WORK/tree/third_party/"
rsync -a --delete "$SHIM/" "$WORK/shim/"
grep -rl 'long long' "$WORK/tree/src" | xargs -r sed -i 's/unsigned long long/unsigned __int64/g; s/long long/__int64/g'
sed -i -E 's/^#define ([A-Za-z_0-9]+) \(\*\(piu_t_([A-Za-z_0-9]+) \*\)\(g_piu_bss \+ PIU_BSS_[A-Za-z_0-9]+\)\)(.*)$/extern piu_t_\2 \1;\3/' "$WORK/tree/src/generated/piu32.h"
sed -i '/^#define _Static_assert static_assert$/d; /^#define _Alignof alignof$/d' "$WORK/tree/src/generated/piu32.h"
python3 - "$WORK/tree/src/generated/piu32.h" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
s = s.replace('#ifdef __cplusplus\nextern "C" {\n#endif\n', '', 1)
i = s.rindex('#ifdef __cplusplus\n}\n#endif\n'); s = s[:i] + s[i + len('#ifdef __cplusplus\n}\n#endif\n'):]
open(p, 'w').write(s)
PY

INC="/I ${WW}\\shim /I ${WW}\\tree\\src\\generated /I ${WW}\\tree\\src\\game /I ${WW}\\tree\\src\\platform /I ${WW}\\tree\\third_party\\libpng-1.2.5 /I ${WW}\\tree\\third_party\\zlib-1.1.4 /I ${WV}\\VC98\\Include"
GAMEFLAGS="/nologo /c /O2 /MT /w /DPIU_ORIGINAL $LINK_DEFS /D_CTYPE_DISABLE_MACROS"
JOBS=${LINK_JOBS:-$(nproc)}
export CL6 WW WV WORK INC GAMEFLAGS

# ---- 2. game modules: same command line as the matching build ---------------------------------------------------------
cd "$WORK/tree"
rm -f "$WORK"/obj/game/*.obj "$WORK"/obj/game/*.log
compile_game() {
  f=$1; b=$(basename $f .c); b=$(basename $b .cpp)
  TP=""; case "$f" in *.cpp) TP="/TP /GX";; esac
  "$CL6" $GAMEFLAGS $TP $INC /Fo"${WW}\\obj\\game\\\\" $f > "$WORK/obj/game/$b.log" 2>&1 || true
}
export -f compile_game
ls src/game/*.c src/game/*.cpp | xargs -P "$JOBS" -I{} bash -c 'compile_game {}'
bad=""; ok=0
for f in src/game/*.c src/game/*.cpp; do b=$(basename $f .c); b=$(basename $b .cpp); if [ -f "$WORK/obj/game/$b.obj" ]; then ok=$((ok+1)); else bad="$bad $b"; fi; done
echo "game modules: compiled=$ok failed:$bad"

# ---- 3. data definitions (globals, strings, tables) and the link-flavor shims -------------------------------------------
python3 -I "$HERE/gen_defs.py" "$WORK/tree/src/generated/piu32.h" "$WORK/tree/src/generated/piu32_globals.c" "$WORK/gen/link_strings.c" "$WORK/obj/data/link_bss.obj.new"
rm -f "$WORK"/obj/data/*.obj "$WORK"/obj/misc/*.obj; mv "$WORK/obj/data/link_bss.obj.new" "$WORK/obj/data/link_bss.obj"
cp "$HERE"/link_*.c "$WORK/gen/"
cc_c() {  # cc_c OUTDIR FILE...: compile C with the game flags
  d=$1; shift
  for f in "$@"; do "$CL6" $GAMEFLAGS $INC /Fo"${WW}\\obj\\$d\\\\" "$f" 2>&1 | tr -d "\r" | grep -v '^[A-Za-z_0-9]*\.c$' || true; done
}
cc_c data ../gen/link_strings.c src/generated/game_tables.c src/generated/lockchip_vectors.c
STUBBED=""
python3 -I "$HERE/gen_abs.py" "$ROOT/src/game/static_init_unused.h" "$WORK/obj/data/link_abs.obj"
# port modules that may not compile with VC6 yet: use the module when it does, a link-flavor replacement otherwise
if [ ! -f "$WORK/obj/game/crt_init.obj" ]; then cc_c misc ../gen/link_crt_init.c; STUBBED="$STUBBED crt_init(link_crt_init.c)"; fi
if [ ! -f "$WORK/obj/game/dsound.obj" ]; then cc_c misc ../gen/link_dsound_stub.c; STUBBED="$STUBBED dsound(link_dsound_stub.c:NO-SOUND)"; fi
if [ ! -f "$WORK/obj/game/respack.obj" ]; then echo "respack.c does not compile: no replacement, the link will fail"; fi

# ---- 4. zlib 1.1.4 (VC7.0 /O1, as matched by tools/match/zlib_insncmp.py) and libpng 1.2.5 (VC6 /O1) as libraries --------
if [ ! -f "$WORK/obj/zlib/inflate.obj" ] || [ ! -f "$WORK/obj/png/crc32.obj" ]; then
  ( cd "$WORK/tree/third_party/zlib-1.1.4"
    ZC="$CL6"; ZI="/I ${WV}\\VC98\\Include"
    if [ -n "$VC7CL" ]; then chmod +x "$VC7"/Vc7/bin/* 2>/dev/null || true; ZC="$VC7CL"; ZI="/I ${WV7}\\Vc7\\include /I ${WV7}\\Vc7\\PlatformSDK\\include"; else echo "VC7 not found: zlib built with VC6"; fi
    "$ZC" /nologo /c /O1 /ML /w $ZI /Fo"${WW}\\obj\\zlib\\\\" adler32.c compress.c crc32.c deflate.c gzio.c infblock.c infcodes.c \
        inffast.c inflate.c inftrees.c infutil.c trees.c uncompr.c zutil.c 2>&1 | tr -d "\r" | grep -v '^[A-Za-z_0-9]*\.c$\|^Generating Code' || true )
  ( cd "$WORK/tree/third_party/libpng-1.2.5"
    "$CL6" /nologo /c /O1 /ML /w /I "${WW}\\tree\\third_party\\zlib-1.1.4" /I "${WV}\\VC98\\Include" /Fo"${WW}\\obj\\png\\\\" png.c pngerror.c pngget.c \
        pngmem.c pngpread.c pngread.c pngrio.c pngrtran.c pngrutil.c pngset.c pngtrans.c pngvcrd.c pngwio.c pngwrite.c pngwtran.c pngwutil.c 2>&1 | tr -d "\r" \
        | grep -v '^[A-Za-z_0-9]*\.c$\|^Generating Code' || true
    # zlib's crc32.c is the exception among the zlib files: in PIU32.EXE crc32 sits between libpng's pngtrans and pngset
    # and is the code VC6 /O1 makes (272 bytes; VC7.0 /O1 makes 265), so it was built with libpng, not with zlib
    "$CL6" /nologo /c /O1 /ML /w /I "${WV}\\VC98\\Include" /Fo"${WW}\\obj\\png\\\\" ..\\zlib-1.1.4\\crc32.c 2>&1 | tr -d "\r" | grep -v '^[A-Za-z_0-9]*\.c$' || true )
fi

# ---- 5. DSOUND import library: the original imports DSOUND.dll by ordinal 1 only (DirectSoundCreate) ------------------------
( cd "$WORK/gen"
  printf 'LIBRARY DSOUND\nEXPORTS\n  DirectSoundCreate @1 NONAME\n' > dsound_ord.def
  printf 'int __stdcall DirectSoundCreate(void *guid,void **out,void *outer) { return 0; }\n' > dsound_ord.c
  "$CL6" /nologo /c /Zl /Fodsound_ord.obj dsound_ord.c > /dev/null
  "$VC6/VC98/Bin/LIB.EXE" /nologo /machine:ix86 /def:dsound_ord.def /out:dsound_ord.lib dsound_ord.obj > /dev/null )

# ---- 6. resources: the original's .rsrc (35 WAVE sound effects + version info) copied into a .res -------------------------
python3 -I "$HERE/gen_res.py" "$ROOT/bin/PIU32.EXE" "$WORK/gen/piu32.res"

# ---- 7. link ----------------------------------------------------------------------------------------------------------------
# The port-only modules (io_emu, lockchip_emu; autotest and debug_hooks do not compile with VC6) are not linked: nothing
# in the PIU_ORIGINAL path refers to them. The other game objects are taken in the order of the original (gen_order.py).
cd "$WORK/obj"
GAMEOBJS=$(python3 -I "$HERE/gen_order.py" "$ROOT/tools/functions.tsv" $(ls game/*.obj | grep -v 'game/\(io_emu\|lockchip_emu\|autotest\|debug_hooks\)\.obj'))
MISC=$(ls misc/*.obj 2>/dev/null | grep -v aliases.obj || true)     # link-flavor replacements of modules that did not compile (normally none)
python3 -I "$HERE/gen_alias.py" misc/aliases.obj "$WORK/gen/aliases.txt" game/*.obj data/*.obj $MISC
# every function with an original address becomes an object of its own, linked in original address order (explode.py)
python3 -I "$HERE/explode.py" "$ROOT/tools/functions.tsv" x $GAMEOBJS $MISC
# the C++ initializer table of crt_init.c is one array, which the compiler aligns to 8; the original's 26 entries were
# 26 four-byte aligned contributions (the table starts at 0x0043a004, right after __xc_a): alignment flag set to 4
python3 -I - x/rest/crt_init.obj <<'PY'
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read()); nsec, = struct.unpack_from('<H', d, 2); opt, = struct.unpack_from('<H', d, 16)
for i in range(nsec):
    o = 20 + opt + 40 * i
    if d[o:o + 8] == b'.CRT$XCU':
        fl, = struct.unpack_from('<I', d, o + 36); struct.pack_into('<I', d, o + 36, (fl & ~0x00f00000) | 0x00300000)
open(sys.argv[1], 'wb').write(d)
PY
# zlib and libpng as the two libraries of the original link (libpng.lib has zlib's crc32.c, compiled like libpng)
rm -f zlib.lib libpng.lib
"$VC6/VC98/Bin/LIB.EXE" /nologo /out:zlib.lib zlib\\*.obj > /dev/null
"$VC6/VC98/Bin/LIB.EXE" /nologo /out:libpng.lib png\\*.obj > /dev/null
libfile() { ls "$VC6"/VC98/Lib/* | grep -i "/$1\$" | head -1; }
LIBCLIB=$(libfile libc.lib); STRMLIB=$(libfile strmiids.lib); OLDLIB=$(libfile oldnames.lib)
# layout_data: the game's initialised data at the original addresses (replaces data/link_strings.obj, game_tables.obj and
# lockchip_vectors.obj in the link). The library members are extracted only to be READ (literals shared with the game).
LINKED_CODE="$GAMEOBJS $MISC"
python3 -I "$LD/extract_members.py" "$LD/lib_order.txt" libobj libc="$LIBCLIB" strmiids="$STRMLIB" zlib=zlib.lib libpng=libpng.lib > "$WORK/gen/libobjs.txt"
python3 -I "$LD/gen_data.py" "$ROOT/bin/PIU32.EXE" "$WORK/tree/src/generated/piu32.h" "$ROOT/tools/functions.tsv" layout_data.obj "$WORK/gen/layout_data.report.txt" \
    --data data/link_strings.obj data/game_tables.obj data/lockchip_vectors.obj --code $LINKED_CODE --libs $(cat "$WORK/gen/libobjs.txt")
# lead.obj: the library symbols the game refers to, declared in the original's order of first reference (gen_lead.py).
# --extra: _IID_IMediaSeeking is in the original (.rdata 0x004375f8, strmiids member 305) and no code refers to it.
#   Four imports the original link loaded and discarded (three of USER32 among its first four imports, one of ADVAPI32
#   next to OpenServiceA): only their NUMBER and PLACE are known, from the order of the original's import address table
#   (tools/link/iat_order.py); the four names here are stand-ins and appear nowhere in the EXE.
python3 -I "$HERE/gen_lead.py" "$ROOT/bin/PIU32.EXE" "$LD/lib_order.txt" lead.obj "$WORK/gen/lead.report.txt" --extra _IID_IMediaSeeking \
    ValidateRect=__imp__GetKeyState@4 ValidateRect=__imp__GetAsyncKeyState@4 ValidateRect=__imp__SetCursor@4 +OpenServiceA=__imp__ControlService@12 \
    --objs x/rest/*.obj x/fn/*.obj --libs strmiids="$STRMLIB" zlib=zlib.lib libpng=libpng.lib libc="$LIBCLIB" oldnames="$OLDLIB"
# Order of the command line:
#   lead.obj (declarations only), layout_data.obj (the game's .rdata/.data at the original addresses; its COMDATs win),
#   the modules without their functions (initializer table, statics), the BSS objects, the game functions in address
#   order; then the libraries in the order of the original link (see README.md, "Library order"): the linker pulls their
#   members itself, breadth-first from lead.obj's declarations.
{
  echo "/nologo /subsystem:windows /base:0x400000 /machine:ix86"
  echo "/nodefaultlib /libpath:${WV}\\VC98\\Lib"
  echo "lead.obj"; echo "layout_data.obj"
  for o in $GAMEOBJS; do echo "x\\rest\\$(basename $o)"; done
  for o in $MISC; do echo "x\\rest\\$(basename $o)"; done
  echo 'misc\aliases.obj'
  echo 'data\link_abs.obj'; echo 'data\link_bss.obj'
  echo "..\\gen\\piu32.res"
  cut -f2 x/order.txt | sed 's|^|x\\fn\\|'
  echo "icfpad.obj"
  echo "kernel32.lib user32.lib gdi32.lib advapi32.lib ole32.lib strmiids.lib opengl32.lib glu32.lib zlib.lib libpng.lib winmm.lib ..\\gen\\dsound_ord.lib"
  echo "uuid.lib libc.lib oldnames.lib"
} > link.rsp
rm -f ../PIU32_REBUILT.EXE ../PIU32_REBUILT.reloc.EXE
# two links of the same command line: the EXE (/fixed, no relocations, as the original) and a copy that keeps its
# relocation table (/fixed:no), which exe_compare.py reads to tell address fields from code; the second link is
# /verbose: its log (link_reloc.log) has the order in which the library members were loaded (check_lib_order.py)
{ cat link.rsp; echo "/fixed /map:..\\PIU32_REBUILT.map /out:..\\PIU32_REBUILT.EXE"; } > link1.rsp
{ cat link.rsp; echo "/fixed:no /verbose /out:..\\PIU32_REBUILT.reloc.EXE"; } > link2.rsp
# COMDAT folding: the number of padding symbols for which the linker keeps a_map.obj's strncnt, as the original did
# (gen_icfpad.py). Normally found within a few links.
ICFPAD=""
for n in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24; do
  python3 -I "$HERE/gen_icfpad.py" icfpad.obj $n
  rm -f ../PIU32_REBUILT.EXE; "$LINK6" @link1.rsp > "$WORK/link.log" 2>&1 || true
  if grep -q ' _strncnt .*libc:a_map\.obj' ../PIU32_REBUILT.map 2>/dev/null && ! grep -q ' _strncnt .*libc:a_cmp\.obj' ../PIU32_REBUILT.map; then ICFPAD=$n; break; fi
done
echo "COMDAT folding: ${ICFPAD:-NOT FOUND, the strncnt of a_cmp.obj survives and .text differs from the original; tried 0..24} padding symbols"
"$LINK6" @link2.rsp > "$WORK/link_reloc.log" 2>&1 || true
python3 -I "$HERE/check_lib_order.py" "$WORK/link_reloc.log" "$LD/lib_order.txt"
unres=$(grep -c 'LNK2001' "$WORK/link.log" || true)
echo "link: $unres unresolved externals; other messages:"; grep -v 'LNK2001' "$WORK/link.log" | head -20
echo "replaced/stubbed in this flavor: ${STUBBED:-nothing}"
[ -f "$WORK/PIU32_REBUILT.EXE" ] || { echo "no EXE: see $WORK/link.log"; exit 1; }
ls -l "$WORK/PIU32_REBUILT.EXE" "$WORK/PIU32_REBUILT.map"

# ---- 8. checks against the original ------------------------------------------------------------------------------------------
cd "$WORK"
python3 -I "$HERE/mapsym.py" PIU32_REBUILT.map --tsv PIU32_REBUILT.sym.tsv
python3 -I "$HERE/peimports.py" "$ROOT/bin/PIU32.EXE" > gen/imports_original.txt
python3 -I "$HERE/peimports.py" PIU32_REBUILT.EXE > gen/imports_rebuilt.txt
if diff gen/imports_original.txt gen/imports_rebuilt.txt > gen/imports.diff; then echo "imports: identical to the original ($(wc -l < gen/imports_rebuilt.txt))"; else echo "imports: DIFFER, see $WORK/gen/imports.diff"; fi
python3 -I "$HERE/mapsym.py" PIU32_REBUILT.map --compare-data tree/src/generated/piu32.h | tail -1
python3 -I "$HERE/mapsym.py" PIU32_REBUILT.map --compare "$ROOT/tools/functions.tsv" | tail -1
python3 -I "$HERE/pesections.py" "$ROOT/bin/PIU32.EXE" PIU32_REBUILT.EXE
# the linked game objects are the matching build's: same sources, same command line (tools/match/modmatch.py only reads)
python3 -I "$ROOT/tools/match/modmatch.py" obj/game/*.obj | tail -1

# ---- 9. the whole file against the original -----------------------------------------------------------------------------------
# PIU32_REBUILT.EXE stays as the linker wrote it. exe_compare.py lists every byte of it that differs from bin/PIU32.EXE:
# expected are the Rich header, the time stamp and the 15 bytes the PC-hack patch changed, nothing else.
python3 -I "$HERE/exe_compare.py" "$ROOT/bin/PIU32.EXE" PIU32_REBUILT.EXE > gen/exe_compare.txt || true
sed -n '/^file /,$p' gen/exe_compare.txt
grep -c 'bytes: 0 differ' gen/exe_compare.txt | sed 's/$/ sections without a differing byte outside the patch sites (of 4)/'
# The two things no link reproduces are COPIED from the original (patch_pe_header.py), then the PC-hack patch is applied
# (apply_pchack.py): the result must be bin/PIU32.EXE byte for byte.
cp PIU32_REBUILT.EXE PIU32_REBUILT.hdr.EXE
python3 -I "$HERE/patch_pe_header.py" "$ROOT/bin/PIU32.EXE" PIU32_REBUILT.hdr.EXE
python3 -I "$HERE/apply_pchack.py" PIU32_REBUILT.hdr.EXE PIU32_REBUILT.pchack.EXE --check "$ROOT/bin/PIU32.EXE" || echo "REBUILT + header copy + PC-hack patch is NOT bin/PIU32.EXE: see $WORK/gen/exe_compare.txt"
rm -f PIU32_REBUILT.hdr.EXE
