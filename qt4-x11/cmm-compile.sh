#!/bin/sh
# Pure cmm --pasm compilation of one Qt 4.4.3 X11 source (no g++ objects).
# Usage: sh qt4-x11/cmm-compile.sh corelib/kernel/qobject.cpp

set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=$TOP/_library/qt4-x11-cmm
OUT=$TOP/_build/qt4-x11
MOC=${MOC:-/abc/qt-headers/_build/qt4/ref/bin/moc}
UIC=${UIC:-/abc/qt-headers/_build/qt4/ref/bin/uic}
CMM_OPTIONS=${CMM_OPTIONS:-}
LIB_INLINE=${LIB_INLINE:---lib-inline}
CMM_WRAP=${CMM_WRAP:-}
rel=$1
f=$SRC/src/$rel
mod=${rel%%/*}
name=$(basename "$f" .cpp)
out=${2:-$OUT/cmm}
[ "$mod" = gui ] || mod=corelib
defs="-D QT_BUILD_CORE_LIB"
[ "$mod" = gui ] && defs="-D QT_BUILD_GUI_LIB -D QT_RASTER_IMAGEENGINE -D QT_RASTER_PAINTENGINE -D Q_INTERNAL_QAPP_SRC -D QT_CORE_LIB"

sh "$TOP/qt4-x11/setup.sh" || exit 2
mkdir -p "$out"
rm -f "$out/$name.o"

# Generate the moc sources included by this translation unit. The generated
# sources are read by cmm from a shadow directory, not compiled by a host C++ compiler.
dir=$(dirname "$rel")
mocdir=$OUT/moc/$dir
mkdir -p "$mocdir"
for inc in $(grep -E '^#[[:space:]]*include[[:space:]]+"(moc_[^"]+\.cpp|[^"]+\.moc)"' "$f" | sed 's/.*"\([^"]*\)".*/\1/')
do
   case $inc in
      moc_*.cpp)
         base=${inc#moc_}; header=$(dirname "$f")/${base%.cpp}.h
         [ -f "$mocdir/$inc" ] || "$MOC" "$header" -o "$mocdir/$inc" || exit 2 ;;
      *.moc)
         [ -f "$mocdir/$inc" ] || "$MOC" "$f" -o "$mocdir/$inc" || exit 2 ;;
   esac
done
for inc in $(grep -E '^#[[:space:]]*include[[:space:]]+[<"]ui_[^">]+\.h[">]' "$f" | sed 's/.*[<"]\(ui_[^">]*\.h\)[">].*/\1/')
do
   base=${inc#ui_}; form=$(dirname "$f")/${base%.h}.ui
   [ -f "$mocdir/$inc" ] || "$UIC" "$form" -o "$mocdir/$inc" || exit 2
done

cd "$(dirname "$f")" || exit 2
$CMM_WRAP ${CMM:-$TOP/cmm/cmm.bin} --lib-headers $LIB_INLINE --mangle=itanium $CMM_OPTIONS --pasm "$out/$name.asm" \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE $defs \
   -I $OUT/moc/$dir -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui \
   -I $SRC/src/$mod -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \
   -I $SRC/src/gui/dialogs -I $SRC/mkspecs/linux-g++ -I $OUT/x11inc "$f" > "$out/$name.log" 2>&1
[ -f "$out/$name.o" ]
