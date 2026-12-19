#!/bin/sh
# try-toaru.sh - an experiment (2026-12-16, not continued): the C sources of ToaruOS 2.3.2
# given to cmm, one by one; the table of the first errors shows what cmm lacks for such code.
#   sh toaru-compile/try-toaru.sh [DIRS...]     default: libc lib apps linker kernel modules
#   MODE=lib    --lib-headers -I base/usr/include (the mode of cmm for sources of C and C++:
#               every included file is a library header, read tolerantly); default
#   MODE=plain  the headers read as the source
# The sources: TOARU_SRC (default /abc/tiny/_import/download/toaruos-src, the clone that
# /abc/tiny/tests/build-toaru.sh makes: git clone --depth 1 --branch v2.3.2 .../klange/toaruos).
# Results in ../_build/toaru (X.asm, X.o, X.log, summary.txt); the sources of the other
# architecture (aarch64) are left out.
cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
SRC=${TOARU_SRC:-/abc/tiny/_import/download/toaruos-src}
B=${B:-$TOP/_build/toaru}
MODE=${MODE:-lib}
[ -f $SRC/libc/main.c ] || { echo "no sources of ToaruOS in $SRC"; exit 2; }
mkdir -p $B || exit 2
# the predefined macros (cmm predefines nothing itself) and the words cmm does not read
cp $TOP/toaru-compile/predef.h $B/predef.h
[ $# -gt 0 ] || set -- libc lib apps linker kernel modules
if [ $MODE = lib ]
then OPT="--lib-headers -imacros $B/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC -I $SRC/apps"
else OPT="-imacros $B/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC -I $SRC/apps"
fi
: > $B/summary.txt
for d in "$@"
do
   ok=0; all=0
   D=""
   case $d in kernel) D="-D _KERNEL_ -D KERNEL_ARCH=x86_64 -D KERNEL_GIT_TAG=cmm";; modules) D="-D _KERNEL_";; esac
   for f in $(find $SRC/$d -name '*.c' | grep -v aarch64 | sort)
   do
      n=$(echo ${f#$SRC/} | sed 's|/|_|g; s|\.c$||')
      rm -f $B/$n.o
      timeout 120 $TOP/cmm/cmm.bin $OPT $D --pasm $B/$n.asm $f > $B/$n.log 2>&1
      all=$((all+1))
      if [ -f $B/$n.o ]; then ok=$((ok+1)); echo "OK   ${f#$SRC/}" >> $B/summary.txt
      else echo "FAIL ${f#$SRC/}: $(grep -a -m1 -E ' error: |^error: ' $B/$n.log | sed "s|$SRC/||g" | cut -c1-200)" >> $B/summary.txt
      fi
   done
   printf "  %-8s %3d of %3d sources compiled\n" $d $ok $all
done
echo "first errors (number of sources):"
grep "^FAIL" $B/summary.txt | sed -E 's/^FAIL [^:]*: //; s/^[^ ]*:[0-9]+:[0-9]+: //; s/error: //; s/tokenKind=[a-zA-Z]*, //; s/, symbol = [0-9]+, symbol = .*//; s/ \[cmm\]//; s/, line [0-9]+ \(in [^)]*\)//; s/(variable|function|field|type|class) [A-Za-z_0-9]+/\1 NAME/' | sort | uniq -c | sort -rn | head -${TOP_N:-25}
