#!/bin/sh
# Download SDL2's prebuilt MinGW development package (zlib license) into
# third_party/SDL2-<version>/ for the Windows build. Not kept in git.
#   tools/fetch_sdl2.sh
# The SHA-256 is the one of the file as first downloaded from the official
# release page (libsdl-org/SDL, release-2.32.10); a different file is refused.
set -e
cd "$(dirname "$0")/.."
version=2.32.10
sha256=83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2
dir=third_party/SDL2-$version
[ -f "$dir/i686-w64-mingw32/lib/libSDL2.a" ] && exit 0
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
curl -sSfL -o "$tmp" "https://github.com/libsdl-org/SDL/releases/download/release-$version/SDL2-devel-$version-mingw.tar.gz"
echo "$sha256  $tmp" | sha256sum -c --quiet
tar xzf "$tmp" -C third_party "SDL2-$version/i686-w64-mingw32" "SDL2-$version/LICENSE.txt"
echo "SDL2 $version in $dir"
