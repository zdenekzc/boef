#!/bin/sh
# build-ld.sh - the dynamic linker of ToaruOS 2.3.2 (linker/linker.c => /lib/ld.so) compiled by
# cmm --pasm and linked statically with the libc.a of build-libc.sh by GNU ld with
# linker/link.ld of ToaruOS (base 0x3F000000, the sections at pages).
#
#   sh toaru-compile/build-ld.sh        after build-kernel.sh and build-libc.sh
#
# Results in _build/toaru-userland: obj/ld/, root/lib/ld.so.
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/ld
CMM=$TOP/cmm/cmm.bin
die() { echo "build-ld.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.a ] && [ -f $U/lib/crt0.o ] || die "missing $U/lib/libc.a (sh toaru-compile/build-libc.sh)"
rm -rf $OBJ $U/root/lib/ld.so
mkdir -p $OBJ $U/root/lib
timeout 300 $CMM --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC \
   --pasm $OBJ/linker.asm $SRC/linker/linker.c > $OBJ/linker.log 2>&1 && [ -s $OBJ/linker.o ] ||
   { grep -a -m3 -E ' error: |^error: ' $OBJ/linker.log; die "linker/linker.c is not compiled (log $OBJ/linker.log)"; }
objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/linker.o
ld -static -z max-page-size=0x1000 -T $SRC/linker/link.ld -o $U/root/lib/ld.so \
   $U/lib/crt0.o $U/lib/crti.o $OBJ/linker.o $U/lib/libc.a $U/lib/crtn.o > $OBJ/link.log 2>&1 || { cat $OBJ/link.log; exit 2; }
echo "ld.so: by cmm (root/lib/ld.so, $(stat -c %s $U/root/lib/ld.so) bytes)"
