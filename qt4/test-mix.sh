#!/bin/sh
# test-mix.sh - tests/hello4.cpp on Qt 4.4.3 where a part of Qt is compiled by cmm:
#   the program is linked from the fallback objects of g++ (build-weak.sh: weak symbols) and
#   from the objects of cmm for the sources listed in cmm-mix.txt - their functions replace
#   the functions of g++. The run is the same as in test-ref.sh (script with a typed text and
#   a click, output compared with tests/hello4.txt, picture in ../_output/qt4/hello4-mix.ppm).
#   The last line says how many functions of the program come from cmm.
# Needs sh build-ref.sh and sh build-weak.sh.
# APP=qview (make -C qview test-qview-mix): the program is ../qview in place of hello4 - the objects
#   of qview-qws.bin (g++) are linked with the same mix of Qt; the run by test-qview.sh must give
#   the same output and pictures as the same program with the fallback objects only (all of Qt from g++).
# MIX=file ... another list of sources, MIX_OUT=dir ... another directory of the build
# (mix-select.sh runs it for single sources in parallel to choose the list).

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
WEAK=$TOP/_build/qt4/weak
OUT=${MIX_OUT:-$TOP/_build/qt4/mix}
FONTS=$TOP/_library/qt4-cmm/lib/fonts
MIX=${MIX:-cmm-mix.txt}
APP=${APP:-hello4}
[ -f $WEAK/gui.objects ] || { echo "  !!! missing $WEAK (sh qt4/build-weak.sh) - test skipped"; exit 0; }
mkdir -p $OUT/cmm $TOP/_output/qt4

INC="-I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui -I . -I $OUT"
CXX="g++ -std=gnu++98 -fpermissive -w -O1 -DQT_NO_QWS_MULTIPROCESS"
ok=0; fail=0
objs=""; count=0
for src in $(grep -v '^#' $MIX)
do
   name=$(basename $src .cpp)
   # (MIX_OUT: an object of the main mixed build is taken when it is up to date)
   if [ -n "$MIX_OUT" ] && [ $TOP/_build/qt4/mix/cmm/$name.o -nt $TOP/cmm/cmm.bin ]
   then objs="$objs $TOP/_build/qt4/mix/cmm/$name.o"; count=$((count+1))
   elif [ $OUT/cmm/$name.o -nt $TOP/cmm/cmm.bin ] || sh cmm-compile.sh $src $OUT/cmm
   then objs="$objs $OUT/cmm/$name.o"; count=$((count+1))
   else printf "  %-12s FAIL  not compiled by cmm (%s)\n" $name $OUT/cmm/$name.log; fail=$((fail+1))
   fi
done

if [ $APP = qview ]
then
   # objects of qview-qws.bin (with cmfb-qws.o and cmfb-mem.o), the compiler cmm of qview
   QOBJ=$TOP/_build/qview/qview-qws
   [ -f $QOBJ/view-main.o ] && [ -f $TOP/qview/libcmm.a ] || { echo "  !!! missing the objects of qview (make -C qview qview-qws.bin)"; exit 1; }
   APP_OBJS="$QOBJ/*.o $TOP/qview/libcmm.a $TOP/asm/libpasm.a"
   APP_FLAGS="-rdynamic"
else
   APP_OBJS="$OUT/hello4.o $OUT/cmfb-qws.o $OUT/cmfb-mem.o"
   APP_FLAGS=""
$REF/bin/moc $INC cmfb-qws.cpp -o $OUT/cmfb-qws.moc &&
$REF/bin/moc $INC tests/hello4.cpp -o $OUT/hello4.moc &&
$CXX $INC -c cmfb-qws.cpp -o $OUT/cmfb-qws.o &&
gcc -w -c cmfb-mem.c -o $OUT/cmfb-mem.o &&
$CXX $INC -c tests/hello4.cpp -o $OUT/hello4.o || { echo "  !!! the test program was not compiled"; exit 1; }
fi

