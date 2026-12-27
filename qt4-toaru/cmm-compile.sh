#!/bin/sh
# cmm --pasm compilation of one source of Qt 4.4.3 Embedded (QWS) for ToaruOS: the headers of
# ToaruOS (sysroot/include: its libc with the additions of the port), the headers of the
# libstdc++ of the cross gcc for ToaruOS (TOARU_GCC_LOCAL), the configuration of config/.
# (From ../qt4-x11/cmm-compile.sh.)
# Usage: sh qt4-toaru/cmm-compile.sh corelib/kernel/qobject.cpp [OUTDIR]
#   QT_ISA=arm64: for ToaruOS of aarch64 (cmm --arm64, GNU as => OUTDIR, default
#   _build/qt4-toaru/cmm-arm64; the predefined macros with __aarch64__ in the place of x86_64)

set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
OUT=$TOP/_build/qt4-toaru
GCC_LOCAL=${TOARU_GCC_LOCAL:-/abc/tiny/_build/gcc_local}
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
UIC=${UIC:-$TOOLS/uic}
RCC=${RCC:-$TOOLS/rcc}
CMM_OPTIONS=${CMM_OPTIONS:-}
LIB_INLINE=${LIB_INLINE:---lib-inline}
CMM_WRAP=${CMM_WRAP:-}
QT_INC=${QT_INC:--I}   # -isystem: the headers of Qt are library headers (inline functions compiled on demand)
# the predefined macros of the cross g++ (asked once) and the directories of its headers
CXXINC=$GCC_LOCAL/x86_64-pc-toaru/include/c++/10.3.0
[ -d "$CXXINC" ] || { echo "missing the libstdc++ of the cross gcc for ToaruOS: $CXXINC (set TOARU_GCC_LOCAL)"; exit 2; }
mkdir -p "$OUT"
if [ ! -s "$OUT/predef.h" ]
then
   "$GCC_LOCAL/bin/x86_64-pc-toaru-g++" --sysroot="$TOP/qt4-toaru/sysroot" -std=gnu++98 -dM -E -x c++ /dev/null 2> /dev/null |
      grep -v ' __cplusplus \| __STDC__ \|__has_include' > "$OUT/predef.$$.h"
   [ -s "$OUT/predef.$$.h" ] || { echo "no predefined macros from the cross g++"; exit 2; }
   mv -f "$OUT/predef.$$.h" "$OUT/predef.h"
fi
PREDEF=$OUT/predef.h
QT_ISA=${QT_ISA:-x86_64}
if [ "$QT_ISA" = arm64 ]
then
   # (the macros of the processor: those of x86_64 out, __aarch64__ in; long double is double for cmm)
   PREDEF=$OUT/predef-arm64.h
   if [ ! -s "$PREDEF" ] || [ "$OUT/predef.h" -nt "$PREDEF" ]
   then
      grep -v -E '^#define (__MMX__|__MMX_WITH_SSE__|__SSE[0-9_A-Z]*__|__amd64|__amd64__|__x86_64|__x86_64__|__k8|__k8__|__SEG_FS|__SEG_GS|__code_model_small__|__FXSR__) ' "$OUT/predef.h" > "$PREDEF.$$"
      printf '#define __aarch64__ 1\n#define __AARCH64EL__ 1\n' >> "$PREDEF.$$"
      mv -f "$PREDEF.$$" "$PREDEF"
   fi
