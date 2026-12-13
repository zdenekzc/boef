#!/bin/sh
# Link and run QTreeView and QTextEdit with the other required Qt classes from cmm.
# Needs build-ref.sh, build-weak.sh and build-cmm-classes.sh.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
WEAK=$TOP/_build/qt4/weak
CMM=$TOP/_build/qt4/cmm
MIX=$TOP/_build/qt4/mix
OUT=$TOP/_build/qt4/widgets
FONTS=$TOP/_library/qt4-cmm/lib/fonts
mkdir -p "$OUT"

INC="-I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui -I . -I $OUT"
CXX="g++ -std=gnu++98 -fpermissive -w -O1 -DQT_NO_QWS_MULTIPROCESS"
$CXX $INC -c tests/widgets4.cpp -o $OUT/widgets4.o > $OUT/build.log 2>&1 || { tail -20 $OUT/build.log; exit 1; }

objs=""
for src in $(grep -v '^#\|^$' cmm-mix.txt)
do
   name=$(basename $src .cpp)
   [ -f $CMM/$name.o ] || sh cmm-compile.sh $src $CMM || exit 1
   objs="$objs $CMM/$name.o"
done

# g++ does not emit QVector <QTreeViewItem>::operator [] const into the fallback object.
$CXX -fkeep-inline-functions -I $TOP/_library/qt4-cmm/src/gui/itemviews $INC -c tests/qtreeview-support.cpp -o $OUT/qtreeview-support.o >> $OUT/build.log 2>&1 || { tail -20 $OUT/build.log; exit 1; }
objs="$objs $CMM/qtreeview.o $OUT/qtreeview-support.o"

gcc -w -I $TOP/cminirt -c $TOP/cminirt/cminirt.c -o $OUT/cminirt.o || exit 1

# Reuse the framebuffer objects made by test-mix.sh, or make them here.
if [ ! -f $MIX/cmfb-qws.o ]
then
   mkdir -p "$MIX"
   $REF/bin/moc $INC cmfb-qws.cpp -o $MIX/cmfb-qws.moc &&
   $CXX $INC -c cmfb-qws.cpp -o $MIX/cmfb-qws.o &&
   gcc -w -c cmfb-mem.c -o $MIX/cmfb-mem.o || exit 1
fi

g++ -no-pie $OUT/widgets4.o $MIX/cmfb-qws.o $MIX/cmfb-mem.o $OUT/cminirt.o $objs $WEAK/gui/*.o $WEAK/corelib/*.o \
   -lpthread -lrt -ldl -lm -o $OUT/widgets4.bin > $OUT/link.log 2>&1 || { grep -m5 'undefined\|multiple' $OUT/link.log; exit 1; }

LOCK=""; command -v flock > /dev/null && LOCK="flock $TOP/_build/qt4/run.lock"
QT_QWS_FONTDIR=$FONTS $LOCK sh run-app.sh timeout 60 $OUT/widgets4.bin > $OUT/widgets4.out 2>&1
code=$?
if [ $code -eq 0 ] && cmp -s $OUT/widgets4.out tests/widgets4.txt
then printf '  widgets4 OK (QObject, QApplication, QWidget, QTreeView, QTextEdit)\n'
else printf '  widgets4 FAIL exit code %s (diff %s tests/widgets4.txt)\n' "$code" "$OUT/widgets4.out"; exit 1
fi
