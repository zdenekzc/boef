#!/bin/sh
# make-sysroot.sh - a flat ToaruOS sysroot for the hybrid compiler:
#   $TOARU_SYSROOT/include/     ToaruOS headers + the Qt-4.4.3 port additions
#                               (toaru-qt/sysroot/include, which is the base tree with them)
#   $TOARU_SYSROOT/crt0.o crti.o crtn.o libc.a   from the ToaruOS ISO, libc.a with our qsort
#   $TOARU_SYSROOT/libtoaru-compat.a             see compat/
#
# Extraction is done by cmini's mklibc.sh (7z + the ramdisk tar):
#   TOARU_ISO=/path/to/image.iso  TOARU_MKLIBC=/abc/cmini/toaruos-tools/mklibc.sh  sh make-sysroot.sh
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
SF=${TOARU_SYSROOT:?set TOARU_SYSROOT, e.g. $HERE/sysroot-flat}
ISO=${TOARU_ISO:-/abc/tiny/_import/download/image.iso}
MKLIBC=${TOARU_MKLIBC:-/abc/cmini/toaruos-tools/mklibc.sh}

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
ISO="$ISO" OUT="$TMP/lib" INC="$TMP/inc" sh "$MKLIBC"

mkdir -p "$SF/include"
cp "$TMP/lib/crt0.o" "$TMP/lib/crti.o" "$TMP/lib/crtn.o" "$TMP/lib/libc.a" "$SF/"
cp -a "$TMP/inc/." "$SF/include/"
# our headers are the base tree plus the port changes (new stubs, extern "C" wrappers,
# added constants); they win over the extracted ones:
cp -a "$HERE/sysroot/include/." "$SF/include/"

sh "$HERE/scripts/build-compat.sh"
echo "sysroot: $SF"
