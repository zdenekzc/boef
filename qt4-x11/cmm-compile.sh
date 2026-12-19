#!/bin/sh
# Pure cmm --pasm compilation of one Qt 4.4.3 X11 source (no g++ objects).
# Usage: sh qt4-x11/cmm-compile.sh corelib/kernel/qobject.cpp

set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_X11_SRC:-$TOP/_build/qt4-x11-src}
OUT=$TOP/_build/qt4-x11
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
UIC=${UIC:-$TOOLS/uic}
RCC=${RCC:-$TOOLS/rcc}
CMM_OPTIONS=${CMM_OPTIONS:-}
LIB_INLINE=${LIB_INLINE:---lib-inline}
CMM_WRAP=${CMM_WRAP:-}
QT_INC=${QT_INC:--I}   # -isystem: the headers of Qt are library headers (inline functions compiled on demand)
# REAL=1 (default): the headers of C and of libstdc++ of the system, as in ../qview/build-cmm-real.sh
# (../cmm/host/host.sh); REAL=0: the small replacement headers of ../cmm/include (they lack
# R_OK, NSIG, struct stat, select, ...)
if [ "${REAL:-1}" = 1 ]
then
   HOST_GXX=${HOST_GXX:-}
   . "$TOP/cmm/host/host.sh"
   mkdir -p "$OUT"
   host_probe "$OUT/predef.$$.h"        # (sets STD; a file of its own for every process)
   mv -f "$OUT/predef.$$.h" "$OUT/predef.h"
   CMM_OPTIONS="$CMM_OPTIONS -imacros $OUT/predef.h -isystem $TOP/cminirt/include/cxx-std $STD"
fi
rel=$1
f=$SRC/src/$rel
# moc/gui/kernel/moc_qwidget.cpp: the output of moc for gui/kernel/qwidget.h, a source of its
# own (a header with Q_OBJECT whose moc file no source includes; build-cmm-classes.sh lists them).
# It is generated into a shadow directory and compiled as a source of the directory of the header.
# (moc gets the include directories: Q_INTERFACES of a plugin header names an interface that
# another header declares.)
case $rel in
   moc/*)
      rel=${rel#moc/}
      mh=$(dirname "$rel")/$(basename "$rel" .cpp | sed 's/^moc_//').h
      mkdir -p "$OUT/mocsrc/$(dirname "$rel")"
      f=$OUT/mocsrc/$rel
      [ -f "$f" ] && [ "$f" -nt "$SRC/src/$mh" ] && [ "$f" -nt "$OUT/include/QtCore/qconfig.h" ] || "$MOC" -I "$OUT/include" -I "$OUT/include/QtCore" -I "$OUT/include/QtGui" -I "$SRC/src/$(dirname "$rel")" "$SRC/src/$mh" -o "$f" || exit 2
      MOC_SRC_DIR="-I $SRC/src/$(dirname "$rel")" ;;
   # rcc/gui/styles/qrc_qstyle.cpp: the output of rcc for gui/styles/qstyle.qrc (the images of the
   # styles; qInitResources_qstyle of Q_INIT_RESOURCE (qstyle) in qapplication.cpp), generated
   # into a shadow directory as the output of moc
   rcc/*)
      rel=${rel#rcc/}
      rn=$(basename "$rel" .cpp | sed 's/^qrc_//')
      mkdir -p "$OUT/rccsrc/$(dirname "$rel")"
      f=$OUT/rccsrc/$rel
      [ -f "$f" ] && [ "$f" -nt "$SRC/src/$(dirname "$rel")/$rn.qrc" ] || "$RCC" -name "$rn" "$SRC/src/$(dirname "$rel")/$rn.qrc" -o "$f" || exit 2
      MOC_SRC_DIR="-I $SRC/src/$(dirname "$rel")" ;;
   *) MOC_SRC_DIR="" ;;
esac
mod=${rel%%/*}
name=$(basename "$f" .cpp)
name=${name%.c}   # (a source of C: gui/painting/qgrayraster.c => qgrayraster.o)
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
# moc reads qconfig.h (a class under #ifndef QT_NO_PRINTER has no code of moc); its output is
# made again when the configuration is newer
MOC_INC="-I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $(dirname "$f")"
CONF=$OUT/include/QtCore/qconfig.h
for inc in $(grep -E '^#[[:space:]]*include[[:space:]]+[<"](moc_[^">]+\.cpp|[^">]+\.moc)[">]' "$f" | sed 's/.*[<"]\([^">]*\)[">].*/\1/')
do
   case $inc in
      moc_*.cpp)
         base=${inc#moc_}; header=$(dirname "$f")/${base%.cpp}.h
         [ -f "$mocdir/$inc" ] && [ "$mocdir/$inc" -nt "$CONF" ] || "$MOC" $MOC_INC "$header" -o "$mocdir/$inc" || exit 2 ;;
      *.moc)
         [ -f "$mocdir/$inc" ] && [ "$mocdir/$inc" -nt "$CONF" ] || "$MOC" $MOC_INC "$f" -o "$mocdir/$inc" || exit 2 ;;
   esac
done
for inc in $(grep -E '^#[[:space:]]*include[[:space:]]+[<"]ui_[^">]+\.h[">]' "$f" | sed 's/.*[<"]\(ui_[^">]*\.h\)[">].*/\1/')
do
   base=${inc#ui_}; form=$(dirname "$f")/${base%.h}.ui
   # (ui_qfiledialog_wince.h is included under #if defined(Q_OS_WINCE): no such form here)
   [ -f "$form" ] || continue
   [ -f "$mocdir/$inc" ] || "$UIC" "$form" -o "$mocdir/$inc" || exit 2
done

# CMM_SRC_COPY=DIR: the source is read from DIR/REL when that copy exists (problem.sh: the
# sources that fail, copied aside - they can be cut down or changed without touching the tree
# of Qt); the directory of the original stays the first one for #include "..."
COPY_INC=
if [ -n "${CMM_SRC_COPY:-}" ] && [ -f "$CMM_SRC_COPY/$rel" ]
then
   COPY_INC="-I $(dirname "$f")"
   f=$CMM_SRC_COPY/$rel
fi
cd "$(dirname "$f")" || exit 2
$CMM_WRAP ${CMM:-$TOP/cmm/cmm.bin} --lib-headers $LIB_INLINE --mangle=itanium $CMM_OPTIONS --pasm "$out/$name.asm" \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE $defs \
   $COPY_INC -I $OUT/moc/$dir $MOC_SRC_DIR $QT_INC $OUT/include $QT_INC $OUT/include/QtCore $QT_INC $OUT/include/QtGui \
   -I $SRC/src/$mod -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \
   -I $SRC/src/gui/dialogs -I $SRC/mkspecs/linux-g++ -I $OUT/x11inc "$f" > "$out/$name.log" 2>&1
[ -f "$out/$name.o" ]
