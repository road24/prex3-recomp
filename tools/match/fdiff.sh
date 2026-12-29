#!/bin/bash
# tools/match/fdiff.sh MODULE FUNCTION [OUTNAME] : side by side disassembly (ours | original) of one function
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
W=${MATCH_WORK:-$ROOT/build/match}; O=${3:-cur}
A=$(awk -v f="$2" '$1!="SUMMARY" && $2==f{print $3}' "$W/out/$O/result.txt" | head -1)
[ -n "$A" ] || { echo "no address for $2 (see $W/out/$O/result.txt)"; exit 1; }
NXT=$(awk -v a=$(printf '%d' $A) '{x=strtonum("0x"$1); if(x>a && (m==0||x<m))m=x} END{printf "0x%x",m}' "$ROOT/tools/functions.tsv")
objdump -dr -M intel "$W/out/$O/$1.obj" | awk -v f="<_$2>:" '$2==f{p=1;next} /^[0-9a-f]+ </{if($2!~/^<\$/)p=0} p' | grep -v '^$' | cut -f2- | sed 's/\s\+/ /g' > /tmp/fdiff_a.txt
objdump -d -M intel --start-address=$A --stop-address=$NXT "$ROOT/bin/PIU32.EXE" | tail -n +8 | cut -f3 | sed 's/\s\+/ /g' > /tmp/fdiff_b.txt
echo "ours (obj, relocations shown as separate lines)                      | original @ $A"
diff -y -W 160 /tmp/fdiff_a.txt /tmp/fdiff_b.txt | head -${LINES_MAX:-80}
