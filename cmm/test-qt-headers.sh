#!/bin/sh
# test-qt-headers.sh (make test-qt-headers) - cmm.bin reads the C++ headers of Qt 5 Widgets
# (-isystem: library headers, comp.cc lib_parse):
#   1. #include <QtWidgets>: read to the end, at most MAX_SKIPPED skipped declarations,
#      the classes and methods of the list below are in the declaration dump
#   2. ../tests/qt/hello.cc (QApplication, QPushButton): parser and semantic passes
# Needs the Qt 5 development files (pkg-config Qt5Widgets); without them the test is skipped.
#   CMM_FLAGS=-v sh test-qt-headers.sh    every skipped declaration in $OUT/widgets.log

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
CMM="$CMM ${CMM_FLAGS:-}"   # CMM_FLAGS: options added to every call of cmm
OUT=../_build/test/qt-headers
MAX_SKIPPED=${MAX_SKIPPED:-60}
mkdir -p $OUT

if ! pkg-config --exists Qt5Widgets 2> /dev/null
then
   echo "  !!! Qt 5 development files not found (pkg-config Qt5Widgets) - test skipped"
   echo "  !!! install: dnf install qt5-qtbase-devel / apt install qtbase5-dev"
   exit 0
fi

DIRS=""
for d in $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I//g')
do DIRS="$DIRS -isystem $d"
done

ok=0; fail=0
result ()   # name, text (OK or FAIL ...)
{
   case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" "$1" "$2"
}

# 1. all headers of Qt Widgets
echo '#include <QtWidgets>' > $OUT/widgets.cc
if $CMM $DIRS --dump-decl --dump-out $OUT/widgets.txt $OUT/widgets.cc > $OUT/widgets.log 2>&1
then
   line=$(grep '^library headers:' $OUT/widgets.log)
   skipped=$(echo "$line" | sed 's/.*read, \([0-9]*\) skipped.*/\1/')
   if [ -z "$skipped" ]
   then result widgets "FAIL  no summary ($OUT/widgets.log)"
   elif [ "$skipped" -gt "$MAX_SKIPPED" ]
   then result widgets "FAIL  $line (limit $MAX_SKIPPED)"
   else result widgets "OK    $line"
   fi
   # class, then a member that must be declared in it (file of the class header)
   while read cls member file
   do
      [ -n "$cls" ] || continue
      if awk -v cls="$cls" -v member="$member" -v file="$file" '
            {
               ind = match ($0, /[^ ]/) - 1
               if ($1 == "CmmClass" && $2 == cls && index ($0, file) > 0 && index ($0, "{ }") == 0) { open = 1; level = ind }
               else if (open && ind == level && $1 == "}") open = 0
               else if (open && ind == level + 1 && $2 == member) found = 1
            }
            END { exit found ? 0 : 1 }' $OUT/widgets.txt
      then result "$cls" "OK    $member"
      else result "$cls" "FAIL  missing $cls::$member ($OUT/widgets.txt)"
      fi
   done <<LIST
QObject objectName qobject.h
QString length qstring.h
QWidget show qwidget.h
QWidget setWindowTitle qwidget.h
QApplication exec qapplication.h
QPushButton setFlat qpushbutton.h
QAbstractButton setText qabstractbutton.h
QLabel setText qlabel.h
QLineEdit text qlineedit.h
QBoxLayout addWidget qboxlayout.h
QMainWindow setCentralWidget qmainwindow.h
QTreeWidget addTopLevelItem qtreewidget.h
QAction trigger qaction.h
QMenuBar addMenu qmenubar.h
QPainter drawLine qpainter.h
LIST
else
   result widgets "FAIL  cmm: $(grep -m1 'error' $OUT/widgets.log | cut -c1-120)"
fi

# 2. a small program
if $CMM $DIRS --dump-decl --dump-out $OUT/hello.txt ../tests/qt/hello.cc > $OUT/hello.log 2>&1 &&
   grep -q '^CmmSimpleDecl main ' $OUT/hello.txt
then result hello "OK"
else result hello "FAIL  cmm: $(grep -m1 'error' $OUT/hello.log | cut -c1-120)"
fi

echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
