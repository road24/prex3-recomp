#!/bin/sh
# Run build/piu32.exe under Wine in a virtual desktop for a few seconds.
#   tools/run_wine.sh [seconds]   (default 30)
# Runs in build/run (game data symlinked from assets/PIU), writes the game's
# log to build/run/piu.log (PIU_LOG) and a screenshot every 120 frames to
# build/run/cap (PIU_AUTOCAPTURE). Kills the game when time is up.
set -e
cd "$(dirname "$0")/.."
secs=${1:-30}
mkdir -p build/run/cap
for f in assets/PIU/*; do
  b=$(basename "$f"); [ "$b" = PIU32.EXE ] && continue
  ln -sfn "../../assets/PIU/$b" "build/run/$b"
done
cp build/piu32.exe build/run/
cd build/run
exe=$(winepath -w "$PWD/piu32.exe" 2>/dev/null)
__GL_SYNC_TO_VBLANK=0 vblank_mode=0 PIU_LOG=piu.log PIU_AUTOCAPTURE=${PIU_AUTOCAPTURE:-120} WINEDEBUG=${WINEDEBUG:--all} \
  timeout -k 10 "$secs" wine explorer /desktop=piu,640x480 "$exe" > wine.log 2>&1 || true
pkill -f 'build\\run\\piu32.exe' || true
