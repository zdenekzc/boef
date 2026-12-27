#!/bin/sh
# build-apps.sh - the applications of ToaruOS 2.3.2 (apps/NAME.c => /bin/NAME: init, esh, the
# compositor, panel, terminal, file-browser, ls, ...) compiled by cmm --pasm and linked by GNU
# ld as the ones of the ISO are: dynamically, with the libraries the program of the ISO needs.
#
#   sh toaru-compile/build-apps.sh        after build-kernel.sh, build-libc.sh, build-libs.sh
#
# Results in _build/toaru-userland: apps.txt (the result of every source), obj/apps/,
# root/bin/NAME.
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/apps
CMM=$TOP/cmm/cmm.bin
die() { echo "build-apps.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.so ] && [ -d $U/linklib ] && [ -d $U/stock/bin ] || die "missing the libraries of $U (sh toaru-compile/build-libc.sh, build-libs.sh)"
rm -rf $OBJ $U/root/bin
mkdir -p $OBJ $U/root/bin
# the script of ld for a program: as shared.ld of build-libc.sh, the data segment starts at a page
ld --verbose -z noseparate-code -z norelro | sed -n '/^=====/,/^=====/p' | grep -v '^=====' |
   sed 's/\. = DATA_SEGMENT_ALIGN *([^;]*;/. = ALIGN (CONSTANT (MAXPAGESIZE));/; /DATA_SEGMENT_RELRO_END/d; /DATA_SEGMENT_END/d' > $U/exec.ld
# (NO_SSE: as the libraries; the headers of Kuroko - calculator - are the ones of the ISO)
# (--far-externs: a variable of a library - stdout, optind, environ - through the global offset
#  table: no copy of it in the program, which the linker could not size - the symbols of pasm
#  have no size)
CMMF="$CMM --far-externs --lib-headers -imacros $TOP/toaru-compile/predef.h -D NO_SSE -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC -I $U/stock/usr/include"
ok=0; all=0
: > $U/apps.txt
# calculator uses Kuroko: build-kuroko.sh makes it with libkuroko.so (both without the threads
# of Kuroko - krk_currentThread of the ISO is a thread-local variable, cmm has none)
KEEP="calculator"
for f in $(ls $SRC/apps/*.c | sort); do
   n=$(basename $f .c)
   case " $KEEP " in *" $n "*) echo "krk  $n: build-kuroko.sh" >> $U/apps.txt; continue;; esac
   all=$((all+1))
   if ! { timeout 300 $CMMF --pasm $OBJ/$n.asm $f > $OBJ/$n.log 2>&1 && [ -s $OBJ/$n.o ]; }; then
      echo "FAIL $n: $(grep -a -m1 -E ' error: |^error: |Segmentation' $OBJ/$n.log | sed "s|$SRC/||g" | cut -c1-160)" >> $U/apps.txt
      continue
   fi
   objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/$n.o
   need=""
   if [ -f $U/stock/bin/$n ]; then
      for d in $(readelf -d $U/stock/bin/$n | sed -n 's/.*(NEEDED).*\[lib\(.*\)\.so\]/\1/p'); do need="$need -l$d"; done
   else
      need="-lc"
   fi
   # (the hint of util/auto-dep.krk: the program gives its symbols to the libraries it opens -
   #  the widgets of the panel call panel_highlight_widget of /bin/panel)
   exp=""; grep -q "auto-dep: export-dynamic" $f && exp="--export-dynamic"
   if ld -nostdlib --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/exec.ld -Ttext-segment=0x40000000 \
         --dynamic-linker /lib/ld.so -rpath-link $U/linklib --no-undefined $exp \
         -o $U/root/bin/$n $U/lib/crt0.o $U/lib/crti.o $OBJ/$n.o $U/lib/crtn.o -L $U/linklib $need > $OBJ/$n-link.log 2>&1; then
      ok=$((ok+1)); echo "cmm  $n" >> $U/apps.txt
   else
      rm -f $U/root/bin/$n
      echo "FAIL $n: link: $(grep -m3 -E 'undefined|error' $OBJ/$n-link.log | sed 's/.*: undefined/undefined/' | sort -u | tr '\n' ' ' | cut -c1-200)" >> $U/apps.txt
   fi
done
echo "apps: $ok of $all by cmm (root/bin; $KEEP by build-kuroko.sh)"
[ $ok = $all ] || { grep FAIL $U/apps.txt; exit 2; }
