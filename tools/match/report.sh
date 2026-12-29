#!/bin/bash
# tools/match/report.sh [OUTNAME]  : per-module IDENT/total from the last build.sh run
R=${MATCH_WORK:-$(cd "$(dirname "$0")/../.." && pwd)/build/match}/out/${1:-cur}/result.txt
awk '$1!="SUMMARY"{t[$1]++; if($4=="IDENT")i[$1]++; else if($4=="NOADDR"||$3=="NOADDR")n[$1]++} END{for(k in t) printf "%-22s %3d/%-3d\n",k,i[k]+0,t[k]}' "$R" | sort -t/ -k2 -n | sed 's/\.obj//'
tail -1 "$R"
