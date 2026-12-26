#!/bin/sh
# For .github/workflows/port.yml: the sources of the libraries, each at the commit that is named, into ../deps.  sh port/ci/fetch.sh SDL OGG VORBIS [REPOSITORY OF SDL]
# Those of libogg and libvorbis are the files of the releases 1.1.3 and 1.2.0; only the line "last mod" in their heads is not filled in.
set -e
get() {
    git init -q "$2"
    git -C "$2" fetch -q --depth 1 "$1" "$3"
    git -C "$2" checkout -q FETCH_HEAD
}
get "${4:-https://github.com/libsdl-org/SDL}" ../deps/SDL "$1"
get https://github.com/xiph/ogg ../deps/xiph/libogg-1.1.3 "$2"
get https://github.com/xiph/vorbis ../deps/xiph/libvorbis-1.2.0 "$3"
