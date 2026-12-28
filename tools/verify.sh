#!/bin/sh
# One command for the whole byte-level verification (docs/VERIFICATION.md):
#   1. the supplied bin/PIU32.EXE is the expected file (md5)
#   2. every game function with an address in the original compiles, with the original compiler, to the original's bytes
#   3. the objects link, with the original linker and libraries, to an EXE that is bin/PIU32.EXE once the three
#      documented copies (link time stamp, Rich header, 20 PC-hack bytes) are applied
# Needs the compilers of tools/fetch_toolchains.sh. Environment: VC6PP, VC7DIR, MATCH_WORK, LINK_WORK.
cd "$(dirname "$0")/.."
tools/check_inputs.sh --exe-only || exit 1
log=$(mktemp)
echo "== 2. code: compile with VC6 SP5 PP /O2 and compare every function"
tools/match/build.sh > "$log" 2>&1 || { tail -20 "$log"; echo "FAIL: matching build did not run"; exit 1; }
sum=$(grep '^SUMMARY' "$log"); echo "$sum"
ident=$(echo "$sum" | sed -n 's/.*IDENT=\([0-9]*\).*/\1/p'); diff=$(echo "$sum" | sed -n 's/.*DIFF=\([0-9]*\).*/\1/p'); len=$(echo "$sum" | sed -n 's/.*LEN=\([0-9]*\).*/\1/p')
[ "${ident:-0}" -gt 0 ] && [ "$diff" = 0 ] && [ "$len" = 0 ] || { echo "FAIL: some function differs"; exit 1; }
echo "== 3. link: original linker and libraries, then compare the whole file"
tools/link/build.sh > "$log" 2>&1 || { tail -20 "$log"; echo "FAIL: link build did not run"; exit 1; }
tail -3 "$log"
rep="${LINK_WORK:-/mnt/c/msvc-link}/gen/layout_data.report.txt"
echo "== 3b. data: every constant and table byte must come from this source, none from the original"
for k in FALLBACK PROBLEMS WRONG; do
  n=$(sed -n "s/^## $k.*(\([0-9]*\))\$/\1/p" "$rep" | head -1)
  echo "$k: ${n:-?}"
  [ "$n" = 0 ] || { grep -A6 "^## $k" "$rep" | head -12; echo "FAIL: $k is not 0 in $rep"; exit 1; }
done
tail -1 "$log" | grep -q IDENTICAL || { echo "FAIL: rebuilt file is not bin/PIU32.EXE"; exit 1; }
echo "PASS: $ident functions identical, rebuilt EXE identical to bin/PIU32.EXE"
