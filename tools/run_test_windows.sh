#!/bin/bash
# Run one scenario against the Windows build of the PORT (build/piu32.exe) on the Windows host, from WSL2: no Wine.
#   tools/run_test_windows.sh tests/boot_to_start.piu [seconds]
# Exit 0 on PASS, 1 on FAIL, 2 when the script did not finish in time (the same convention as run_test.sh).
# Needs: make (build/piu32.exe), assets/PIU (docs/BRING-YOUR-OWN.md). PIU_RUN_DIR (default /mnt/c/piu-port-run) is the work folder.
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/.." && pwd)
run=${PIU_RUN_DIR:-/mnt/c/piu-port-run}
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
win=$(wslpath -w "$run")
pid=$(powershell.exe -NoProfile -Command \
  "\$env:PIU_SCRIPT='$win\\script.piu'; \$env:PIU_LOG='$win\\piu.log'; \$env:PIU_SAVE='$win'; (Start-Process -FilePath '$win\\piu32.exe' -WorkingDirectory '$win' -PassThru).Id" | tr -d '\r')
echo "started piu32.exe, process id $pid, up to $secs s"
i=0
while [ $i -lt "$secs" ] && [ ! -s "$run/autotest.result" ]; do sleep 2; i=$((i + 2)); done
powershell.exe -NoProfile -Command "Stop-Process -Id $pid -Force -ErrorAction SilentlyContinue" > /dev/null 2>&1
sleep 1
grep -a 'AUTOTEST\|CRASH' "$run/piu.log" 2>/dev/null | tail -3
if [ ! -s "$run/autotest.result" ]; then echo "NO RESULT after ${secs}s"; exit 2; fi
cat "$run/autotest.result"
grep -q '^PASS' "$run/autotest.result"
