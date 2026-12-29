#!/bin/bash
# Run one scenario against the Windows build of the PORT (build/piu32.exe) on the Windows host, from WSL2: no Wine.
#   tools/run_test_windows.sh tests/boot_to_start.piu [seconds]
# Exit 0 on PASS, 1 on FAIL, 2 when the script did not finish in time (the same convention as run_test.sh).
# Needs: make (build/piu32.exe), assets/PIU (docs/BRING-YOUR-OWN.md). PIU_RUN_DIR (default build/run/windows-host) is the work folder.
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/.." && pwd)
run=${PIU_RUN_DIR:-$root/build/run/windows-host}
script=$(realpath "$1")
frames=$(awk '$1 == "timeout" { print $2; exit }' "$script")
secs=${2:-$(( ${frames:-0} / 60 + 120 ))}
mkdir -p "$run/cap"
for d in AUDIO BGA STEP TITLE Stage.cfg; do
  [ -e "$run/$d" ] || cp -r "$root/assets/PIU/$d" "$run/$d"
done
cp "${PIU_EXE:-$root/build/piu32.exe}" "$run/piu32.exe"
cp "$script" "$run/script.piu"
rm -f "$run/autotest.result" "$run/piu.log"
[ -n "$PIU_KEEP_EEPROM" ] || rm -f "$run/eeprom.bin"
# WSL starts the .exe itself; WSLENV with /p hands it these variables as Windows paths (\\wsl.localhost\...)
export PIU_SCRIPT="$run/script.piu" PIU_LOG="$run/piu.log" PIU_SAVE="$run"
export WSLENV="PIU_SCRIPT/p:PIU_LOG/p:PIU_SAVE/p${WSLENV:+:$WSLENV}"
cd "$run"
./piu32.exe > /dev/null 2>&1 &
pid=$!
echo "started piu32.exe, up to $secs s"
i=0
while [ $i -lt "$secs" ] && [ ! -s "$run/autotest.result" ]; do sleep 2; i=$((i + 2)); done
kill $pid 2> /dev/null   # ends the Windows process too
sleep 1
grep -a 'AUTOTEST\|CRASH' "$run/piu.log" 2>/dev/null | tail -3
if [ ! -s "$run/autotest.result" ]; then echo "NO RESULT after ${secs}s"; exit 2; fi
cat "$run/autotest.result"
grep -q '^PASS' "$run/autotest.result"
