#!/bin/bash
# tools/link/loader_check.sh [SECONDS]
# Loader sanity for $LINK_WORK/PIU32_REBUILT.EXE: start it in an empty directory (no game data, no GIVEIO.SYS, no hook
# DLL), wait, report whether it is still running and its window title, then stop that one process (by its id).
# Expected without the hook layer: it stays up showing WinMain's message box, title "PUMP IT UP"
# ("Illegal use or copy of this game": \\.\giveio cannot be opened). A loader or CRT failure exits at once instead.
WORK=${LINK_WORK:-$(cd "$(dirname "$0")/../.." && pwd)/build/link}; SECS=${1:-5}
mkdir -p "$WORK/run" && cp "$WORK/PIU32_REBUILT.EXE" "$WORK/run/" || exit 1
WR=$(wslpath -w "$WORK/run")
cd "$WORK/run" && timeout $((SECS + 60)) powershell.exe -NoProfile -Command "\$p = Start-Process -FilePath '$WR\\PIU32_REBUILT.EXE' -WorkingDirectory '$WR' -PassThru; Start-Sleep -Seconds $SECS; \$p.Refresh(); if (\$p.HasExited) { 'exited, code ' + \$p.ExitCode } else { 'running, pid ' + \$p.Id + ', window title [' + \$p.MainWindowTitle + ']'; Stop-Process -Id \$p.Id -Force; 'stopped' }" 2>&1 | tr -d '\r'
