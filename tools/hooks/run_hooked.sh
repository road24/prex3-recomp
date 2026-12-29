#!/bin/sh
# Run PIU32.EXE with the hook DLL on the Windows host, from WSL.
#   tools/hooks/run_hooked.sh [SCRIPT.piu] [seconds]
# Without a script the game just runs for the given time (default 30 s) and is then
# stopped. With one, the run ends when the script does ("quit"), or after the timeout:
# the script's own 'timeout' in frames at 60 fps plus 60 s, unless seconds is given.
# Exit code: 0 PASS (or a plain run that was still alive at the end), 1 FAIL,
# 2 the game did not finish the script in time, 3 the game died.
#
#   PIU_EXE=<file>       the EXE to run (default bin/PIU32.EXE, the original)
#   PIU_RUN_DIR=<dir>    run folder (default build/run/hooks); the EXE,
#                        dsound.dll and the game data (assets/PIU) are copied there
#   PIU_SYMBOLS=<file>   symbol file (default symbols/original.sym; "none" for no file,
#                        which is what a relinked EXE needs until it has its own)
#   PIU_KEEP_EEPROM=1    keep eeprom.bin from the last run (default: blank part)
#   PIU_FULLSCREEN=1     do not force a 640x480 window
#   PIU_FOCUS=1          let the game take the keyboard focus (needed to play by hand)
#   PIU_AUTOCAPTURE=N    screenshot every N frames
# Only the process started here is stopped, by its process id.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
run=${PIU_RUN_DIR:-$(cd "$here/../.." && pwd)/build/run/hooks}
exe=${PIU_EXE:-$root/bin/PIU32.EXE}
symbols=${PIU_SYMBOLS:-$here/symbols/original.sym}
script=$1
secs=$2

make -s -C "$here"
mkdir -p "$run/cap"
for d in AUDIO BGA STEP TITLE Stage.cfg; do
  [ -e "$run/$d" ] || cp -r "$root/assets/PIU/$d" "$run/$d"
done
cp "$exe" "$run/PIU32.EXE"
cp "$root/build/hooks/dsound.dll" "$run/dsound.dll"
rm -f "$run/autotest.result" "$run/piuhook.log" "$run/script.piu" "$run/symbols.sym"
[ -n "$PIU_KEEP_EEPROM" ] || rm -f "$run/eeprom.bin"
win=$(wslpath -w "$run")
{
  echo "PIU_HOOK_LOG=$win\\piuhook.log"
  [ -n "$PIU_FULLSCREEN" ] || echo "PIU_WINDOWED=1"
  [ -n "$PIU_FOCUS" ] || echo "PIU_NO_FOCUS=1"
  [ -z "$PIU_AUTOCAPTURE" ] || echo "PIU_AUTOCAPTURE=$PIU_AUTOCAPTURE"
  if [ "$symbols" != none ]; then
    cp "$symbols" "$run/symbols.sym"
    echo "PIU_SYMBOLS=$win\\symbols.sym"
  fi
  if [ -n "$script" ]; then
    cp "$script" "$run/script.piu"
    echo "PIU_SCRIPT=$win\\script.piu"
  fi
} > "$run/piuhook.cfg"
if [ -z "$secs" ]; then
  secs=30
  if [ -n "$script" ]; then
    frames=$(awk '$1 == "timeout" { print $2; exit }' "$script")
    secs=$(( ${frames:-0} / 60 + 60 ))
  fi
fi

cd "$run"
pid=$(powershell.exe -NoProfile -Command \
  "(Start-Process -FilePath '$win\\PIU32.EXE' -WorkingDirectory '$win' -PassThru).Id" | tr -d '\r')
echo "started PIU32.EXE, process id $pid, up to $secs s"
alive() {
  powershell.exe -NoProfile -Command \
    "if (Get-Process -Id $pid -ErrorAction SilentlyContinue | Where-Object { \$_.ProcessName -eq 'PIU32' }) { 'yes' }" |
    grep -q yes
}
n=0
state=running
while [ $n -lt "$secs" ]; do
  sleep 2
  n=$((n + 2))
  if [ -f autotest.result ]; then state=finished; break; fi
  if ! alive; then state=died; break; fi
done
if [ $state = running ]; then
  powershell.exe -NoProfile -Command "Stop-Process -Id $pid -Force" || true
  echo "stopped process $pid after $n s"
fi
grep -E "AUTOTEST|scene|MessageBoxA|cannot open|giveio|first|capture" piuhook.log || true
tail -n 1 piuhook.log
if [ -f autotest.result ]; then
  cat autotest.result
  grep -q '^PASS' autotest.result && exit 0
  exit 1
fi
[ -n "$script" ] && { echo "the script did not finish"; exit 2; }
[ $state = died ] && { echo "the game ended by itself"; exit 3; }
exit 0
