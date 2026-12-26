#!/bin/sh
# The licences of what the program for the Switch has inside besides SDL, libogg and libvorbis: devkitPro installs none of them.  sh port/ci/switch-licences.sh OUT
set -e
mkdir -p "$1"
get() { curl -sSfL "https://raw.githubusercontent.com/$1" -o "$2"; }
get switchbrew/libnx/846b36ed45ee65afaafc683edc77cb115b58c689/LICENSE.md "$1/libnx.txt"
get devkitPro/newlib/b14e2e7d15a8f4ef4829d797692b42541c61e0ed/COPYING.NEWLIB "$1/newlib.txt"
get devkitPro/libdrm_nouveau/137265185c95cf58ce94c7afecba14f895dac2a7/source/nouveau.c "$1/nouveau.c"
sed -n '2,/^ \*\//{s/^ \*\/$//;s/^ \* \{0,1\}//;p;}' "$1/nouveau.c" > "$1/libdrm_nouveau.txt"
get devkitPro/mesa/05fc4b1d449b8fe12cf1a47b46c4a1c1f4e4e3a6/docs/license.html "$1/mesa.html"
tr '\n' '\001' < "$1/mesa.html" | sed 's/<[^>]*>//g' | tr '\001' '\n' | cat -s > "$1/Mesa.txt"
rm "$1/nouveau.c" "$1/mesa.html"
