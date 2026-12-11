#!/bin/sh
# build-compat.sh - fills the flat ToaruOS sysroot with our compatibility layer:
#   $TOARU_SYSROOT/libtoaru-compat.a   (pthreads over mutexes, select over poll, mmap over
#                                       malloc+pread, syscalls/headers that Qt 4.4.3 expects)
#   $TOARU_SYSROOT/libc.a              with its qsort.o replaced by toaru-qsort.c
#   $TOARU_SYSROOT/libm.a libpthread.a libdl.a   symlinks to libc.a
#
# The libc.a must already be extracted (scripts/make-sysroot.sh does that from the ISO;
# mklibc.sh from cmini puts it into _build/toaru-lib).
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
SF=${TOARU_SYSROOT:?set TOARU_SYSROOT to the flat ToaruOS sysroot}
TC=${TOARU_GCC_LOCAL:-/abc/tiny/_library/gcc_local}
CC="$HERE/hybrid/toaru-gcc"
export TOARU_SYSROOT="$SF" TOARU_GCC_LOCAL="$TC"

[ -f "$SF/libc.a" ] || { echo "missing $SF/libc.a (run scripts/make-sysroot.sh)"; exit 1; }

"$CC" -O2 -w -c "$HERE/compat/toaru-compat.c" -o "$SF/toaru-compat.o"
ar cqs "$SF/libtoaru-compat.a" "$SF/toaru-compat.o"

# qsort: ToaruOS libc passes a copy of the pivot to the comparison function; Qt's
# qt_cmp_si (ties by element address) then gives an inconsistent order and the libc
# quicksort recurses forever.  Replace the archive member.
cp -n "$SF/libc.a" "$SF/libc.a.orig" 2>/dev/null || true
"$CC" -O2 -w -c "$HERE/compat/toaru-qsort.c" -o "$SF/qsort.o"
ar r "$SF/libc.a" "$SF/qsort.o"

ln -sf libc.a "$SF/libm.a"
ln -sf libc.a "$SF/libpthread.a"
ln -sf libc.a "$SF/libdl.a"
echo "compat: $SF/libtoaru-compat.a, qsort.o in libc.a"
