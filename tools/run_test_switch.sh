#!/bin/sh
# Run an autotest script (src/game/autotest.c) against the Nintendo Switch
# build (build/switch/piu32.nro, make switch) in the Ryujinx emulator
# (Ryubing, headless). Same contract as tools/run_test_native.sh:
#   tools/run_test_switch.sh SCRIPT [seconds]
# prints the driver's log lines and the result; exits 0 on PASS, 1 on FAIL,
# 2 when the game did not finish the script in time. The time limit defaults
# to the script's own 'timeout' (frames at 60 fps) plus 120 s. Each run starts
# with a blank eeprom.bin unless PIU_KEEP_EEPROM is set.
#
# The emulator keeps its own data folder in build/switch/emu (--root-data-dir);
# its SD card folder sdcard/switch/prex3 is the game's /data, /dev and /save
# (src/platform/switch/plat_fs_switch.c). The script goes to /dev/tests and is
# named by PIU_SCRIPT in /dev/.env (multiplatform-support.md section 9).
# RYUJINX names the emulator command (default: ryubing-emulator, the snap).
set -e
cd "$(dirname "$0")/.."

emu=${RYUJINX:-ryubing-emulator}
stop_emu() {
  pkill -x Ryujinx || true
  n=0
  while pgrep -x Ryujinx > /dev/null && [ $n -lt 10 ]; do sleep 1; n=$((n + 1)); done
  pkill -9 -x Ryujinx || true
}
stop_emu
script=$(realpath "$1")
name=$(basename "$script")
frames=$(awk '$1 == "timeout" { print $2; exit }' "$script")
secs=${2:-$(( ${frames:-0} / 60 + 120 ))}
root=$PWD/build/switch/emu
sd=$root/sdcard/switch/prex3
mkdir -p "$sd/tests" "$sd/cap"
for f in assets/PIU/*; do
  b=$(basename "$f"); [ "$b" = PIU32.EXE ] && continue
  ln -sfn "$PWD/$f" "$sd/$b"
done
cp "$script" "$sd/tests/$name"
printf 'PIU_SCRIPT=/dev/tests/%s\nPIU_LOG=/dev/piu.log\n' "$name" > "$sd/.env"
rm -f "$sd/autotest.result" "$sd/piu.log"
[ -n "$PIU_KEEP_EEPROM" ] || rm -f "$sd/eeprom.bin"
"$emu" --no-gui --root-data-dir "$root" --disable-docked-mode --skip-user-profiles-manager \
  --ignore-controller-applet --audio-volume 0 "${PIU_NRO:-build/switch/piu32.nro}" > "$root/emu.log" 2>&1 &
pid=$!
i=0
while [ $i -lt "$secs" ] && [ ! -s "$sd/autotest.result" ]; do
  sleep 1; i=$((i + 1))
  if ! kill -0 $pid 2>/dev/null || grep -q 'ServiceAm Exit' "$root/emu.log"; then
    [ -s "$sd/autotest.result" ] || echo "game exited without a result (crash?), see build/switch/emu/emu.log"
    break
  fi
done
sleep 1
stop_emu
grep -a 'AUTOTEST\|CRASH' "$sd/piu.log" 2>/dev/null || true
if [ ! -s "$sd/autotest.result" ]; then
  grep -a '|E|' "$root/emu.log" | tail -20 || true
  echo "NO RESULT after ${secs}s"; exit 2
fi
cat "$sd/autotest.result"
grep -q '^PASS' "$sd/autotest.result"
