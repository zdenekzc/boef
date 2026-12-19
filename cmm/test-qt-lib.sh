#!/bin/sh
# test-qt-lib.sh (make test-qt-lib) - Qt 5 programs compiled with --lib-headers (every header
# is a library header, templates of the headers are instantiated - the mode of qview):
# ../tests/qt-lib/*.cc => cmm.bin --lib-headers --mangle=itanium --pasm, linked with Qt 5 and
# with the inline functions of the headers (qt-inline.o of qt-env.sh), output against the same
# program compiled by g++. Skipped without Qt 5.
#   sh test-qt-lib.sh            all programs
#   sh test-qt-lib.sh values     selected programs only

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
. ./qt-env.sh
[ $qt_env_ok = 1 ] || exit 0
mkdir -p ../_build/test/qt-lib
OUT=$(cd ../_build/test/qt-lib && pwd)
gcc -c -w ../cminirt/cminirt.c -I ../cminirt -o $OUT/cminirt.o || exit 2
QT_INC=""
QT_SYS=""
for d in $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I//g')
do QT_INC="$QT_INC -I $d"; QT_SYS="$QT_SYS -isystem $d"
done

PROGRAMS="${*:-$(cd ../tests/qt-lib && ls *.cc | sed 's/\.cc$//')}"
ok=0; fail=0
for p in $PROGRAMS
do
   src=../tests/qt-lib/$p.cc
   rm -f $OUT/$p.o $OUT/$p.bin
   if ! g++ -std=gnu++17 -fPIC -w $(pkg-config --cflags Qt5Widgets) $src -o $OUT/$p.ref.bin $QT_LIBS 2> $OUT/$p.gcc
   then r="FAIL  g++: $(grep -m1 'error' $OUT/$p.gcc | cut -c1-100)"
   elif grep -q "cmm-inline-only" $src
   then
      # (a program with methods of instances of templates: only the second way, with --lib-inline)
      QT_QPA_PLATFORM=offscreen timeout 20 $OUT/$p.ref.bin > $OUT/$p.ref 2>&1; want=$?
      r="OK"
   elif ! $CMM --lib-headers --mangle=itanium $QT_INC --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1 || [ ! -f $OUT/$p.o ]
   then r="FAIL  cmm: $(grep -a -m1 ' error: \|^error: \|Signal' $OUT/$p.log | cut -c1-110)"
   elif ! g++ -no-pie -Wl,--gc-sections $OUT/$p.o $OUT/cminirt.o $QT_BUILD/qt-inline.o $QT_LIBS -o $OUT/$p.bin -lm 2> $OUT/$p.link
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
   # the same with the directories of Qt as -isystem and --lib-inline: cmm compiles the inline
   # functions of the headers of Qt it can (bodies read on demand), the others stay calls
   if [ "$r" = OK ]
   then
      rm -f $OUT/$p-inline.o $OUT/$p-inline.bin
      if ! $CMM --lib-headers --lib-inline --mangle=itanium $QT_SYS --pasm $OUT/$p-inline.asm $src > $OUT/$p-inline.log 2>&1 || [ ! -f $OUT/$p-inline.o ]
      then r="FAIL  cmm --lib-inline: $(grep -a -m1 ' error: \|^error: \|Signal' $OUT/$p-inline.log | cut -c1-100)"
      elif ! g++ -no-pie -Wl,--gc-sections $OUT/$p-inline.o $OUT/cminirt.o $QT_BUILD/qt-inline.o $QT_LIBS -o $OUT/$p-inline.bin -lm 2> $OUT/$p-inline.link
      then r="FAIL  link --lib-inline: $(grep -m1 'undefined\|error' $OUT/$p-inline.link | cut -c1-100)"
      else
         QT_QPA_PLATFORM=offscreen timeout 20 $OUT/$p-inline.bin > $OUT/$p-inline.out 2>&1; got=$?
         if [ $got != $want ] || ! cmp -s $OUT/$p-inline.out $OUT/$p.ref
         then r="FAIL  --lib-inline: exit code $got, g++ $want, output (diff $OUT/$p-inline.out $OUT/$p.ref)"
         else r="OK    ($(nm $OUT/$p-inline.o | grep -c ' W _ZN*K*[0-9]*Q') functions of Qt compiled by cmm)"
         fi
      fi
   fi
   # connect with a lambda expression in the way made for Qt 4 (a QObject with one slot,
   # ../docs/lambda.md), forced with Qt 5: the same output
   case $r in OK*)
      if grep -q "cmm-qt4-connect" $src
      then
         rm -f $OUT/$p-qt4.o $OUT/$p-qt4.bin
         if ! CMM_QT4_CONNECT=1 $CMM --lib-headers --lib-inline --mangle=itanium $QT_SYS --pasm $OUT/$p-qt4.asm $src > $OUT/$p-qt4.log 2>&1 || [ ! -f $OUT/$p-qt4.o ]
         then r="FAIL  cmm, connect of Qt 4: $(grep -a -m1 ' error: \|^error: \|Signal' $OUT/$p-qt4.log | cut -c1-100)"
         elif ! g++ -no-pie -Wl,--gc-sections $OUT/$p-qt4.o $OUT/cminirt.o $QT_BUILD/qt-inline.o $QT_LIBS -o $OUT/$p-qt4.bin -lm 2> $OUT/$p-qt4.link
         then r="FAIL  link, connect of Qt 4: $(grep -m1 'undefined\|error' $OUT/$p-qt4.link | cut -c1-100)"
         else
            QT_QPA_PLATFORM=offscreen timeout 20 $OUT/$p-qt4.bin > $OUT/$p-qt4.out 2>&1; got=$?
            if [ $got != $want ] || ! cmp -s $OUT/$p-qt4.out $OUT/$p.ref
            then r="FAIL  connect of Qt 4: exit code $got, g++ $want, output (diff $OUT/$p-qt4.out $OUT/$p.ref)"
            else r="$r, connect of Qt 4 too"
            fi
         fi
      fi ;;
   esac
   case $r in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
