#!/bin/bash
# build-qview.sh - qview (Qt4 branch) for ToaruOS with the hybrid toolchain.
#
#   TOARU_QTBUILD=_build/qt-toaru     static Qt 4.4.3 (bin/moc, include/, lib/)
#   TOARU_SRC=_build/toaru-src        ToaruOS sources (src/lib/{yutani,pex,hashmap,list}.c)
#   QVIEW=...                         qview sources (default ../../qview of this repository)
#   OUT=...                           default qt4-toaru/tests/build
#   BACKEND=yutani|mem                default yutani (a window of the ToaruOS desktop)
#
# The Qt5-only parts are off (no USE_QT5, DBUS, XLIB, QT_IMPORT - QUiLoader is in
# QtUiTools, which this Qt4 build has no); the compiler integration (USE_CMM) links the
# sources of ../cmm (cmm/compiler-sources.txt), as ../build-qedit.sh does.
#
# Result: $OUT/qview-toaru.bin
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
QTB=${TOARU_QTBUILD:?set TOARU_QTBUILD to the built Qt 4.4.3 for ToaruOS}
QVIEW=${QVIEW:-$HERE/../qview}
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
INC="-I $QTB/include -I $QTB/include/QtCore -I $QTB/include/QtGui -I $QVIEW -I $UTILS -I $QVIEW/../gram -I $CMM -I $QVIEW/../cminirt -I $HERE/cmfb -I $OUT"
# ffi.h of cminirt has no extern "C", the stub compat/toaru-ffi-stub.c is C
mkdir -p "$OUT/ffi"
printf 'extern "C" {\n#include "%s"\n}\n' "$(cd "$QVIEW/../cminirt/include" && pwd)/ffi.h" > "$OUT/ffi/ffi.h"
FFI="-I $OUT/ffi"
DEF="-DUSE_QT4 -DUSE_CMM -DUSE_AREA -DUSE_FILES -DUSE_CMFB -DQT_NO_QWS_MULTIPROCESS -DQT_STL"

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
QV="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import area files"
for f in $QV; do
   "$GXX" -std=gnu++11 $DEF $INC -c "$QVIEW/$f.cc" -o "$OUT/$f.o"
done
for f in view edit tree prop info area files; do
   "$QTB/bin/moc" $DEF $INC "$QVIEW/$f.h" -o "$OUT/moc_$f.cpp"
   "$GXX" -std=gnu++11 $DEF $INC -c "$OUT/moc_$f.cpp" -o "$OUT/moc_$f.o"
done

# utils (strings, text output, errors) and the compiler core qview links
for f in conv str inf textio envio; do
   "$GXX" -std=gnu++11 $DEF $INC -c "$UTILS/$f.cc" -o "$OUT/u_$f.o"
done
CMM_SRC=$(grep -v '^#' "$CMM/compiler-sources.txt")
export GXX DEF INC FFI CMM OUT
echo "$CMM_SRC" | xargs -P "${JOBS:-4}" -I{} sh -c '"$GXX" -std=gnu++11 $DEF $INC $FFI -c "$CMM/$1" -o "$OUT/cmm_$1.o"' sh {}
"$GXX" -std=gnu++11 $DEF $INC -c "$CMM/cminirt-host.cc" -o "$OUT/cminirt-host.o"
"$GCC" $DEF $INC -c "$HERE/compat/toaru-ffi-stub.c" -o "$OUT/ffi-stub.o"
"$GCC" $DEF $INC -c "$QVIEW/../cminirt/cminirt.c" -o "$OUT/cminirt.o"

# pasm (the compiler core prints PASM; the asm/ library is C)
for f in pasmlib code def expr inst key oth asmlist; do
   "$GCC" $DEF -I"$ASM" -c "$ASM/$f.c" -o "$OUT/asm_$f.o"
done

"$LINK" -std=gnu++11 $RPATH "$OUT"/view-main.o "$OUT"/view.o "$OUT"/edit.o "$OUT"/tree.o \
       "$OUT"/prop.o "$OUT"/info.o "$OUT"/opt.o "$OUT"/colorbutton.o "$OUT"/toolbutton.o \
       "$OUT"/code-utils.o "$OUT"/code-tree.o "$OUT"/code-comp.o "$OUT"/code-import.o \
       "$OUT"/area.o "$OUT"/files.o "$OUT"/moc_*.o \
       "$OUT"/u_*.o "$OUT"/cmm_*.o "$OUT"/asm_*.o "$OUT"/cminirt-host.o "$OUT"/ffi-stub.o "$OUT"/cminirt.o "$OUT"/cmfb-qws.o \
       $BACKEND_OBJS -L"$QTB/lib" -lQtGui -lQtCore -lm -o "$OUT/qview-toaru.bin"
echo "built: $OUT/qview-toaru.bin ($BACKEND backend)"
