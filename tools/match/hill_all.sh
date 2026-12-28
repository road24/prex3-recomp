#!/bin/bash
# tools/match/hill_all.sh [MAXSCORE] : run hill.py (rewrite search) over every function that does not match yet.
# Needs a current `build.sh` run (uses out/cur/result.txt). Skips the C++/thiscall modules and unaddressed functions.
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
W=${MATCH_WORK:-/mnt/c/msvc-match}
awk '$4!="IDENT" && $4!="NOADDR" {sub(/\.obj$/,"",$1); print $1, $2}' "$W/out/cur/result.txt" | grep -v '^SUMMARY' |
while read m f; do
  case " han media_player vsl_model sgl_material anim_texture music log vsl_material vsl_scene system " in *" $m "*) continue;; esac
  [ -f "$ROOT/src/game/$m.c" ] || continue
  echo "== $m $f"; python3 "$HERE/hill.py" "src/game/$m.c" "$f" --nosync --rounds=${ROUNDS:-8} --pairs=${PAIRS:-8} </dev/null 2>&1 | grep -E 'start|keep|final|not found'
done
