#!/bin/sh
# build-qview.sh - qview (Qt4 branch) for ToaruOS with the hybrid toolchain.
#
#   TOARU_QTBUILD=/tmp/toaru-exp/qtbuild2   static Qt 4.4.3 (bin/moc, include/, lib/)
#   QVIEW=/abc/qt-headers/qview             the sources (patches/qview-qt4-toaru.patch applied)
#   OUT=...                                 default toaru-qt/tests/build
#
# The Qt5-only parts are switched off (no USE_QT5, DBUS, XLIB, QT_IMPORT - QUiLoader is
# in QtUiTools, which this Qt4 build does not have); the compiler integration
# (USE_CMM) stays, with the C++ backend and qt-comp from ../cmm; the C/Python
# backends (c2c*, c2py*, basic*) are not part of the reduced Qt4 tree.
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
QTB=${TOARU_QTBUILD:?set TOARU_QTBUILD to the built Qt 4.4.3 for ToaruOS}
QVIEW=${QVIEW:-/abc/qt-headers/qview}
CMM=$(cd "$QVIEW/../cmm" && pwd)
UTILS=$(cd "$QVIEW/../utils" && pwd)
GRAM=$(cd "$QVIEW/../gram" && pwd)
CMFB=$HERE/cmfb
OUT=${OUT:-$HERE/tests/build}
SRC=$(cd "$QVIEW/.." && pwd)
GCC="$HERE/hybrid/toaru-gcc"
GXX="$HERE/hybrid/toaru-gxx"
mkdir -p "$OUT"
INC="-I $QTB/include -I $QTB/include/QtCore -I $QTB/include/QtGui -I $QVIEW -I $UTILS -I $GRAM -I $CMM -I $CMFB -I $OUT"
DEF="-DUSE_CMM -DUSE_AREA -DUSE_FILES -DUSE_GREP -DUSE_CMFB -DQT_NO_QWS_MULTIPROCESS -DQT_STL"

# cmfb backend (the QWS screen, keyboard and mouse over cmfb.h)
"$QTB/bin/moc" $INC "$CMFB/cmfb-qws.cpp" -o "$OUT/cmfb-qws.moc"
"$GXX" -std=gnu++11 $DEF $INC -c "$CMFB/cmfb-qws.cpp" -o "$OUT/cmfb-qws.o"
"$GCC" $DEF $INC -c "$CMFB/cmfb-mem.c" -o "$OUT/cmfb-mem.o"

# qview sources and their moc files
QV="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import qt-import area files grep"
for f in $QV; do
   "$GXX" -std=gnu++11 $DEF $INC -c "$QVIEW/$f.cc" -o "$OUT/$f.o"
done
for f in view edit tree prop info area files grep; do
   "$QTB/bin/moc" $DEF $INC "$QVIEW/$f.h" -o "$OUT/moc_$f.cpp"
   "$GXX" -std=gnu++11 $DEF $INC -c "$OUT/moc_$f.cpp" -o "$OUT/moc_$f.o"
done

# utils (strings, text output, errors) and the compiler core qview links
for f in conv str inf textio envio; do
   "$GXX" -std=gnu++11 $DEF $INC -c "$UTILS/$f.cc" -o "$OUT/u_$f.o"
done
CMM_SRC="cmm_data.cpp cmm_lexer.cpp cmm_parser.cpp cmm_product.cpp cmm_decl.cc cmm-front.cc \
   comp.cc comp-passes.cc comp-lower.cc cmm-classes.cc lower-lifetime.cc cmm-passes.cc \
   sem-types.cc dump.cc qt-comp.cc c2cpp.cc cpp-common.cc cpp-lib.cc instr-asm.cc \
   instr-asm-class.cc instr-asm-data.cc instr-asm-stat.cc instr-pasm.cc"
for f in $CMM_SRC; do
   "$GXX" -std=gnu++11 $DEF $INC -c "$CMM/$f" -o "$OUT/cmm_$(basename "$f").o"
done
"$GXX" -std=gnu++11 $DEF $INC -c "$CMM/cminirt-host.cc" -o "$OUT/cminirt-host.o"

# pasm (the compiler core prints PASM; the asm/ library is C)
for f in pasmlib code def expr inst key oth asmlist; do
   "$GCC" $DEF -I"$QVIEW/../asm" -c "$QVIEW/../asm/$f.c" -o "$OUT/asm_$f.o"
done

"$GXX" -std=gnu++11 $DEF $INC -c "$HERE/compat/qtdnotify-stub.cpp" -o "$OUT/qtdnotify-stub.o"
"$GXX" -std=gnu++11 $DEF $INC -c "$HERE/compat/qtdriver-stub.cpp" -o "$OUT/qtdriver-stub.o"

"$GXX" "$OUT"/view-main.o "$OUT"/view.o "$OUT"/edit.o "$OUT"/tree.o "$OUT"/prop.o \
       "$OUT"/info.o "$OUT"/opt.o "$OUT"/colorbutton.o "$OUT"/toolbutton.o \
       "$OUT"/code-utils.o "$OUT"/code-tree.o "$OUT"/code-comp.o "$OUT"/code-import.o \
       "$OUT"/qt-import.o "$OUT"/area.o "$OUT"/files.o "$OUT"/grep.o \
       "$OUT"/moc_*.o "$OUT"/u_*.o "$OUT"/cmm_*.o "$OUT"/asm_*.o "$OUT"/cminirt-host.o \
       "$OUT"/cmfb-qws.o "$OUT"/cmfb-mem.o "$OUT"/qtdnotify-stub.o "$OUT"/qtdriver-stub.o \
       -L"$QTB/lib" -lQtGui -lQtCore -lm -o "$OUT/qview-toaru"
echo "built: $OUT/qview-toaru"
