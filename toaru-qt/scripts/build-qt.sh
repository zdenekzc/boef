#!/bin/bash
# build-qt.sh - Qt 4.4.3 (Embedded/QWS, static) for ToaruOS with the hybrid compiler:
# the host gcc/g++ compiles, the target libc/libstdc++ and the ToaruOS sysroot come from
# the flat sysroot (scripts/make-sysroot.sh).
#
#   QT_SRC=/abc/qt-headers/_import/qt-embedded-linux-opensource-src-4.4.3
#   QTB=$PWD/_build/qt-toaru              (shadow build; configure/make files live here)
#   TOARU_SYSROOT=... TOARU_GCC_LOCAL=... TOARU_QT_BIN=...
#   JOBS=4 sh build-qt.sh
#
# The linux QWS drivers are disabled by configure (-no-gfx-linuxfb, -no-kbd-tty, ...),
# so the generated Makefiles contain no linux/fb.h or sys/kd.h sources.  Two source
# patches are applied once: zlib visibility off and the event dispatcher's wake-up pipe
# drain (fcntl O_NONBLOCK is a no-op in ToaruOS).
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
QT_SRC=${QT_SRC:-/abc/qt-headers/_import/qt-embedded-linux-opensource-src-4.4.3}
QTB=${QTB:-$HERE/../_build/qt-toaru}
TC=${TOARU_GCC_LOCAL:-/abc/tiny/_library/gcc_local}
SF=${TOARU_SYSROOT:?set TOARU_SYSROOT to the flat ToaruOS sysroot}
export TOARU_QT_BIN=${TOARU_QT_BIN:-$HERE/hybrid}
export TOARU_GCC_LOCAL="$TC" TOARU_SYSROOT="$SF"
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
export LD_LIBRARY_PATH=$TC/x86_64-pc-linux-gnu/x86_64-pc-toaru/lib:$TC/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

[ -d "$QT_SRC" ] || { echo "missing Qt source tree: $QT_SRC"; exit 1; }
[ -f "$SF/libc.a" ] || { echo "missing $SF/libc.a (run make-sysroot.sh)"; exit 1; }

# the mkspec (linux-toaru-g++) uses TOARU_QT_BIN/toaru-gcc and toaru-gxx
mkdir -p "$QT_SRC/mkspecs/qws/linux-toaru-g++"
cp "$HERE/mkspec/qmake.conf" "$HERE/mkspec/qplatformdefs.h" "$QT_SRC/mkspecs/qws/linux-toaru-g++/"

apply()   # patch file
{
   if patch -p1 -N -s -d "$QT_SRC" --dry-run < "$1" > /dev/null 2>&1
   then patch -p1 -N -s -d "$QT_SRC" < "$1" && echo "patched: $(basename "$1")"
   else echo "already applied: $(basename "$1")"
   fi
}
apply "$HERE/patches/zlib.q_zexport.patch"
apply "$HERE/patches/qeventdispatcher_unix.pipe-drain.patch"
apply "$HERE/patches/qapplication_qws.data-dir.patch"
apply "$HERE/patches/qfileinfogatherer.nothread.patch"

mkdir -p "$QTB"
cd "$QTB"
if [ ! -f Makefile ]; then
   "$QT_SRC/configure" -embedded toaru -confirm-license -static -release -fast \
      -no-qt3support -no-webkit -no-phonon -no-phonon-backend -no-svg -no-xmlpatterns \
      -no-opengl -no-openssl -no-dbus -no-nis -no-cups -no-iconv -no-glib \
      -no-accessibility -no-freetype -qt-zlib -no-libtiff -no-libmng -no-libjpeg \
      -qt-libpng -no-gif -no-mmx -no-3dnow -no-sse -no-sse2 -nomake examples \
      -nomake demos -nomake tools -nomake docs -depths 32 \
      -D QT_NO_QWS_MULTIPROCESS \
      -no-gfx-linuxfb -no-gfx-multiscreen -no-kbd-tty -no-mouse-pc -no-mouse-linuxtp \
      -prefix "$QTB/install" > configure.log 2>&1 || { tail -20 configure.log; exit 1; }
fi
# host tools first (the QtGui build runs uic)
make -j"$JOBS" sub-moc sub-rcc sub-uic > make-tools.log 2>&1
make -j"$JOBS" sub-corelib sub-gui > make-libs.log 2>&1
[ -f lib/libQtCore.a ] && [ -f lib/libQtGui.a ] || { echo "Qt build failed (see $QTB/make-libs.log)"; exit 1; }
echo "Qt: $QTB/lib/libQtCore.a $QTB/lib/libQtGui.a"
