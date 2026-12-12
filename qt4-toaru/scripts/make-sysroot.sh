#!/bin/sh
# make-sysroot.sh - a flat ToaruOS sysroot for the hybrid compiler:
#   $TOARU_SYSROOT/include/     ToaruOS headers + the Qt-4.4.3 port additions
#                               (qt4-toaru/sysroot/include, which is the base tree with them)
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

# dynamic runtime for qview + ToaruOS decorations (ld.so, libc.so, libtoaru_*.so)
isoinfo -R -i "$ISO" -x /ramdisk.igz > "$TMP/r.igz" || { echo "cannot extract ramdisk.igz"; exit 1; }
mkdir -p "$TMP/dynroot" "$SF/dyn"
gzip -dc "$TMP/r.igz" | tar xf - -C "$TMP/dynroot" lib usr/lib 2> /dev/null
cp "$TMP/dynroot"/lib/libc.so "$TMP/dynroot"/lib/ld.so "$TMP/dynroot"/lib/libm.so "$SF/dyn/"
cp "$TMP/dynroot"/lib/libtoaru_*.so "$SF/dyn/"
cp "$TMP/dynroot"/usr/lib/libgcc_s.so* "$SF/dyn/" 2> /dev/null
ln -sf libgcc_s.so.1 "$SF/dyn/libgcc_s.so"

sh "$HERE/scripts/build-compat.sh"
echo "sysroot: $SF"
