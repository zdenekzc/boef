#!/bin/sh
# build-modules.sh - the modules of the kernel of ToaruOS 2.3.2 (modules/*.c with
# "@package x86_64": ata, e1000, ac97, vmware, ext2, ...) compiled by cmm --pasm; a module
# is the object of one source, loaded by the kernel (insmod, /etc/startup.d).
#
#   sh toaru-compile/build-modules.sh        after build-kernel.sh (the patched sources
#                                            _build/toaru-kernel/src are compiled)
#
# Results in _build/toaru-userland: root/mod/NAME.ko, modules.txt (the result of every
# source), obj/ (NAME.asm, NAME.log).
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/modules
CMM=$TOP/cmm/cmm.bin
die() { echo "build-modules.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $SRC/modules/ata.c ] && grep -q __arch_vmware $SRC/modules/vmware.c || die "missing the patched sources $SRC (sh toaru-compile/build-kernel.sh)"
rm -rf $OBJ $U/root/mod
mkdir -p $OBJ $U/root/mod
CMMF="$CMM --far-externs --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC -D _KERNEL_ -D KERNEL_ARCH=x86_64"
ok=0; all=0
: > $U/modules.txt
for f in $(grep -l "@package x86_64" $SRC/modules/*.c | sort); do
   m=$(basename $f .c)
   all=$((all+1))
   if timeout 300 $CMMF --pasm $OBJ/$m.asm $f > $OBJ/$m.log 2>&1 && [ -s $OBJ/$m.o ]; then
      # a relocation relative to the instruction (PC32) against a symbol of the kernel cannot
      # reach from the place of the modules (0xffffffff80000000) to the kernel
      far=$(readelf -rW $OBJ/$m.o | awk '$3=="R_X86_64_PC32" && $4=="0000000000000000" && $5 !~ /^\./ {print $5}' | sort -u | tr '\n' ' ')
      if [ -n "$far" ]; then
         echo "FAIL $m: PC32 relocation against a symbol of the kernel: $far" >> $U/modules.txt
      else
         cp $OBJ/$m.o $U/root/mod/$m.ko
         ok=$((ok+1)); echo "cmm  $m" >> $U/modules.txt
      fi
   else
      echo "FAIL $m: $(grep -a -m1 -E ' error: |^error: ' $OBJ/$m.log | sed "s|$SRC/||g" | cut -c1-160)" >> $U/modules.txt
   fi
done
echo "modules: $ok of $all by cmm"
[ $ok = $all ] || { grep FAIL $U/modules.txt; exit 2; }
