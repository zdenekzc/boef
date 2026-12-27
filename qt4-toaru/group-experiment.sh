#!/bin/sh
# group-experiment.sh - an experiment (docs/app-dcl.md, "The sources of Qt 4 in one run"): one run
# of cmm --dcl --dcl-shared for a group of sources of Qt 4.4.3 for ToaruOS; the names of the
# sources (as in cmm-sources.txt, C++ sources of one module, not moc/ rcc/ 3rdparty/) on the input.
# The objects are not the ones of the build (build-cmm-classes.sh); needs its _build/qt4-toaru
# (the outputs of moc, predef.h).
#   sh qt4-toaru/group-experiment.sh corelib|gui OUTDIR [JOBS] < LIST
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
OUT=$TOP/_build/qt4-toaru
GCC_LOCAL=${TOARU_GCC_LOCAL:-/abc/tiny/_build/gcc_local}
CXXINC=$GCC_LOCAL/x86_64-pc-toaru/include/c++/10.3.0
mod=$1; out=$2; jobs=${3:-1}
mkdir -p $out
STD="-isystem $CXXINC -isystem $CXXINC/x86_64-pc-toaru -isystem $CXXINC/backward -isystem $GCC_LOCAL/lib/gcc/x86_64-pc-toaru/10.3.0/include -isystem $TOP/toaru-compile/include -isystem $TOP/qt4-toaru/sysroot/include"
OPT="-imacros $OUT/predef.h -isystem $TOP/cminirt/include/cxx-std $STD -D __linux__=1"
defs="-D QT_NO_QWS_MULTIPROCESS -D QT_BUILD_CORE_LIB -D HB_EXPORT=Q_CORE_EXPORT"
[ "$mod" = gui ] && defs=$(grep -o 'defs="-D QT_NO_QWS_MULTIPROCESS -D QT_BUILD_GUI_LIB[^"]*"' $TOP/qt4-toaru/cmm-compile.sh | sed 's/^defs="//; s/"$//')
files=""; mocinc=""
while read rel
do
   files="$files $SRC/src/$rel"
   d=$(dirname $rel)
   case " $mocinc " in *" $OUT/moc/$d "*) ;; *) mocinc="$mocinc -I $OUT/moc/$d" ;; esac
done
$TOP/cmm/cmm.bin --lib-headers --lib-inline $OPT \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE $defs \
   $mocinc --dcl-shared $OUT/include --dcl-shared $SRC/src --dcl-shared $SRC/include --dcl-shared $SRC/mkspecs \
   -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui \
   -I $SRC/src/$mod -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \
   -I $SRC/src/gui/dialogs -I $SRC/src/plugins/codecs/cn -I $SRC/src/plugins/codecs/jp -I $SRC/src/plugins/codecs/kr -I $SRC/src/plugins/codecs/tw -I $SRC/include/QtNetwork -I $SRC/include -I $SRC/mkspecs/qws/linux-toaru-g++ \
   --dcl $out/group.dcl --dcl-full --dcl-dir $out --dcl-jobs $jobs $files
