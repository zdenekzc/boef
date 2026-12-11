#!/bin/sh
# test-qt-symbols.sh (make test-qt-symbols) - names of the symbols of the Qt functions computed
# by cmm from the headers (cpp-lib.cc, Itanium C++ ABI; cmm.bin --lib-symbols):
#   - every function declared in <QtWidgets> (not a template, not = delete, not pure virtual):
#     its symbol must be defined by the Qt libraries (nm -D) or be an inline function of the
#     headers (g++ -fkeep-inline-functions); at least MIN_PERCENT % must be found
#     (private functions of the classes are not exported, they are the rest)
#   - the symbols of the list below must be computed exactly
# Results in ../_build/test/qt-symbols (symbols.txt, missing.txt).

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
MIN_PERCENT=${MIN_PERCENT:-97}
. ./qt-env.sh
[ $qt_env_ok = 1 ] || exit 0
mkdir -p ../_build/test/qt-symbols
OUT=$(cd ../_build/test/qt-symbols && pwd)

ok=0; fail=0
result ()   # name, text (OK or FAIL ...)
{
   case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" "$1" "$2"
}

echo '#include <QtWidgets>' > $OUT/widgets.cc
if ! $CMM $QT_ISYSTEM --lib-symbols $OUT/symbols.txt $OUT/widgets.cc > $OUT/widgets.log 2>&1
then
   result symbols "FAIL  cmm: $(grep -m1 ' error: \|Signal' $OUT/widgets.log | cut -c1-110)"
   echo "  $ok OK, $fail FAIL"; exit 1
fi

rm -f $OUT/missing.txt
set -- $(awk -F '\t' -v miss=$OUT/missing.txt '
   NR == FNR { have [$1] = 1; next }
   { all ++ }
   $1 == "?" { unnamed ++; next }
   $3 ~ /delete|pure/ { next }
   { n ++; if ($1 in have) found ++; else print > miss }
   END { print all, unnamed + 0, n, found }' $QT_BUILD/qt.sym $OUT/symbols.txt)
all=$1; unnamed=$2; n=$3; found=$4
percent=$((found * 100 / n))
text="$all functions, $unnamed without a symbol, $found of $n symbols found ($percent %)"
if [ $percent -ge $MIN_PERCENT ]
then result symbols "OK    $text"
else result symbols "FAIL  $text, limit $MIN_PERCENT % ($OUT/missing.txt)"
fi

while read sym
do
   [ -n "$sym" ] || continue
   if grep -q "^$sym	" $OUT/symbols.txt && grep -q "^$sym\$" $QT_BUILD/qt.sym
   then ok=$((ok+1))
   else result symbol "FAIL  $sym"
   fi
done <<LIST
_ZN12QApplicationC1ERiPPci
_ZN12QApplication4execEv
_ZN12QApplicationD1Ev
_ZN11QPushButtonC1ERK7QStringP7QWidget
_ZN11QPushButtonC1EP7QWidget
_ZN11QPushButtonD1Ev
_ZN11QPushButton7setFlatEb
_ZN7QWidget4showEv
_ZN7QWidget9setParentEPS_
_ZN7QWidget9setParentEPS_6QFlagsIN2Qt10WindowTypeEE
_ZN7QWidget14setWindowTitleERK7QString
_ZN7QWidget6resizeEii
_ZNK7QWidget5widthEv
_ZN7QStringC1EPKc
_ZN7QStringD1Ev
_ZN7QStringaSERKS_
_ZNK7QString6lengthEv
_ZN7QString6appendERKS_
_ZNKR7QString6toUtf8Ev
_ZN15QAbstractButton7setTextERK7QString
_ZN7QObject7connectEPKS_PKcS1_S3_N2Qt14ConnectionTypeE
_ZN7QObject9setParentEPS_
_ZN10QBoxLayout9addWidgetEP7QWidgeti6QFlagsIN2Qt13AlignmentFlagEE
_ZN11QVBoxLayoutC1EP7QWidget
_ZN6QLabelC1ERK7QStringP7QWidget6QFlagsIN2Qt10WindowTypeEE
_ZN9QLineEditC1EP7QWidget
_ZNK9QLineEdit4textEv
_ZN11QMainWindow16setCentralWidgetEP7QWidget
_ZN11QTreeWidget15addTopLevelItemEP15QTreeWidgetItem
_ZN15QTreeWidgetItem7setTextEiRK7QString
_ZN8QPainter8drawLineERK6QPointS2_
_ZN6QColorC1EPKc
_ZNK5QSize5widthEv
_ZplRK7QStringS1_
_ZeqRK7QStringS1_
LIST
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
