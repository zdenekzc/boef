#!/bin/sh
# build-cmm.sh - the compiler cmm as a program of ToaruOS 2.3.2 (/extras/cmm/cmm.bin; tiny-ide
# compiles with it):
#   the sources of cmm compiled by g++ of the host (without LLVM; the headers of glibc and
#   libstdc++), linked statically by GNU ld with libstdc++.a, libgcc of the host and with the
#   libc.a of ToaruOS compiled by cmm (build-libc.sh); what the code asks from glibc is in
#   cmm-toaru/glibc-shim.c (compiled by cmm for ToaruOS) and cmm-toaru/glibc-rt.asm (pasm).
# In the system:
#   /extras/cmm/cmm.bin -imacros /extras/cmm/toaru/predef.h -I /extras/cmm/toaru -I /usr/include
#        --toaru-exe prog prog.c         compiles prog.c and links prog (crt0.o, libc.a of /lib)
#   /extras/cmm/cmm.bin --toaru-exe prog prog.cc    a program in C--, with /extras/cmm/toaru/cminirt.o
#
#   sh toaru-compile/build-cmm.sh        after build-kernel.sh, build-libc.sh, build-apps.sh
#
# Needs libstdc++.a of the g++ of the host: the package libstdc++-static, or its files unpacked
# in _import/libstdcxx-static/x (dnf download libstdc++-static; rpm2cpio ... | cpio -idm).
# Results in _build/toaru-userland: root/extras/cmm/{cmm.bin,include,lib,toaru},
# root/lib/{crt0.o,crti.o,crtn.o,libc.a} (the ones of cmm); the objects in _build/cmm-toaru.
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
B=$TOP/_build/cmm-toaru
T=$TOP/toaru-compile/cmm-toaru
CMM=$TOP/cmm/cmm.bin
die() { echo "build-cmm.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.a ] && [ -f $U/exec.ld ] || die "missing the libc and exec.ld of $U (sh toaru-compile/build-libc.sh, build-apps.sh)"
G=$(dirname "$(gcc -print-libgcc-file-name)")
STDCXX=$(g++ -print-file-name=libstdc++.a)
[ -f "$STDCXX" ] || STDCXX=$(ls $TOP/_import/libstdcxx-static/x/usr/lib/gcc/*/*/libstdc++.a 2> /dev/null | head -1)
[ -f "$STDCXX" ] || die "no libstdc++.a (the package libstdc++-static, or _import/libstdcxx-static/x)"
mkdir -p $B

# 1. the objects of cmm (the list of cmm/Makefile) by g++, without LLVM, not position independent
objs=$(sed -n '/^cmm_OBJECTS = /,/^$/p' $TOP/cmm/Makefile | grep -o '\$(BUILD)/cmm/[a-z0-9_-]*\.o' | sed 's|\$(BUILD)|../_build/cmm-toaru|')
make -C $TOP/asm libpasm.a > $B/make.log 2>&1 || { tail -5 $B/make.log; die "libpasm.a"; }
make -C $TOP/cmm -j$(nproc) BUILD=../_build/cmm-toaru USE_LLVM= OPT="-O1 -fno-pie -fno-stack-protector" $objs >> $B/make.log 2>&1 ||
   { grep -m5 -E 'rror' $B/make.log; die "the objects of cmm (log $B/make.log)"; }
# (boef: ../utils is not in cmm_OBJECTS of cmm/Makefile - the library libutils.a there)
mkdir -p $B/cmm
for f in conv str inf textio envio
do g++ -c -g -O1 -fno-pie -fno-stack-protector -w -I $TOP/utils $TOP/utils/$f.cc -o $B/cmm/utils-$f.o >> $B/make.log 2>&1 || die "utils/$f.cc"
done

# 2. one object with what it needs of the libraries of the host; the names of glibc that the
#    layer replaces (another layout, another meaning) are renamed
ld -r -o $B/cmm-all.o $B/cmm/*.o $TOP/asm/libpasm.a \
   $STDCXX $G/libgcc.a $G/libgcc_eh.a
objcopy --redefine-syms=$T/glibc-rename.txt $B/cmm-all.o

# 3. the layer of glibc: the tables of ctype.h from the host, the C part by cmm, the rest by pasm
gcc -w $T/gen-ctype.c -o $B/gen-ctype
$B/gen-ctype > $B/gl-ctype.h
$CMM --lib-headers -imacros $TOP/toaru-compile/predef.h -I $B -I $TOP/toaru-compile/include -I $SRC/base/usr/include \
   --pasm $B/glibc-shim.asm $T/glibc-shim.c > $B/glibc-shim.log 2>&1 && [ -s $B/glibc-shim.o ] ||
   { grep -a -m3 error $B/glibc-shim.log; die "glibc-shim.c is not compiled"; }
cp $T/glibc-rt.asm $B/glibc-rt.asm
(cd $B && $TOP/asm/pasm.bin -c glibc-rt.asm > glibc-rt.log 2>&1) || { cat $B/glibc-rt.log; die "glibc-rt.asm"; }

# 4. the link. The start of the libc (main.o: its tables, the thread pointer) and then the one
#    of the layer (the variables of the thread of libstdc++) run before every constructor of
#    C++, also before the ones with a priority (the streams of libstdc++): .init_array.0000N
(cd $B && ar x $U/lib/libc.a main.o &&
   objcopy --rename-section .init_array=.init_array.00001 main.o libc-main.o &&
   objcopy --rename-section .init_array=.init_array.00002 --remove-section .eh_frame --remove-section .rela.eh_frame glibc-shim.o glibc-shim-i.o)
ld -static --eh-frame-hdr -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/exec.ld -Ttext-segment=0x3F000000 \
   -o $B/cmm-toaru.bin $U/lib/crt0.o $U/lib/crti.o $B/libc-main.o $B/glibc-shim-i.o $B/glibc-rt.o $B/cmm-all.o \
   $U/lib/libc.a $U/lib/crtn.o > $B/link.log 2>&1 || { grep -m8 -E 'undefined|error' $B/link.log; die "cmm is not linked (log $B/link.log)"; }

# 5. into the system: the compiler with the files it reads, the static libc for its programs
D=$U/root/extras/cmm
rm -rf "$U/root/extras/cmm"
mkdir -p $D/include $D/lib $D/toaru $U/root/lib
strip -o $D/cmm.bin $B/cmm-toaru.bin
cp -rL $TOP/cminirt/include/. $D/include/
cp -rL $TOP/cmm/lib/. $D/lib/
cp $TOP/toaru-compile/predef.h $D/toaru/
cp -r $TOP/toaru-compile/include/. $D/toaru/
# the runtime of C-- (strings, containers, streams) for the programs that are not sources of C
$CMM --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $TOP/cminirt \
   --pasm $B/cminirt.asm $TOP/cminirt/cminirt.c > $B/cminirt.log 2>&1 && [ -s $B/cminirt.o ] ||
   { grep -a -m3 error $B/cminirt.log; die "cminirt.c is not compiled"; }
cp $B/cminirt.o $D/toaru/cminirt.o
cp $U/lib/crt0.o $U/lib/crti.o $U/lib/crtn.o $U/lib/libc.a $U/root/lib/
echo "cmm for ToaruOS: root/extras/cmm/cmm.bin ($(stat -c %s $D/cmm.bin) bytes)"
