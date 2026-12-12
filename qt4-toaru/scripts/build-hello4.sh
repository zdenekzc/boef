#!/bin/sh
# build-hello4.sh - tests/hello4.cpp with the cmfb memory backend for ToaruOS
#   TOARU_QTBUILD=/tmp/toaru-exp/qtbuild2  (static Qt build: bin/moc, include/, lib/libQtGui.a)
#   TOARU_SYSROOT=... TOARU_GCC_LOCAL=...   (see qt4-toaru/README.md)
# Result: $OUT/hello4-toaru (default qt4-toaru/tests/build)
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
QTB=${TOARU_QTBUILD:?set TOARU_QTBUILD to the built Qt 4.4.3 for ToaruOS}
OUT=${OUT:-$HERE/tests/build}
GCC="$HERE/hybrid/toaru-gcc"
GXX="$HERE/hybrid/toaru-gxx"
mkdir -p "$OUT"
INC="-I $QTB/include -I $QTB/include/QtCore -I $QTB/include/QtGui -I $HERE/cmfb -I $OUT"

"$QTB/bin/moc" $INC "$HERE/cmfb/cmfb-qws.cpp" -o "$OUT/cmfb-qws.moc"
"$QTB/bin/moc" $INC "$HERE/tests/hello4.cpp" -o "$OUT/hello4.moc"

"$GXX" -O1 -DQT_NO_QWS_MULTIPROCESS $INC -c "$HERE/cmfb/cmfb-qws.cpp" -o "$OUT/cmfb-qws.o"
"$GCC" -O1 $INC -c "$HERE/cmfb/cmfb-mem.c" -o "$OUT/cmfb-mem.o"
"$GXX" -O1 -DQT_NO_QWS_MULTIPROCESS $INC -c "$HERE/tests/hello4.cpp" -o "$OUT/hello4.o"

"$GXX" "$OUT/hello4.o" "$OUT/cmfb-qws.o" "$OUT/cmfb-mem.o" \
       -L"$QTB/lib" -lQtGui -lQtCore -lm -o "$OUT/hello4-toaru"
echo "built: $OUT/hello4-toaru"
