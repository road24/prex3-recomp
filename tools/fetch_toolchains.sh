#!/bin/sh
# Download the two Microsoft compilers the verification needs, from the archives pinned by
# github.com/maci0/recompile-toolchains (msvc/6.0-sp5-pp-win32 and msvc/7.0-rtm-win32 Dockerfiles), and check their SHA-256.
#   tools/fetch_toolchains.sh           download what is missing
#   tools/fetch_toolchains.sh --check   only report the compiler versions found
# They are installed inside the repository (.toolchains/, not tracked) unless VC6PP and VC7DIR name other folders:
#   VC6PP  (default .toolchains/vc6)  VC6 SP5 + Processor Pack, c2.dll 13.00.9044, link 6.00.8447   game code, libpng
#   VC7DIR (default .toolchains/vc7)        VC7.0 RTM, cl 13.00.9466                                      zlib
set -e
top=$(cd "$(dirname "$0")/.." && pwd)
VC6=${VC6PP:-$top/.toolchains/vc6}; VC7=${VC7DIR:-$top/.toolchains/vc7}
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
  mkdir -p "$(dirname "$4")"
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
# The compilers ask for their files and folders in other capitals than they are installed with. Windows drives ignore
# case and Linux folders do not, so make real copies (the compilers do not follow Linux links). About 4 GB in all.
for d in "$VC6" "$VC7"; do
  find "$d" -depth -name '*[A-Z]*' | while IFS= read -r p; do
    n=${p##*/}; l=${p%/*}/$(printf %s "$n" | tr A-Z a-z)
    [ -e "$l" ] || cp -r "$p" "$l"
  done
done
for f in "$VC6"/VC98/Lib/*.LIB "$VC7"/Vc7/lib/*.LIB; do   # the linker also asks for names such as LIBC.lib
  [ -e "$f" ] && { [ -e "${f%.LIB}.lib" ] || cp "$f" "${f%.LIB}.lib"; }
done
"$0" --check
