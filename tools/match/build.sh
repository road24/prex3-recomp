#!/bin/bash
# tools/match/build.sh [-f "CFLAGS"] [-o OUTNAME] [module ...]
# Compile src/game modules with the ORIGINAL compiler (VC6 SP5 Processor Pack: c2 12.00.9044) and compare every
# function with PIU32.EXE (relocation sites masked). See tools/match/README.md for the toolchain setup.
# The compiler is a Windows exe and cannot see /tmp, so the tree is copied to $MATCH_WORK (default /mnt/c/msvc-match)
# with VC6 compatibility edits applied to the COPY only (long long -> __int64, static asserts as typedefs).
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=${MATCH_ROOT:-$(cd "$HERE/../.." && pwd)}
VC6=${VC6PP:-/mnt/c/msvc600pp-test}; WORK=${MATCH_WORK:-/mnt/c/msvc-match}
FLAGS="/O2"; OUT=cur
while getopts f:o: o; do case $o in f) FLAGS=$OPTARG;; o) OUT=$OPTARG;; esac; done; shift $((OPTIND-1))
[ -x "$VC6/VC98/Bin/CL.EXE" ] || { echo "VC6 SP5 PP not found at $VC6 (see tools/match/README.md)"; exit 2; }
WW=$(wslpath -w "$WORK"); WV=$(wslpath -w "$VC6")
mkdir -p "$WORK/tree" "$WORK/out/$OUT"; [ $# -eq 0 ] && rm -f "$WORK/out/$OUT"/*.obj || for m in "$@"; do rm -f "$WORK/out/$OUT/$m.obj"; done
rsync -a --delete --exclude '*.o' "$ROOT/src/" "$WORK/tree/src/"
rsync -a "$ROOT/third_party/libpng-1.2.5" "$ROOT/third_party/zlib-1.1.4" "$WORK/tree/third_party/" 2>/dev/null || { mkdir -p "$WORK/tree/third_party"; rsync -a "$ROOT/third_party/libpng-1.2.5" "$ROOT/third_party/zlib-1.1.4" "$WORK/tree/third_party/"; }
rsync -a "$HERE/shim/" "$WORK/shim/"
# compatibility edits on the copy only
grep -rl 'long long' "$WORK/tree/src" | xargs -r sed -i 's/unsigned long long/unsigned __int64/g; s/long long/__int64/g'
# the port keeps globals in one pinned block (g_piu_bss + offset), which lets the compiler fold relative addresses between globals;
# the original linked separate globals. In the COPY, declare each as its own extern variable.
sed -i -E 's/^#define ([A-Za-z_0-9]+) \(\*\(piu_t_([A-Za-z_0-9]+) \*\)\(g_piu_bss \+ PIU_BSS_[A-Za-z_0-9]+\)\)(.*)$/extern piu_t_\2 \1;\3/' "$WORK/tree/src/generated/piu32.h"
# Modules written as C++ (src/game/*.cpp: the classes with `this` in ecx) are compiled with /TP; the rest as C.
# The port's own C++ redefinitions of _Static_assert/_Alignof (for g++) are removed in the copy: the shim has its own.
sed -i '/^#define _Static_assert static_assert$/d; /^#define _Alignof alignof$/d' "$WORK/tree/src/generated/piu32.h"
# The original functions have C++ linkage; the port declares them extern "C" so the C modules can call them. VC6 does not make exception frames
# for extern "C" functions (create_media_player's `new` needs one), so the copy drops the linkage block of piu32.h.
python3 - "$WORK/tree/src/generated/piu32.h" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
s = s.replace('#ifdef __cplusplus\nextern "C" {\n#endif\n', '', 1)
i = s.rindex('#ifdef __cplusplus\n}\n#endif\n'); s = s[:i] + s[i + len('#ifdef __cplusplus\n}\n#endif\n'):]
open(p, 'w').write(s)
PY
chmod +x "$VC6"/VC98/Bin/*.EXE "$VC6"/VC98/Bin/*.DLL 2>/dev/null || true
cd "$WORK/tree"
if [ $# -gt 0 ]; then files=$(for m in "$@"; do ls src/game/$m.c src/game/$m.cpp 2>/dev/null || true; done); else files=$(ls src/game/*.c src/game/*.cpp | grep -v port_new_delete); fi
# compile the modules in parallel (MATCH_JOBS, default: all cores); the compiler is a single-file Windows exe
JOBS=${MATCH_JOBS:-$(nproc)}
export VC6 WW WV FLAGS OUT WORK MATCH_VERBOSE MATCH_ALLCXX MATCH_CXXFLAGS
compile_one() {
  f=$1; b=$(basename $f .c); b=$(basename $b .cpp)
  TP=""; case "$f" in *.cpp) TP="${MATCH_CXXFLAGS:-/TP /GX}";; *) [ -n "$MATCH_ALLCXX" ] && TP="${MATCH_CXXFLAGS:-/TP /GX}";; esac
  log=$("$VC6/VC98/Bin/CL.EXE" /nologo /c $FLAGS $TP /MT /w /DPIU_ORIGINAL $MATCH_DEFS /D_CTYPE_DISABLE_MACROS /I "${WW}\\shim" /I "${WW}\\tree\\src\\generated" /I "${WW}\\tree\\src\\game" /I "${WW}\\tree\\src\\platform" \
    /I "${WW}\\tree\\third_party\\libpng-1.2.5" /I "${WW}\\tree\\third_party\\zlib-1.1.4" /I "${WV}\\VC98\\Include" \
    /Fo"${WW}\\out\\$OUT\\\\" $f 2>&1 | grep -v '^[a-z_0-9]*\.cp*$' || true)
  if [ ! -f "$WORK/out/$OUT/$b.obj" ] && [ -n "$MATCH_VERBOSE" ]; then echo "$log" | head -3; fi
}
export -f compile_one
echo $files | tr ' ' '\n' | xargs -P "$JOBS" -I{} bash -c 'compile_one {}'
ok=0; bad=""
for f in $files; do b=$(basename $f .c); b=$(basename $b .cpp); if [ -f "$WORK/out/$OUT/$b.obj" ]; then ok=$((ok+1)); else bad="$bad $b"; fi; done
echo "compiled=$ok failed:$bad"
python3 -I "$HERE/modmatch.py" "$WORK"/out/$OUT/*.obj > "$WORK/out/$OUT/result.txt"
tail -1 "$WORK/out/$OUT/result.txt"
