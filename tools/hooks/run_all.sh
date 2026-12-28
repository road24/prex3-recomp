#!/bin/bash
# tools/hooks/run_all.sh [--rebuilt] [RUN_DIR]
# Run every tests/*.piu under the hook DLL and print one result line each.
#   (default)   the original bin/PIU32.EXE with symbols/original.sym. NOTE: that EXE is the PC-hack build (free play), so the
#               scenarios that expect credits fail on it (credit_count is 99); every other result is comparable.
#   --rebuilt   the relinked EXE: tools/link/build.sh, then tools/link/patch_nolock.py (lock self-test skipped), and a symbol
#               file made from its map with tools/hooks/mksym.py. All 17 scenarios pass on it.
#   PIU_NULLPACK=1 (with --rebuilt and LINK_WORK of a LINK_DEFS=/DPIU_NULLPACK link): the EXE is free play, as the patched
#               bin/PIU32.EXE; tests/freeplay/<name>.piu replaces tests/<name>.piu where it exists (8 scenarios).
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
work=${LINK_WORK:-/mnt/c/msvc-link}
if [ "$1" = --rebuilt ]; then
  shift
  [ -f "$work/PIU32_REBUILT.EXE" ] || "$root/tools/link/build.sh" >/dev/null
  if [ -n "$PIU_NULLPACK" ]; then   # the EXE was linked with LINK_DEFS=/DPIU_NULLPACK: no lock self-test patch needed
    cp "$work/PIU32_REBUILT.EXE" "$work/PIU32_REBUILT_NOLOCK.EXE"
  else
    python3 -I "$root/tools/link/patch_nolock.py" "$work/PIU32_REBUILT.EXE" "$work/PIU32_REBUILT.map" "$work/PIU32_REBUILT_NOLOCK.EXE" >/dev/null
  fi
  python3 -I "$here/mksym.py" "$here/symbols/original.sym" "$work/PIU32_REBUILT.map" "$work/rebuilt.sym" >/dev/null
  export PIU_EXE="$work/PIU32_REBUILT_NOLOCK.EXE" PIU_SYMBOLS="$work/rebuilt.sym"
fi
[ -n "$1" ] && export PIU_RUN_DIR=$1
for s in "$root"/tests/*.piu; do
  # free play (PIU_NULLPACK): the scenarios that count credits or wait for the no-credit attract scenes have a variant
  [ -n "$PIU_NULLPACK" ] && [ -f "$root/tests/freeplay/$(basename "$s")" ] && s="$root/tests/freeplay/$(basename "$s")"
  r=$("$here/run_hooked.sh" "$s" 2>&1 | grep -E 'AUTOTEST (PASS|FAIL)|^(PASS|FAIL)' | tail -1 | cut -c1-160)
  case "$s" in */freeplay/*) n="freeplay/$(basename "$s")";; *) n=$(basename "$s");; esac
  echo "$n | ${r:-NO RESULT}"
done
