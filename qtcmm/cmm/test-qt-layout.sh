#!/bin/sh
# test-qt-layout.sh (make test-qt-layout) - layout of the objects of the Qt classes computed by
# cmm from the headers (cpp-lib.cc, Itanium C++ ABI; cmm.bin --lib-classes):
#   - size and alignment of every class of <QtWidgets> declared in a namespace (not nested)
#     against sizeof / alignof of a program compiled by g++: no class may differ, at most
#     MAX_UNKNOWN classes may be without a layout (cmm does not use them)
#   - offsets of the bases of the classes of the list below
# Results in ../_build/test/qt-layout (classes.txt, reference.txt, different.txt).

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
MAX_UNKNOWN=${MAX_UNKNOWN:-30}
. ./qt-env.sh
[ $qt_env_ok = 1 ] || exit 0
mkdir -p ../_build/test/qt-layout
OUT=$(cd ../_build/test/qt-layout && pwd)

ok=0; fail=0
result ()   # name, text (OK or FAIL ...)
{
   case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" "$1" "$2"
}

echo '#include <QtWidgets>' > $OUT/widgets.cc
if ! $CMM $QT_ISYSTEM --lib-classes $OUT/classes.txt $OUT/widgets.cc > $OUT/widgets.log 2>&1
then
   result classes "FAIL  cmm: $(grep -m1 ' error: \|Signal' $OUT/widgets.log | cut -c1-110)"
   echo "  $ok OK, $fail FAIL"; exit 1
fi

# reference: sizeof and alignof from g++
{ echo '#include <QtWidgets>'
  echo '#include <cstdio>'
  echo 'int main ()'
  echo '{'
  awk -F '\t' '$4 !~ /nested/ { printf "   printf (\"%%s\\t%%d\\t%%d\\n\", \"%s\", (int) sizeof (%s), (int) alignof (%s));\n", $1, $1, $1 }' $OUT/classes.txt
  echo '   return 0;'
  echo '}'
} > $OUT/reference.cc
if g++ -std=gnu++17 -fPIC -w $(pkg-config --cflags Qt5Widgets) $OUT/reference.cc -o $OUT/reference.bin $QT_LIBS 2> $OUT/reference.err &&
   $OUT/reference.bin > $OUT/reference.txt
then
   rm -f $OUT/different.txt
   set -- $(awk -F '\t' -v diff=$OUT/different.txt '
      NR == FNR { size [$1] = $2; align [$1] = $3; next }
      $4 ~ /nested/ { next }
      { n ++ }
      $2 == "?" { unknown ++; next }
      $2 == size [$1] && $3 == align [$1] { equal ++; next }
      { different ++; print $1 "\t" $2 "\t" $3 "\tg++: " size [$1] "\t" align [$1] > diff }
      END { print n, equal + 0, different + 0, unknown + 0 }' $OUT/reference.txt $OUT/classes.txt)
   text="$1 classes, $2 equal to g++, $3 different, $4 without a layout"
   if [ $3 != 0 ]
   then result classes "FAIL  $text ($OUT/different.txt)"
   elif [ $4 -gt $MAX_UNKNOWN ]
   then result classes "FAIL  $text (limit $MAX_UNKNOWN)"
   else result classes "OK    $text"
   fi
else
   result classes "FAIL  g++: $(grep -m1 'error' $OUT/reference.err | cut -c1-110)"
fi

# class, size, flag that must be set, bases with offsets
while read cls size flag bases
do
   [ -n "$cls" ] || continue
   line=$(grep "^$cls	" $OUT/classes.txt)
   got_size=$(echo "$line" | cut -f2); got_flags=$(echo "$line" | cut -f4); got_bases=$(echo "$line" | cut -f5)
   [ "$bases" = - ] && bases=""
   if [ "$got_size" = "$size" ] && [ "$got_bases" = "$bases" ] && { [ $flag = - ] || echo "$got_flags" | grep -qw $flag; }
   then ok=$((ok+1))
   else result "$cls" "FAIL  $line"
   fi
done <<LIST
QObject 16 polymorphic -
QPaintDevice 24 polymorphic -
QWidget 48 polymorphic QObject@0 QPaintDevice@16
QPushButton 48 polymorphic QAbstractButton@0
QApplication 16 polymorphic QGuiApplication@0
QString 8 nontrivial -
QByteArray 8 nontrivial -
QStringList 8 nontrivial QList@0
QVariant 16 nontrivial -
QColor 16 - -
QSize 8 - -
QPoint 8 - -
QRect 16 - -
QRectF 32 - -
QModelIndex 24 - -
QFont 16 nontrivial -
QIcon 8 nontrivial -
QPixmap 32 polymorphic QPaintDevice@0
QEvent 24 polymorphic -
QTreeWidgetItem 64 polymorphic -
QLabel 48 polymorphic QFrame@0
LIST
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
