#!/bin/sh
# Download the two Microsoft compilers the verification needs, from the archives pinned by
# github.com/maci0/recompile-toolchains (msvc/6.0-sp5-pp-win32 and msvc/7.0-rtm-win32 Dockerfiles), and check their SHA-256.
#   tools/fetch_toolchains.sh           download what is missing
#   tools/fetch_toolchains.sh --check   only report the compiler versions found
# They are installed on the Windows drive (the compilers are Windows programs started from WSL2 and cannot see /tmp):
#   VC6PP  (default /mnt/c/msvc600pp-test)  VC6 SP5 + Processor Pack, c2.dll 13.00.9044, link 6.00.8447   game code, libpng
#   VC7DIR (default /mnt/c/msvc700-test)    VC7.0 RTM, cl 13.00.9466                                      zlib
set -e
VC6=${VC6PP:-/mnt/c/msvc600pp-test}; VC7=${VC7DIR:-/mnt/c/msvc700-test}
VC6_URL=https://codeload.github.com/archaic-msvc/msvc600_sp5_vcpp/tar.gz/762e9382c751613c341daa766f0e22cdeb07152c
VC6_SHA=f07b22eef2382fbb901fbef72540c76c163ffc65cdcd9656bc073eacd02d54c5
VC7_URL=https://codeload.github.com/archaic-msvc/msvc700/tar.gz/97fe4cdeaeb0bb934591d4b05eb52c2e8ab3e34b
VC7_SHA=e8de768278175a56ace7ef79648a4ac6136bfb074dd5ba991356b16c5d0bcf46

report() { # compiler passes, from the compiler itself (/Bv); the cl.exe banner alone shows only the driver
  d="$VC6"; t="$d/.ver.c"; echo "int x;" > "$t"
  (cd "$d" && "$VC6/VC98/Bin/CL.EXE" /nologo /c /Bv .ver.c 2>&1 | grep -E 'c1\.dll|c1xx\.dll|c2\.dll|link\.exe')
  rm -f "$t" "$d/.ver.obj"
}

if [ "$1" = "--check" ]; then
  if [ -x "$VC6/VC98/Bin/CL.EXE" ]; then echo "VC6 SP5 PP ($VC6):"; report; else echo "VC6 SP5 PP: MISSING ($VC6)"; fi
  if [ -x "$VC7/Vc7/bin/cl.exe" ]; then echo "VC7.0 ($VC7): $("$VC7/Vc7/bin/cl.exe" 2>&1 | sed -n 2p)"; else echo "VC7.0: MISSING ($VC7)"; fi
  exit 0
fi

get() { # name url sha dir
  [ -e "$4" ] && { echo "$1: already in $4"; return; }
  t=$(mktemp -d "$(dirname "$4")/.fetch.XXXXXX")
  curl -fsSL --retry 3 -o "$t/a.tar.gz" "$2"
  echo "$3  $t/a.tar.gz" | sha256sum -c -
  mkdir -p "$4"; tar xzf "$t/a.tar.gz" --no-same-owner --strip-components=1 -C "$4"; rm -rf "$t"
}
get "VC6 SP5 PP" $VC6_URL $VC6_SHA "$VC6"
chmod +x "$VC6"/VC98/Bin/*.EXE "$VC6"/VC98/Bin/*.DLL
cp "$VC6/Common/MSDev98/Bin/MSPDB60.DLL" "$VC6/VC98/Bin/"
get "VC7.0" $VC7_URL $VC7_SHA "$VC7"
find "$VC7" -type f \( -iname '*.exe' -o -iname '*.dll' \) -exec chmod +x {} +
"$0" --check
