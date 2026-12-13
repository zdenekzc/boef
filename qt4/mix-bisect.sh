#!/bin/sh
# mix-bisect.sh name - find the wrong functions of a source that fails alone in the mixed build
#   (mix-select.sh: "wrong run"): for every function of the object of cmm
#   ../_build/qt4/select/name/cmm/name.o the program is linked with only this function from cmm
#   (the other symbols of the object are made local, so the functions of g++ are used) and run.
#   Prints the functions with which the run differs.
#   APP=qview: the program is ../qview (as in test-mix.sh), compared with its run on the
#   fallback objects only.
cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
name=$1
DIR=${BISECT_DIR:-$TOP/_build/qt4/select/$name}   # BISECT_DIR: another directory of a trial build (MIX_OUT of test-mix.sh)
WEAK=$TOP/_build/qt4/weak
FONTS=$TOP/_library/qt4-cmm/lib/fonts
obj=$DIR/cmm/$name.o
[ -f $obj ] || { echo "missing $obj (sh mix-select.sh)"; exit 2; }
B=$DIR/bisect; rm -rf $B; mkdir -p $B
APP=${APP:-hello4}
if [ $APP = qview ]
then
   QOBJ=$TOP/_build/qview/qview-qws
   APP_OBJS="$QOBJ/*.o $TOP/qview/libcmm.a $TOP/asm/libpasm.a"
   APP_FLAGS="-rdynamic"
   REFOUT=$TOP/_build/qview/run/weak.out
   [ -f $REFOUT ] || { echo "missing $REFOUT (make -C qview test-qview-mix)"; exit 2; }
else
   APP_OBJS="$DIR/hello4.o $DIR/cmfb-qws.o $DIR/cmfb-mem.o"
   APP_FLAGS=""
   sed "s|@OUT@/hello4.ppm|$B/hello4.ppm|; s|@OUT@|$B|" tests/hello4.script > $B/hello4.script
fi
nm $obj | awk '$2 == "T" { print $3 }' > $B/all.txt
bad=0
for sym in $(cat $B/all.txt)
do
   grep -vx "$sym" $B/all.txt > $B/local.txt
   objcopy --localize-symbols=$B/local.txt $obj $B/one.o
   if g++ -no-pie $APP_FLAGS $APP_OBJS $B/one.o $WEAK/gui/*.o $WEAK/corelib/*.o \
         -lpthread -lrt -ldl -lm -o $B/$APP.bin > $B/link.log 2>&1
   then
      if [ $APP = qview ]
      then
         QVIEW_TIMEOUT=${QVIEW_TIMEOUT:-30} QVIEW_BIN=$B/qview.bin QVIEW_NAME=bisect-$name QVIEW_PICT=$B sh test-qview.sh > $B/run.txt 2>&1
         code=$?
         cmp -s $TOP/_build/qview/run/bisect-$name.out $REFOUT || code="$code, other output"
         [ "$code" = 0 ] || { echo "  WRONG  $(echo $sym | c++filt)  (exit code $code)"; bad=$((bad+1)); }
      else
      CMFB_SCRIPT=$B/hello4.script QT_QWS_FONTDIR=$FONTS flock $TOP/_build/qt4/run.lock sh $TOP/qt4/run-app.sh timeout 60 $B/hello4.bin > $B/hello4.out 2>&1
      code=$?
      if [ $code != 0 ] || ! cmp -s $B/hello4.out tests/hello4.txt
      then echo "  WRONG  $(echo $sym | c++filt)  (exit code $code)"; bad=$((bad+1))
      fi
      fi
   else echo "  LINK   $(echo $sym | c++filt)  $(grep -m1 'undefined reference' $B/link.log | sed 's/.*: //' | cut -c1-80)"
   fi
done
rm -f $B/$APP.bin
echo "  $bad of $(wc -l < $B/all.txt) functions run wrong"
