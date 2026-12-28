#!/bin/sh
# Run an autotest script (src/game/autotest.c) against build/piu32.exe under Wine.
#   tools/run_test.sh SCRIPT [seconds]     (default: the script's own
#   'timeout' in frames at 60 fps, plus 120 s for startup; 120 without one)
# Prints the driver's log lines and the result; exits 0 on PASS, 1 on FAIL,
# 2 when the game did not finish the script in time. Each run starts with a
# blank eeprom.bin (factory defaults, free play) unless PIU_KEEP_EEPROM is set.
# /data and /dev are build/run (the exe's folder); /save is pointed there too
# (PIU_SAVE), so eeprom.bin, autotest.result and the captures stay in build/run.
# PIU_EXE=<file> tests another build of the game in the same folder.
set -e
cd "$(dirname "$0")/.."

# Stop any game still running (it may hold the audio device) and its virtual
# desktop, and wait until both are gone.
stop_game() {
  pkill -f 'build\\run\\piu32.exe' || true
  n=0
  while pgrep -f 'build\\run\\piu32.exe' > /dev/null && [ $n -lt 10 ]; do sleep 1; n=$((n + 1)); done
  pkill -9 -f 'build\\run\\piu32.exe' || true
  while pgrep -f 'build\\run\\piu32.exe' > /dev/null; do sleep 1; done
  # the virtual desktop (explorer /desktop=piu) must be gone too: a new game
  # attaching to a desktop that is shutting down can block in SwapBuffers
  n=0
  while pgrep -f '^C:.windows.system32.explorer.exe /desktop=piu' > /dev/null && [ $n -lt 10 ]; do sleep 1; n=$((n + 1)); done
  pkill -f '^C:.windows.system32.explorer.exe /desktop=piu' || true
  while pgrep -f '^C:.windows.system32.explorer.exe /desktop=piu' > /dev/null; do sleep 1; done
}
stop_game
script=$(realpath "$1")
frames=$(awk '$1 == "timeout" { print $2; exit }' "$script")
secs=${2:-$(( ${frames:-0} / 60 + 120 ))}
mkdir -p build/run/cap
for f in assets/PIU/*; do
  b=$(basename "$f"); [ "$b" = PIU32.EXE ] && continue
  ln -sfn "../../assets/PIU/$b" "build/run/$b"
done
cp "${PIU_EXE:-build/piu32.exe}" build/run/piu32.exe
cd build/run
rm -f autotest.result piu.log
# start from a blank EEPROM (factory defaults: free play) unless asked not to
[ -n "$PIU_KEEP_EEPROM" ] || rm -f eeprom.bin
exe=$(winepath -w "$PWD/piu32.exe" 2>/dev/null)
launch() {
  PIU_LOG=piu.log PIU_SCRIPT=$(winepath -w "$script" 2>/dev/null) WINEDEBUG=${WINEDEBUG:--all} \
    PIU_SAVE=$(winepath -w "$PWD" 2>/dev/null) \
    __GL_SYNC_TO_VBLANK=${PIU_VSYNC:-0} vblank_mode=${PIU_VSYNC:-0} \
    wine explorer /desktop=piu,640x480 "$exe" > wine.log 2>&1 &
}
# Vsync is off unless PIU_VSYNC=1 (__GL_SYNC_TO_VBLANK for NVIDIA, vblank_mode
# for Mesa): an
# unfocused or covered window stops getting frame callbacks under Wayland, so a
# vsynced SwapBuffers blocks and the game stalls; the game paces itself with
# its 240 Hz timer anyway.
# Under Wine (NVIDIA, XWayland) the very first SwapBuffers occasionally never
# returns. That is before any game code runs a frame, so it is retried once,
# and only in that case: the driver logs "AUTOTEST started" after frame 1.
attempt=1
launch
i=0
while [ $i -lt "$secs" ] && [ ! -s autotest.result ]; do
  sleep 1; i=$((i + 1))
  if [ $i -eq 60 ] && [ $attempt -eq 1 ] && ! grep -q 'AUTOTEST started' piu.log 2>/dev/null; then
    echo "first frame never presented (driver hang at startup); retrying once"
    cd ../..; stop_game; cd build/run
    rm -f autotest.result piu.log
    [ -n "$PIU_KEEP_EEPROM" ] || rm -f eeprom.bin
    attempt=2; i=0
    launch
  fi
done
sleep 1
stop_game
grep -a 'AUTOTEST\|CRASH' piu.log 2>/dev/null || true
if [ ! -s autotest.result ]; then echo "NO RESULT after ${secs}s"; exit 2; fi
cat autotest.result
grep -q '^PASS' autotest.result
