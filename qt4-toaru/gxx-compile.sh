#!/bin/sh
# gxx-compile.sh REL... - sources of Qt 4.4.3 Embedded compiled for ToaruOS by the g++ of the
# host (the headers of ToaruOS and of its libstdc++, as hybrid/toaru-gxx): _build/qt4-toaru/gxx/
# NAME.o. Only a help: an object of g++ in place of the one of cmm for a source that cmm does
# not compile yet (cmm-classes.txt: FAIL), or while a bug is searched (QT_GXX of build-qedit.sh).
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
OUT=$TOP/_build/qt4-toaru
GCC_LOCAL=${TOARU_GCC_LOCAL:-/abc/tiny/_build/gcc_local}
CXXINC=$GCC_LOCAL/x86_64-pc-toaru/include/c++/10.3.0
HOSTINC=$(gcc -print-file-name=include)
# QT_ISA=arm64: the cross g++ of aarch64 (its own builtin headers) => _build/qt4-toaru/gxx-arm64
GXX=g++; GCC=gcc; GDIR=$OUT/gxx; MFLAGS="-mno-red-zone"
if [ "${QT_ISA:-}" = arm64 ]
then
   GXX=aarch64-linux-gnu-g++; GCC=aarch64-linux-gnu-gcc; GDIR=$OUT/gxx-arm64; MFLAGS=""
   HOSTINC=$(aarch64-linux-gnu-gcc -print-file-name=include)
fi
mkdir -p $GDIR
FLAGS="-nostdinc -isystem $CXXINC -isystem $CXXINC/x86_64-pc-toaru -isystem $TOP/qt4-toaru/sysroot/include -isystem $HOSTINC -D_GLIBCXX_HAVE_FENV_H=1 -fno-pie -fno-pic -fno-stack-protector $MFLAGS -D__toaru__=1 -D__linux__=1 -w -O1"
status=0
for rel in "$@"; do
   mod=${rel%%/*}; dir=$(dirname $rel); name=$(basename $rel .cpp); name=${name%.c}
   case $rel in 3rdparty/zlib/*|3rdparty/libpng/*) mod=gui ;; esac
   [ "$mod" = gui ] || mod=corelib
   defs="-DQT_NO_QWS_MULTIPROCESS -DQT_BUILD_CORE_LIB -DHB_EXPORT=Q_CORE_EXPORT"
   [ "$mod" = gui ] && defs="-DQT_NO_QWS_MULTIPROCESS -DQT_BUILD_GUI_LIB -DPNG_NO_ASSEMBLER_CODE -DQT_RASTER_IMAGEENGINE -DQT_RASTER_PAINTENGINE -DQT_NO_FONTCONFIG -DQT_NO_FREETYPE -DQT_NO_OPENTYPE -DQT_NO_STYLE_MAC -DQT_NO_STYLE_WINDOWSVISTA -DQT_NO_STYLE_WINDOWSXP -DQT_NO_STYLE_WINDOWSCE -DQT_NO_STYLE_WINDOWSMOBILE -DQ_INTERNAL_QAPP_SRC -DQT_NETWORK_LIB -DQT_CORE_LIB"
   case $rel in *.c) cc="$GCC"; std="" ;; *) cc="$GXX"; std="-std=gnu++98 -fpermissive" ;; esac
   (cd $SRC/src/$dir && $cc $FLAGS $std -c -o $GDIR/$name.o \
      -D_REENTRANT -DQT_NO_USING_NAMESPACE -DQT_NO_CAST_TO_ASCII -DQT_ASCII_CAST_WARNINGS -DQT_MOC_COMPAT -DQT_NO_DEBUG -D_LARGEFILE64_SOURCE -D_LARGEFILE_SOURCE $defs \
      -I $OUT/moc/$dir -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $SRC/src/$mod -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng \
      -I $SRC/src/3rdparty/harfbuzz/src -I $SRC/src/gui/dialogs -I $SRC/include/QtNetwork -I $SRC/include -I $SRC/mkspecs/qws/linux-toaru-g++ $SRC/src/$rel 2>&1 | grep -m3 "error")
   if [ -f $GDIR/$name.o ]; then echo "g++ OK   $rel"; else echo "g++ FAIL $rel"; status=1; fi
done
exit $status
