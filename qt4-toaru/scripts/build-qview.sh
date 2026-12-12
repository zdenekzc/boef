#!/bin/bash
# build-qview.sh - qview (Qt4 branch) for ToaruOS with the hybrid toolchain.
#
#   TOARU_QTBUILD=_build/qt-toaru     static Qt 4.4.3 (bin/moc, include/, lib/)
#   TOARU_SRC=_build/toaru-src        ToaruOS sources (src/lib/{yutani,pex,hashmap,list}.c)
#   QVIEW=/abc/qt-headers/qview       qview sources (patches/qview-qt4-toaru.patch applied)
#   OUT=...                           default qt4-toaru/tests/build
#   BACKEND=yutani|mem                default yutani (a window of the ToaruOS desktop)
#
# The Qt5-only parts are off (no USE_QT5, DBUS, XLIB, QT_IMPORT - QUiLoader is in
# QtUiTools, which this Qt4 build has no); the compiler integration (USE_CMM) uses the
# sources that exist in the reduced Qt4 tree (comp, qt-comp, c2cpp, parser/product/
# lexer); the removed backends c2c*/c2py*/basic* are not referenced.
#
# Result: $OUT/qview-toaru.bin
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
QTB=${TOARU_QTBUILD:?set TOARU_QTBUILD to the built Qt 4.4.3 for ToaruOS}
QVIEW=${QVIEW:-/abc/qt-headers/qview}
SRC=${TOARU_SRC:?set TOARU_SRC to the extracted ToaruOS sources (src/lib)}
CMM=$QVIEW/../cmm
UTILS=$QVIEW/../utils
ASM=$QVIEW/../asm
OUT=${OUT:-$HERE/tests/build}
BACKEND=${BACKEND:-yutani}
LINK="$HERE/hybrid/toaru-gxx"
RPATH=""
GCC="$HERE/hybrid/toaru-gcc"
GXX="$HERE/hybrid/toaru-gxx"
mkdir -p "$OUT"
INC="-I $QTB/include -I $QTB/include/QtCore -I $QTB/include/QtGui -I $QVIEW -I $UTILS -I $QVIEW/../gram -I $CMM -I $HERE/cmfb -I $OUT"
DEF="-DUSE_CMM -DUSE_AREA -DUSE_FILES -DUSE_GREP -DUSE_CMFB -DQT_NO_QWS_MULTIPROCESS -DQT_STL"

# qview needs the Qt4/ToaruOS edits (setToolTipsVisible, QUiLoader, USE_CMFB)
if ! grep -q USE_CMFB "$QVIEW/view-main.cc"; then
   patch -p1 -N -s -d "$QVIEW/.." < "$HERE/patches/qview-qt4-toaru.patch" \
      || { echo "cannot apply patches/qview-qt4-toaru.patch to $QVIEW"; exit 1; }
fi

# the display backend
case "$BACKEND" in
   yutani)
      # dynamic ToaruOS program: the Yutani client and the decoration library are
      # shared objects (ld.so, dlopen for the decoration theme)
      DYN=${TOARU_SYSROOT:?set TOARU_SYSROOT for the dynamic build}/dyn
      [ -f "$DYN/libc.so" ] || { echo "missing $DYN/libc.so (extract the runtime libraries)"; exit 1; }
      "$GCC" $DEF $INC -c "$HERE/cmfb/cmfb-yutani.c" -o "$OUT/cmfb-yutani.o"
      BACKEND_OBJS="$OUT/cmfb-yutani.o -L$DYN -ltoaru_decorations -ltoaru_yutani"
      LINK="$HERE/hybrid/toaru-gxx-dyn"
      RPATH="-Wl,-rpath-link,$DYN"
      ;;
   mem)
      "$GCC" $DEF $INC -c "$HERE/cmfb/cmfb-mem.c" -o "$OUT/cmfb-mem.o"
      BACKEND_OBJS="$OUT/cmfb-mem.o"
      LINK="$GXX"
      ;;
   *) echo "BACKEND should be yutani or mem"; exit 1 ;;
esac

# cmfb-qws.cpp (the QWS screen driver over the backend)
"$QTB/bin/moc" $INC "$HERE/cmfb/cmfb-qws.cpp" -o "$OUT/cmfb-qws.moc"
"$GXX" -std=gnu++11 $DEF $INC -c "$HERE/cmfb/cmfb-qws.cpp" -o "$OUT/cmfb-qws.o"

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
   "$GCC" $DEF -I"$ASM" -c "$ASM/$f.c" -o "$OUT/asm_$f.o"
done

"$LINK" -std=gnu++11 $RPATH "$OUT"/view-main.o "$OUT"/view.o "$OUT"/edit.o "$OUT"/tree.o \
       "$OUT"/prop.o "$OUT"/info.o "$OUT"/opt.o "$OUT"/colorbutton.o "$OUT"/toolbutton.o \
       "$OUT"/code-utils.o "$OUT"/code-tree.o "$OUT"/code-comp.o "$OUT"/code-import.o \
       "$OUT"/qt-import.o "$OUT"/area.o "$OUT"/files.o "$OUT"/grep.o "$OUT"/moc_*.o \
       "$OUT"/u_*.o "$OUT"/cmm_*.o "$OUT"/asm_*.o "$OUT"/cminirt-host.o "$OUT"/cmfb-qws.o \
       $BACKEND_OBJS -L"$QTB/lib" -lQtGui -lQtCore -lm -o "$OUT/qview-toaru.bin"
echo "built: $OUT/qview-toaru.bin ($BACKEND backend)"
