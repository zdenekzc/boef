#!/bin/sh
# cmm-compile.sh path/file.cpp outdir - compile one source of Qt 4.4.3 (path under src/) by cmm:
#   the headers are library headers (--lib-headers: declarations only, layout and symbols of
#   g++), the functions of the source are compiled by the pasm backend to outdir/file.o
# CMM: another cmm.bin (absolute path). CMM_WRAP: a command put before cmm.bin (a debugger: CMM_WRAP="gdb -q -batch -ex run -ex bt --args").
# Needs the reference build (sh build-ref.sh) - it holds the generated headers.

TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=$TOP/_library/qt4-cmm
REF=$TOP/_build/qt4/ref
f=$SRC/src/$1
out=$2
case $1 in
   /*)        f=$1; mod=${CMM_MOD:-corelib}; defs="-D QT_BUILD_CORE_LIB" ;;   # a test file outside of Qt
   corelib/*) mod=corelib; defs="-D QT_BUILD_CORE_LIB -D HB_EXPORT=Q_CORE_EXPORT" ;;
   *)         mod=gui;     defs="-D QT_BUILD_GUI_LIB -D QT_RASTER_IMAGEENGINE -D QT_RASTER_PAINTENGINE -D QT_NO_FONTCONFIG -D QT_NO_FREETYPE -D QT_NO_OPENTYPE -D QT_NO_STYLE_MAC -D QT_NO_STYLE_WINDOWSVISTA -D QT_NO_STYLE_WINDOWSXP -D QT_NO_STYLE_WINDOWSCE -D QT_NO_STYLE_WINDOWSMOBILE -D Q_INTERNAL_QAPP_SRC -D QT_CORE_LIB" ;;
esac
name=$(basename $f .cpp)
mkdir -p $out
rm -f $out/$name.o
cd $(dirname $f) || exit 2
timeout ${CMM_TIMEOUT:-300} $CMM_WRAP ${CMM:-$TOP/cmm/cmm.bin} --lib-headers --mangle=itanium $CMM_OPTIONS --pasm $out/$name.asm \
   -D _REENTRANT -D QT_NO_QWS_MULTIPROCESS -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE $defs \
   -I $SRC/mkspecs/qws/linux-x86_64-g++ -I $SRC/src/$mod -I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui \
   -I $REF/src/$mod/global -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \
   -I $SRC/src/gui/dialogs -I $REF/src/$mod/.moc/release-static-emb-x86_64 -I $REF/src/$mod/.uic/release-static-emb-x86_64 \
   -I $REF/src/$mod $f > $out/$name.log 2>&1
[ -f $out/$name.o ]
