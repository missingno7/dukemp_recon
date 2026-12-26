#!/bin/sh
# Packages of a program that was built on or for Linux.  sh port/linux/pack.sh appdir|appimage|portmaster PROGRAM OUT [RUNTIME]
# PROGRAM: the folder with dukemp, libSDL3.so.0 and dukemp.png, stripped. OUT: the new folder, or the file of the AppImage. RUNTIME: the file runtime-ARCH of https://github.com/AppImage/type2-runtime,
# to which an AppImage only adds the folder, packed by mksquashfs.
set -e
kind=$1 program=$2 out=$3 runtime=$4 here=$(dirname "$(readlink -f "$0")")
[ ! -e "$out" ] || { echo "$out is there already"; exit 1; }
appdir() {
    mkdir -p "$1"
    cp "$program/dukemp" "$program/libSDL3.so.0" "$program/dukemp.png" "$here/AppRun" "$here/dukemp.desktop" "$1/"
    ln -s dukemp.png "$1/.DirIcon"
    chmod 755 "$1/AppRun" "$1/dukemp"
}
case $kind in
appdir)
    appdir "$out" ;;
appimage)
    folder=$(mktemp -d)
    appdir "$folder/AppDir"
    mksquashfs "$folder/AppDir" "$folder/fs" -root-owned -noappend -comp zstd -quiet
    cat "$runtime" "$folder/fs" > "$out"
    chmod 755 "$out"
    rm -r "$folder" ;;
portmaster)
    mkdir -p "$out/dukemp/gamedata"
    cp "$here/portmaster/Duke Nukem Manhattan Project.sh" "$out/"
    cp "$program/dukemp" "$program/libSDL3.so.0" "$here/portmaster/port.json" "$out/dukemp/"
    chmod 755 "$out/Duke Nukem Manhattan Project.sh" "$out/dukemp/dukemp" ;;
*)
    sed -n '2,4s/^# //p' "$0"
    exit 1 ;;
esac