fi
# (toaru-compile/include before the headers of the port: its _cheader.h - __redirect (stat,
#  __statns) as cmm reads it - and its syscall.h without inline assembly)
STD="-isystem $CXXINC -isystem $CXXINC/x86_64-pc-toaru -isystem $CXXINC/backward -isystem $GCC_LOCAL/lib/gcc/x86_64-pc-toaru/10.3.0/include -isystem $TOP/toaru-compile/include -isystem $TOP/qt4-toaru/sysroot/include"
CMM_OPTIONS="$CMM_OPTIONS -imacros $PREDEF -isystem $TOP/cminirt/include/cxx-std $STD -D __linux__=1"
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
      [ -f "$f" ] && [ "$f" -nt "$SRC/src/$mh" ] && [ "$f" -nt "$OUT/include/QtCore/qconfig.h" ] || "$MOC" -DQT_NO_QWS_MULTIPROCESS -I "$OUT/include" -I "$OUT/include/QtCore" -I "$OUT/include/QtGui" -I "$SRC/src/$(dirname "$rel")" "$SRC/src/$mh" -o "$f" || exit 2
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
if [ "$QT_ISA" = arm64 ]; then out=${2:-$OUT/cmm-arm64}; else out=${2:-$OUT/cmm}; fi
# (3rdparty/zlib, 3rdparty/libpng: parts of QtGui; 3rdparty/harfbuzz, plugins/codecs: of QtCore)
case $rel in 3rdparty/zlib/*|3rdparty/libpng/*) mod=gui ;; esac
[ "$mod" = gui ] || mod=corelib
defs="-D QT_NO_QWS_MULTIPROCESS -D QT_BUILD_CORE_LIB -D HB_EXPORT=Q_CORE_EXPORT"
[ "$mod" = gui ] && defs="-D QT_NO_QWS_MULTIPROCESS -D QT_BUILD_GUI_LIB -D PNG_NO_ASSEMBLER_CODE -D QT_RASTER_IMAGEENGINE -D QT_RASTER_PAINTENGINE -D QT_NO_FONTCONFIG -D QT_NO_FREETYPE -D QT_NO_OPENTYPE -D QT_NO_STYLE_MAC -D QT_NO_STYLE_WINDOWSVISTA -D QT_NO_STYLE_WINDOWSXP -D QT_NO_STYLE_WINDOWSCE -D QT_NO_STYLE_WINDOWSMOBILE -D Q_INTERNAL_QAPP_SRC -D QT_NETWORK_LIB -D QT_CORE_LIB"

sh "$TOP/qt4-toaru/setup.sh" || exit 2
mkdir -p "$out"
rm -f "$out/$name.o"

# Generate the moc sources included by this translation unit. The generated
# sources are read by cmm from a shadow directory, not compiled by a host C++ compiler.
dir=$(dirname "$rel")
mocdir=$OUT/moc/$dir
mkdir -p "$mocdir"
# moc reads qconfig.h (a class under #ifndef QT_NO_PRINTER has no code of moc); its output is
# made again when the configuration is newer
# (the defines of the configuration that the headers test: the private slots of QWSServer are
#  under #ifndef QT_NO_QWS_MULTIPROCESS)
MOC_INC="-DQT_NO_QWS_MULTIPROCESS -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $(dirname "$f")"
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
# zlib 1.2.3 defines its functions in the old style of C: a copy with the types in the
# parameter lists (kr2ansi.py), read with the directory of the original for #include "..."
case $rel in
   3rdparty/zlib/*.c)
      mkdir -p "$OUT/kr"
      python3 "$TOP/qt4-toaru/kr2ansi.py" "$f" "$OUT/kr/$(basename "$f")" || exit 2
      COPY_INC="-I $(dirname "$f")"
      defs="$defs -D STDC"   # (zconf.h: the compiler knows prototypes; the tables of trees.h)
      f=$OUT/kr/$(basename "$f") ;;
esac
cd "$(dirname "$f")" || exit 2
GEN="--pasm $out/$name.asm"
[ "$QT_ISA" = arm64 ] && GEN="--arm64 $out/$name.s"
$CMM_WRAP ${CMM:-$TOP/cmm/cmm.bin} --lib-headers $LIB_INLINE $CMM_OPTIONS $GEN \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE $defs \
   $COPY_INC -I $OUT/moc/$dir $MOC_SRC_DIR $QT_INC $OUT/include $QT_INC $OUT/include/QtCore $QT_INC $OUT/include/QtGui \
   -I $SRC/src/$mod -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \
   -I $SRC/src/gui/dialogs -I $SRC/src/plugins/codecs/cn -I $SRC/src/plugins/codecs/jp -I $SRC/src/plugins/codecs/kr -I $SRC/src/plugins/codecs/tw -I $SRC/include/QtNetwork -I $SRC/include -I $SRC/mkspecs/qws/linux-toaru-g++ "$f" > "$out/$name.log" 2>&1
if [ "$QT_ISA" = arm64 ]
then
   [ -s "$out/$name.s" ] && ! grep -q -a ' error: \|^error: ' "$out/$name.log" &&
      aarch64-linux-gnu-as -o "$out/$name.o" "$out/$name.s" 2>> "$out/$name.log" || { rm -f "$out/$name.o"; exit 1; }
fi
[ -f "$out/$name.o" ]
