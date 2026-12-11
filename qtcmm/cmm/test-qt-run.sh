#!/bin/sh
# test-qt-run.sh (make test-qt-run) - programs that call Qt, compiled by cmm:
#   ../tests/qt/*.cc => cmm.bin --pasm with the Qt headers read by cmm itself (-isystem; symbols,
#   layout and calls from cpp-lib.cc and cpp-common.cc) => object => linked by g++ with
#   cminirt, the Qt libraries, the inline functions of the Qt headers (qt-inline.o,
#   --gc-sections) and the signal receiver (cmmqt.o) => run without a screen
#   (QT_QPA_PLATFORM=offscreen)
#   The same source compiled by g++ gives the expected output and exit code.
#   sh test-qt-run.sh            all programs
#   sh test-qt-run.sh button     selected programs
# Results in ../_build/test/qt-run.

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
. ./qt-env.sh
[ $qt_env_ok = 1 ] || exit 0
mkdir -p ../_build/test/qt-run
OUT=$(cd ../_build/test/qt-run && pwd)
gcc -c -w ../cminirt/cminirt.c -I ../cminirt -o $OUT/cminirt.o || exit 2

PROGRAMS="${*:-$(cd ../tests/qt && ls *.cc | sed 's/\.cc$//')}"
ok=0; fail=0
for p in $PROGRAMS
do
   src=../tests/qt/$p.cc
   rm -f $OUT/$p.o $OUT/$p.bin
   if ! g++ -std=gnu++17 -fPIC -w -I $QT_SUPPORT $(pkg-config --cflags Qt5Widgets) $src $QT_BUILD/cmmqt.o -o $OUT/$p.ref.bin $QT_LIBS 2> $OUT/$p.gcc
   then r="FAIL  g++: $(grep -m1 'error' $OUT/$p.gcc | cut -c1-100)"
   elif ! $CMM $QT_ISYSTEM --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1
   then r="FAIL  cmm: $(grep -m1 ' error: \|Signal' $OUT/$p.log | cut -c1-110)"
   elif ! g++ -no-pie -Wl,--gc-sections $OUT/$p.o $OUT/cminirt.o $QT_BUILD/cmmqt.o $QT_BUILD/qt-inline.o $QT_LIBS -o $OUT/$p.bin -lm 2> $OUT/$p.link
   then r="FAIL  link: $(grep -m1 'undefined\|error' $OUT/$p.link | cut -c1-110)"
   else
      QT_QPA_PLATFORM=offscreen timeout 20 $OUT/$p.ref.bin > $OUT/$p.ref 2>&1; want=$?
      QT_QPA_PLATFORM=offscreen timeout 20 $OUT/$p.bin > $OUT/$p.out 2>&1; got=$?
      if [ $got != $want ]
      then r="FAIL  exit code $got, g++ $want ($OUT/$p.out)"
      elif ! cmp -s $OUT/$p.out $OUT/$p.ref
      then r="FAIL  output (diff $OUT/$p.out $OUT/$p.ref)"
      else r="OK"
      fi
   fi
   case $r in OK) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" $p "$r"
done

# programs that cmm must refuse with a clear message (tests-qt-errors/*.cc, first line
# "// error: TEXT") - not a wrong program or an error of the linker
if [ $# = 0 ]
then
   for src in tests-qt-errors/*.cc
   do
      p=$(basename $src .cc)
      want=$(head -1 $src | sed 's|^// error: ||')
      if $CMM $QT_ISYSTEM --pasm $OUT/error-$p.asm $src > $OUT/error-$p.log 2>&1
      then r="FAIL  cmm compiled it (expected: $want)"
      elif grep -F -q -- "$want" $OUT/error-$p.log
      then r="OK    (refused)"
      else r="FAIL  another error: $(grep -m1 'error: ' $OUT/error-$p.log | cut -c1-100)"
      fi
      case $r in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
      printf "  %-12s %s\n" $p "$r"
   done
fi
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
