#!/bin/sh
# Run an autotest script (src/game/autotest.c) against the native Linux build
# (build/linux/piu32, make linux). Same contract as tools/run_test.sh:
#   tools/run_test_native.sh SCRIPT [seconds]
# prints the driver's log lines and the result; exits 0 on PASS, 1 on FAIL,
# 2 when the game did not finish the script in time. The time limit defaults
# to the script's own 'timeout' (frames at 60 fps) plus 120 s. Each run starts
# with a blank eeprom.bin unless PIU_KEEP_EEPROM is set. The game runs in a
# 640x480 window (PIU_WINDOW_MODE=1), vsync off unless PIU_VSYNC=1.
set -e
cd "$(dirname "$0")/.."

stop_game() {
  pkill -x piu32 || true
  n=0
  while pgrep -x piu32 > /dev/null && [ $n -lt 10 ]; do sleep 1; n=$((n + 1)); done
  pkill -9 -x piu32 || true
}
stop_game
script=$(realpath "$1")
frames=$(awk '$1 == "timeout" { print $2; exit }' "$script")
secs=${2:-$(( ${frames:-0} / 60 + 120 ))}
run=build/linux/run
mkdir -p "$run/cap"
for f in assets/PIU/*; do
  b=$(basename "$f"); [ "$b" = PIU32.EXE ] && continue
  ln -sfn "$PWD/$f" "$run/$b"
done
cp "${PIU_EXE:-build/linux/piu32}" "$run/piu32"
cd "$run"
rm -f autotest.result piu.log
[ -n "$PIU_KEEP_EEPROM" ] || rm -f eeprom.bin
PIU_LOG=piu.log PIU_SCRIPT="$script" PIU_WINDOW_MODE=${PIU_WINDOW_MODE:-1} PIU_SAVE="$PWD" \
  __GL_SYNC_TO_VBLANK=${PIU_VSYNC:-0} vblank_mode=${PIU_VSYNC:-0} \
  ./piu32 > game.log 2>&1 &
pid=$!
i=0
while [ $i -lt "$secs" ] && [ ! -s autotest.result ]; do
  sleep 1; i=$((i + 1))
  if ! kill -0 $pid 2>/dev/null; then
    [ -s autotest.result ] || echo "game exited without a result (crash?), see build/linux/run/game.log"
    break
  fi
done
sleep 1
stop_game
grep -a 'AUTOTEST\|CRASH' piu.log 2>/dev/null || true
if [ ! -s autotest.result ]; then echo "NO RESULT after ${secs}s"; exit 2; fi
cat autotest.result
grep -q '^PASS' autotest.result
