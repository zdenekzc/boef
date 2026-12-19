#!/bin/sh
# build-libc.sh - the C library of ToaruOS 2.3.2 (libc/*.c, libc/*/*.c, libc/arch/x86_64/*.c)
# compiled by cmm --pasm; the assembly (crt0, crti, crtn of ToaruOS by gas2pasm.py; libc-rt.asm:
# the system calls, the x87 functions of math.c, setjmp, memcpy, memset) by pasm.
#
#   sh toaru-compile/build-libc.sh        after build-kernel.sh (the patched sources
#                                         _build/toaru-kernel/src are compiled)
#
# Results in _build/toaru-userland: libc.txt (the result of every source), obj/libc/,
# lib/{libc.a,crt0.o,crti.o,crtn.o} (for linking programs on the host),
# root/lib/libc.so (the shared library of the guest; link.log).
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/libc
CMM=$TOP/cmm/cmm.bin
PASM=$TOP/asm/pasm.bin
die() { echo "build-libc.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] && [ -x "$PASM" ] || die "missing $CMM or $PASM (make -C asm, make -C cmm)"
[ -f $SRC/libc/main.c ] && grep -q __cm_x87_round $SRC/libc/arch/x86_64/math.c || die "missing the patched sources $SRC (sh toaru-compile/build-kernel.sh)"
rm -rf $OBJ $U/lib
mkdir -p $OBJ $U/lib $U/root/lib
# (--pic: the objects go into the shared library too - the address of a global variable, also
#  of one this unit defines, through the global offset table; a program of the ISO has its
#  own copy of optind, environ, stdout)
CMMF="$CMM --pic --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include"
ok=0; all=0; n_asm=0
: > $U/libc.txt
OBJS=""
for f in $(ls $SRC/libc/*.c $SRC/libc/*/*.c $SRC/libc/arch/x86_64/*.c | sort); do
   r=${f#$SRC/libc/}
   n=$(echo $r | sed 's|/|_|g; s|\.c$||')
   # (a whole function of assembly: setjmp, memcpy, memset - patch-kernel.py)
   if grep -q "toaru-compile: in libc-rt.asm" $f; then echo "asm  $r" >> $U/libc.txt; n_asm=$((n_asm+1)); continue; fi
   all=$((all+1))
   if timeout 300 $CMMF --pasm $OBJ/$n.asm $f > $OBJ/$n.log 2>&1 && [ -s $OBJ/$n.o ]; then
      ok=$((ok+1)); echo "cmm  $r" >> $U/libc.txt
      # (the tables for the unwinding of C++ are not used and have relocations that a shared
      #  library cannot keep in a section of code)
      objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/$n.o
      OBJS="$OBJS $OBJ/$n.o"
   else
      echo "FAIL $r: $(grep -a -m1 -E ' error: |^error: |Segmentation' $OBJ/$n.log | sed "s|$SRC/||g" | cut -c1-160)" >> $U/libc.txt
   fi
done
echo "libc: $ok of $all by cmm ($n_asm sources are functions of libc-rt.asm)"
[ $ok = $all ] || { grep FAIL $U/libc.txt; exit 2; }

# the assembly: libc-rt.asm; crt0.S, crti.S, crtn.S of ToaruOS rewritten for pasm (gas2pasm.py)
cp $TOP/toaru-compile/libc-rt.asm $OBJ/
(cd $OBJ && $PASM -c libc-rt.asm > libc-rt.log 2>&1) || { cat $OBJ/libc-rt.log; exit 2; }
for c in crt0 crti crtn; do
   python3 $TOP/toaru-compile/gas2pasm.py $SRC/libc/arch/x86_64/$c.S $OBJ/$c.asm > /dev/null
   (cd $OBJ && $PASM -c $c.asm > $c.log 2>&1) || { cat $OBJ/$c.log; exit 2; }
   cp $OBJ/$c.o $U/lib/$c.o
done

# libc.a (static programs, ld.so); libc.so (the programs of the system)
rm -f $U/lib/libc.a
ar cr $U/lib/libc.a $OBJS $OBJ/libc-rt.o
# (the dynamic linker of ToaruOS reads the hash table of System V and two segments, as the
#  libc.so of the ISO has them; __init_array_start / _end are weak in main.c - not there: 0)
# The loader of ToaruOS maps the pages of a segment from its first address in steps of 4 KiB:
# a segment has to start at a page (as in the libc.so of the ISO) - the data segment of the
# script of ld starts where the code ended in its page, so that line of the script is changed.
ld --verbose -shared -z noseparate-code -z norelro | sed -n '/^=====/,/^=====/p' | grep -v '^=====' |
   sed 's/\. = DATA_SEGMENT_ALIGN *([^;]*;/. = ALIGN (CONSTANT (MAXPAGESIZE));/; /DATA_SEGMENT_RELRO_END/d; /DATA_SEGMENT_END/d' > $U/shared.ld
grep -q 'ALIGN (CONSTANT (MAXPAGESIZE));' $U/shared.ld || die "the script of ld -shared has no DATA_SEGMENT_ALIGN line (shared.ld)"
ld -shared --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/shared.ld \
   --defsym=__init_array_start=0 --defsym=__init_array_end=0 \
   -o $U/lib/libc.so $U/lib/crti.o $OBJS $OBJ/libc-rt.o $U/lib/crtn.o > $U/libc-link.log 2>&1 || { cat $U/libc-link.log; exit 2; }
und=$(nm -D --undefined-only $U/lib/libc.so | awk '{print $2}' | tr '\n' ' ')
[ -z "$und" ] || die "libc.so has undefined symbols: $und"
cp $U/lib/libc.so $U/root/lib/libc.so     # (the library of the guest: every program of the system uses it)
echo "build-libc.sh: $U/lib/libc.a ($(ar t $U/lib/libc.a | wc -l) objects), libc.so ($(stat -c %s $U/lib/libc.so) bytes)"
