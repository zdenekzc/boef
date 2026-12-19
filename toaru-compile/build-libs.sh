#!/bin/sh
# build-libs.sh - the libraries of ToaruOS 2.3.2 (lib/NAME.c => /lib/libtoaru_NAME.so: yutani,
# graphics, text, menu, decorations, ...) compiled by cmm --pic and linked by GNU ld, each with
# the libraries the one of the ISO needs (DT_NEEDED).
#
#   sh toaru-compile/build-libs.sh        after build-kernel.sh and build-libc.sh
#
# Results in _build/toaru-userland: libs.txt (the result of every source; the symbols a
# library of the ISO exports and ours does not), obj/lib/, root/lib/libtoaru_*.so,
# stock/lib (the libraries of the ISO: what they need, what they export).
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/lib
CMM=$TOP/cmm/cmm.bin
die() { echo "build-libs.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.so ] && [ -f $U/shared.ld ] || die "missing $U/lib/libc.so (sh toaru-compile/build-libc.sh)"
# the libraries of the ISO
if [ ! -f $U/stock/lib/libc.so ]; then
   rm -rf $U/stock && mkdir -p $U/stock
   tar xf $TOP/_build/toaru-kernel/ramdisk.tgz -C $U/stock lib bin usr/lib usr/include 2> /dev/null || die "cannot read lib/ and bin/ of $TOP/_build/toaru-kernel/ramdisk.tgz"
fi
rm -rf $OBJ $U/root/lib/libtoaru_*.so
mkdir -p $OBJ $U/root/lib $U/linklib
# the libraries to link against: ours when made already, else the one of the ISO (the same names)
rm -f $U/linklib/*.so
cp $U/stock/lib/*.so $U/linklib/
cp -L $U/stock/usr/lib/libgcc_s.so $U/linklib/ 2> /dev/null || die "no usr/lib/libgcc_s.so in the ramdisk of the ISO"
cp $U/lib/libc.so $U/linklib/libc.so
# (NO_SSE: graphics.c and jpeg.c have their code without the intrinsics of SSE)
CMMF="$CMM --pic --lib-headers -imacros $TOP/toaru-compile/predef.h -D NO_SSE -I $TOP/toaru-compile/include -I $SRC/base/usr/include"
nm -D --defined-only $U/lib/libc.so | awk '{print $3}' | sort > $U/libc.syms
ok=0; all=0
: > $U/libs.txt
for f in $(ls $SRC/lib/*.c | sort); do
   n=$(basename $f .c)
   so=libtoaru_$n.so
   all=$((all+1))
   if ! { timeout 300 $CMMF --pasm $OBJ/$n.asm $f > $OBJ/$n.log 2>&1 && [ -s $OBJ/$n.o ]; }; then
      echo "FAIL $n: $(grep -a -m1 -E ' error: |^error: |Segmentation' $OBJ/$n.log | sed "s|$SRC/||g" | cut -c1-160)" >> $U/libs.txt
      continue
   fi
   objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/$n.o
   need=""
   if [ -f $U/stock/lib/$so ]; then
      for d in $(readelf -d $U/stock/lib/$so | sed -n 's/.*(NEEDED).*\[lib\(.*\)\.so\]/\1/p'); do need="$need -l$d"; done
      # (also libgcc_s.so, the helpers of gcc: the code of cmm calls none of them, but a program
      #  of the ISO - compiled by gcc - gets them only through the libraries it needs: /bin/ls
      #  names libtoaru_list.so and libc.so and crashed at its start without it)
   else
      need="-lc"
   fi
   if ld -nostdlib -shared --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/shared.ld \
         -o $U/root/lib/$so $U/lib/crti.o $OBJ/$n.o $U/lib/crtn.o -L $U/linklib $need > $OBJ/$n-link.log 2>&1; then
      cp $U/root/lib/$so $U/linklib/$so
      # against the library of the ISO: every symbol it defines, no symbol asked from the others
      # that it does not ask for (a builtin of gcc that cmm took for a function)
      miss=""; extra=""
      if [ -f $U/stock/lib/$so ]; then
         nm -D --defined-only $U/stock/lib/$so | awk '{print $3}' | sort > $OBJ/$n.stock
         nm -D --defined-only $U/root/lib/$so | awk '{print $3}' | sort > $OBJ/$n.ours
         miss=$(comm -23 $OBJ/$n.stock $OBJ/$n.ours | tr '\n' ' ')
         nm -D --undefined-only $U/stock/lib/$so | awk '{print $2}' | sort > $OBJ/$n.stock-und
         nm -D --undefined-only $U/root/lib/$so | awk '{print $2}' | sort > $OBJ/$n.ours-und
         # (a function of the libc that gcc -O2 made in place - memset, strcmp, pow - is asked from the libc)
         extra=$(comm -13 $OBJ/$n.stock-und $OBJ/$n.ours-und | comm -23 - $U/libc.syms | tr '\n' ' ')
      fi
      if [ -n "$miss" ]; then echo "FAIL $n: symbols of the library of the ISO that ours does not have: $miss" >> $U/libs.txt; rm -f $U/root/lib/$so
      elif [ -n "$extra" ]; then echo "FAIL $n: undefined symbols that the library of the ISO does not have: $extra" >> $U/libs.txt; rm -f $U/root/lib/$so
      else ok=$((ok+1)); echo "cmm  $n" >> $U/libs.txt
      fi
   else
      rm -f $U/root/lib/$so
      echo "FAIL $n: link: $(grep -m2 -E 'undefined|error' $OBJ/$n-link.log | tr '\n' ' ' | cut -c1-200)" >> $U/libs.txt
   fi
done
echo "libs: $ok of $all by cmm (root/lib/libtoaru_*.so)"
[ $ok = $all ] || { grep FAIL $U/libs.txt; exit 2; }
