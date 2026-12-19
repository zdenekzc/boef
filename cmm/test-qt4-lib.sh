#!/bin/sh
# test-qt4-lib.sh - programs with Qt 4 of the system (pkg-config QtCore QtGui; docs/qt4.md)
# compiled the way of ../qedit/build-cmm-real.sh with QT=4: the real libstdc++, the headers of
# Qt as library headers, --lib-headers --lib-inline --pasm; no object of g++ except the
# reference program. ../tests/qt4-lib/*.cc (*.c: by gcc), the output against the same program compiled by
# g++. Skipped without Qt 4. The programs run under xvfb-run when it is installed, otherwise
# directly; one that makes a QApplication (Qt 4 needs X11) without xvfb-run and without
# DISPLAY is only compiled and linked ("OK  linked, not run").
# A part of make check (make -C cmm test-qt4-lib: under mem-guard.sh, about 20 s).
#   sh test-qt4-lib.sh            all programs
#   sh test-qt4-lib.sh map        selected programs only
#   JOBS=1 sh test-qt4-lib.sh     one program at a time (default 3)

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
CMM=${CMM:-$TOP/cmm/cmm.bin}
if ! pkg-config --exists QtCore QtGui 2> /dev/null
then echo "  !!! Qt 4 development files not found (pkg-config QtCore QtGui) - test skipped"; exit 0
fi
mkdir -p $TOP/_build/test/qt4-lib
OUT=$TOP/_build/test/qt4-lib
. $TOP/cmm/host/host.sh
host_probe $OUT/predef.h
QT_SYS=""
for d in $(pkg-config --cflags-only-I QtCore QtGui | sed 's/-I//g'); do QT_SYS="$QT_SYS -isystem $d"; done
RUN="$CMM --lib-headers --lib-inline --mangle=itanium -imacros $OUT/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_SYS $STD -I $TOP/cminirt -isystem $TOP/tests/qt4-lib/inc"   # (inc: headers of the tests, as headers of a library)
$RUN --pasm $OUT/cminirt.asm $TOP/cminirt/cminirt.c > $OUT/cminirt.log 2>&1
[ -f $OUT/cminirt.o ] || { echo "  FAIL  cminirt.c: $(grep -a -m1 ' error: \|^error: ' $OUT/cminirt.log | cut -c1-110)"; exit 1; }

# (x.c: a program of C, the reference by gcc; tests/qt4-lib/parts: files the programs include)
PROGRAMS="${*:-$(cd $TOP/tests/qt4-lib && ls *.cc *.c | sed 's/\.cc$//; s/\.c$//')}"
# JOBS programs at once (default 3: one cmm.bin with the headers of Qt takes about 1 GB)
JOBS=${JOBS:-3}
# how a program runs: xvfb-run, or directly (without X11 only the programs without QApplication)
if command -v xvfb-run > /dev/null 2>&1; then XRUN="xvfb-run -a"; else XRUN=""; fi
one_program ()
{
   p=$1
   src=$TOP/tests/qt4-lib/$p.cc
   REF="g++ -std=gnu++17"
   if [ -f $TOP/tests/qt4-lib/$p.c ]; then src=$TOP/tests/qt4-lib/$p.c; REF="gcc -std=gnu11"; fi
   rm -f $OUT/$p.o $OUT/$p.bin
   # (x.txt: the expected output of a program that g++ does not compile with Qt 4)
   exp=$TOP/tests/qt4-lib/$p.txt
   if [ ! -f $exp ] && ! $REF -fPIC -w -I $TOP/tests/qt4-lib/inc $(pkg-config --cflags QtCore QtGui) $src -o $OUT/$p.ref.bin $(pkg-config --libs QtCore QtGui) 2> $OUT/$p.gcc
   then r="FAIL  g++: $(grep -m1 'error' $OUT/$p.gcc | cut -c1-100)"
   elif ! $RUN --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1 || [ ! -f $OUT/$p.o ]
   then r="FAIL  cmm: $(grep -a -m1 ' error: \|^error: \|Signal' $OUT/$p.log | cut -c1-110)"
   elif ! host_link $OUT/$p.bin $OUT/$p.link $OUT/$p.o $OUT/cminirt.o $(pkg-config --libs QtCore QtGui) -ldl -lm || [ -s $OUT/$p.link ]
   then r="FAIL  link: $(grep -m1 'undefined\|error' $OUT/$p.link | cut -c1-110)"
   else
      if [ -f $exp ]
      then cp $exp $OUT/$p.ref; want=0
      else timeout 20 $OUT/$p.ref.bin > $OUT/$p.ref 2>&1; want=$?
      fi
      if [ "$XRUN" = "" ] && [ "$DISPLAY" = "" ] && grep -q QApplication $src
      then r="OK    linked, not run (no xvfb-run, no DISPLAY)"; echo "$r" > $OUT/$p.res; return
      fi
      timeout 20 $XRUN $OUT/$p.bin > $OUT/$p.out 2>&1; got=$?
      if [ $got != $want ]
      then r="FAIL  exit code $got, g++ $want ($OUT/$p.out)"
      elif ! cmp -s $OUT/$p.out $OUT/$p.ref
      then r="FAIL  output (diff $OUT/$p.out $OUT/$p.ref)"
      else r="OK    ($(nm $OUT/$p.o | grep -c ' W _ZN*K*[0-9]*Q') functions of Qt compiled by cmm)"
      fi
   fi
   echo "$r" > $OUT/$p.res
}
running=0
for p in $PROGRAMS
do
   rm -f $OUT/$p.res
   one_program $p &
   running=$((running+1))
   if [ $running -ge $JOBS ]; then wait; running=0; fi
done
wait
ok=0; fail=0
for p in $PROGRAMS
do
   r=$(cat $OUT/$p.res 2> /dev/null || echo "FAIL  no result")
   case $r in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
