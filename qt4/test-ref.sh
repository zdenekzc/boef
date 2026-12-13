#!/bin/sh
# test-ref.sh - Qt 4.4.3 (QWS) on the cmfb backend, everything compiled by g++ (reference):
#   tests/hello4.cpp with the display in memory (cmfb-mem.c); a script types a text and
#   clicks the button; the output of the program is compared with tests/hello4.txt and the
#   frame buffer is written to ../_output/qt4/hello4.ppm (to look at)
# Needs the reference build (sh build-ref.sh).

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
OUT=$TOP/_build/qt4/app
FONTS=$TOP/_library/qt4-cmm/lib/fonts
[ -f $REF/lib/libQtGui.a ] || { echo "  !!! missing $REF/lib/libQtGui.a (sh qt4/build-ref.sh) - test skipped"; exit 0; }
mkdir -p $OUT $TOP/_output/qt4

INC="-I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui -I . -I $OUT"
CXX="g++ -std=gnu++98 -fpermissive -w -O1 -DQT_NO_QWS_MULTIPROCESS"
ok=0; fail=0
step ()   # name, command ...
{
   name=$1; shift
   if "$@" > $OUT/$name.log 2>&1
   then return 0
   else printf "  %-10s FAIL  %s\n" $name "$(grep -m1 'error' $OUT/$name.log | cut -c1-110)"; fail=$((fail+1)); return 1
   fi
}

step moc1 $REF/bin/moc $INC cmfb-qws.cpp -o $OUT/cmfb-qws.moc &&
step moc2 $REF/bin/moc $INC tests/hello4.cpp -o $OUT/hello4.moc &&
step backend $CXX $INC -c cmfb-qws.cpp -o $OUT/cmfb-qws.o &&
step display gcc -w -c cmfb-mem.c -o $OUT/cmfb-mem.o &&
step compile $CXX $INC -c tests/hello4.cpp -o $OUT/hello4.o &&
step link g++ $OUT/hello4.o $OUT/cmfb-qws.o $OUT/cmfb-mem.o -L $REF/lib -lQtGui -lQtCore -lpthread -lrt -ldl -lm -o $OUT/hello4.bin || { echo "  $ok OK, $fail FAIL"; exit 1; }

sed "s|@OUT@|$TOP/_output/qt4|" tests/hello4.script > $OUT/hello4.script
CMFB_SCRIPT=$OUT/hello4.script QT_QWS_FONTDIR=$FONTS sh run-app.sh timeout 30 $OUT/hello4.bin > $OUT/hello4.out 2>&1
code=$?
if [ $code = 0 ] && cmp -s $OUT/hello4.out tests/hello4.txt
then printf "  %-10s OK    (g++; picture %s)\n" hello4 "$TOP/_output/qt4/hello4.ppm"; ok=$((ok+1))
else printf "  %-10s FAIL  exit code %s (diff %s tests/hello4.txt)\n" hello4 $code $OUT/hello4.out; fail=$((fail+1))
fi
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
