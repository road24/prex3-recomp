#!/bin/sh
# Check the files you must bring yourself (docs/BRING-YOUR-OWN.md).
#   tools/check_inputs.sh            bin/PIU32.EXE, and assets/PIU when it exists
#   tools/check_inputs.sh --exe-only only the EXE
# Exit 0 when everything that was checked matches, 1 otherwise.
cd "$(dirname "$0")/.."
EXE_MD5=d3a7a2c4373152caa6d496fe12d38cde
fail=0
if [ ! -f bin/PIU32.EXE ]; then
  echo "MISSING bin/PIU32.EXE (see docs/BRING-YOUR-OWN.md)"; exit 1
fi
got=$(md5sum bin/PIU32.EXE | cut -d' ' -f1)
if [ "$got" = "$EXE_MD5" ]; then echo "OK      bin/PIU32.EXE  md5 $got"
else echo "WRONG   bin/PIU32.EXE  md5 $got, expected $EXE_MD5"; fail=1; fi
if [ "$1" != "--exe-only" ] && [ -d assets/PIU ]; then
  # docs/data-checksums.md5 lists the paths as ./PIU/<file>
  if (cd assets && md5sum -c --quiet ../docs/data-checksums.md5 2>&1 | tail -5 | grep -q .); then
    echo "WRONG   assets/PIU: files missing or different (run: cd assets && md5sum -c ../docs/data-checksums.md5)"; fail=1
  else echo "OK      assets/PIU  (390 files match docs/data-checksums.md5)"; fi
elif [ "$1" != "--exe-only" ]; then
  echo "NOTE    assets/PIU not present: needed only to run the game and the scenarios, not for tools/verify.sh"
fi
exit $fail