if g++ -no-pie $APP_FLAGS $APP_OBJS $objs $WEAK/gui/*.o $WEAK/corelib/*.o \
      -lpthread -lrt -ldl -lm -Wl,-Map=$OUT/$APP.map -o $OUT/$APP.bin > $OUT/link.log 2>&1
then
   if [ $APP = qview ]
   then
      # the reference: the same objects of qview with the fallback objects only (all of Qt from
      # g++ as it is in the mix; linked and run when missing or older than the objects of qview)
      RUN=$TOP/_build/qview/run
      WBIN=$TOP/_build/qview/qview-weak.bin
      if [ ! $WBIN -nt $QOBJ/view-main.o ] || [ ! $RUN/weak.out -nt $WBIN ]
      then
         g++ -no-pie $APP_FLAGS $APP_OBJS $WEAK/gui/*.o $WEAK/corelib/*.o -lpthread -lrt -ldl -lm -o $WBIN > $OUT/link-weak.log 2>&1
         QVIEW_BIN=$WBIN QVIEW_NAME=weak sh test-qview.sh > /dev/null || echo "  !!! qview does not run with the fallback objects ($RUN/weak.out)"
      fi
      NAME=mix; PICT=$TOP/_output/qview
      [ -n "$MIX_OUT" ] && { NAME=mix-$(basename $OUT); PICT=$OUT; }
      QVIEW_BIN=$OUT/qview.bin QVIEW_NAME=$NAME QVIEW_PICT=$PICT sh test-qview.sh > $OUT/run.txt 2>&1
      code=$?
      if [ $code = 0 ] && cmp -s $RUN/$NAME.out $RUN/weak.out
      then printf "  %-12s OK    (Qt from g++ and cmm; pictures %s)\n" qview "$PICT/qview-$NAME*.ppm"; ok=$((ok+1))
      else printf "  %-12s FAIL  exit code %s (diff %s %s)\n" qview $code $RUN/$NAME.out $RUN/weak.out; fail=$((fail+1))
      fi
   else
      PPM=$TOP/_output/qt4/hello4-mix.ppm; [ -n "$MIX_OUT" ] && PPM=$OUT/hello4.ppm
   sed "s|@OUT@/hello4.ppm|$PPM|; s|@OUT@|$OUT|" tests/hello4.script > $OUT/hello4.script
   # (one program at a time: QWS uses a System V semaphore shared by the programs of a user)
   LOCK=""; command -v flock > /dev/null && LOCK="flock $TOP/_build/qt4/run.lock"
   CMFB_SCRIPT=$OUT/hello4.script QT_QWS_FONTDIR=$FONTS $LOCK sh run-app.sh timeout 60 $OUT/hello4.bin > $OUT/hello4.out 2>&1
   code=$?
   if [ $code = 0 ] && cmp -s $OUT/hello4.out tests/hello4.txt
   then printf "  %-12s OK    (Qt from g++ and cmm; picture %s)\n" hello4 "$PPM"; ok=$((ok+1))
   else printf "  %-12s FAIL  exit code %s (diff %s tests/hello4.txt)\n" hello4 $code $OUT/hello4.out; fail=$((fail+1))
   fi
   fi
else
   printf "  %-12s FAIL  link (%s): %s\n" $APP $OUT/link.log "$(grep -m1 'undefined\|multiple' $OUT/link.log | cut -c1-120)"; fail=$((fail+1))
fi

# functions of cmm in the program: text symbols defined by the objects of cmm
funcs=0
for o in $objs; do funcs=$((funcs + $(nm $o | awk '$2 == "T"' | wc -l))); done
all=$(nm $OUT/$APP.bin 2> /dev/null | awk '$2 == "T" || $2 == "W" || $2 == "t"' | wc -l)
echo "  $count sources of Qt compiled by cmm: $funcs functions of $all in the program"
# (a trial build of mix-select.sh: the program is big - 233 of them filled the disk;
# MIX_KEEP=1 keeps it for a debugger)
[ -z "$MIX_OUT" ] || [ -n "$MIX_KEEP" ] || rm -f $OUT/$APP.bin $OUT/$APP.map $OUT/*.ppm
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
