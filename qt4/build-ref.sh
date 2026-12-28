#!/bin/sh
# build-ref.sh - reference build of Qt 4.4.3 for Embedded Linux (QWS) by g++
#
#   The sources are in ../_library/qt4-cmm (unpacked from
#   qt-embedded-linux-opensource-src-4.4.3.tar.gz, https://download.qt.io/archive/qt/4.4/);
#   the X11 package qt-x11-opensource-src-4.4.3 has no frame buffer backend.
#   Result in ../_build/qt4/ref: bin/moc, lib/libQtCore.a, lib/libQtGui.a (static, shadow build).
#
#   Configuration: the simplest one that still gives widgets -
#     QWS in one process (QT_NO_QWS_MULTIPROCESS: no sockets, no shared memory), 32-bit
#     frame buffer only, bitmap fonts (QPF, no FreeType), no OpenGL, SVG, WebKit, Phonon,
#     accessibility, Qt3 support, glib, D-Bus; zlib and libpng from the Qt sources.
#   The compiler is a current g++ in the mode of 2008 (-std=gnu++98 -fpermissive), through
#   wrappers in ../_build/qt4/bin; patches/*.patch fix what even that mode refuses.
#
#   sh build-ref.sh          configure (once) and build
#   TOOLS_ONLY=1 ...         only bin/moc, bin/rcc, bin/uic
#   JOBS=4 sh build-ref.sh   number of parallel jobs (default: number of processors)

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
SRC=$TOP/_library/qt4-cmm
REF=$TOP/_build/qt4/ref
BIN=$TOP/_build/qt4/bin
JOBS=${JOBS:-$(nproc 2> /dev/null || echo 2)}

if [ ! -d $SRC ]
then
   ARCHIVE=$TOP/_import/qt-embedded-linux-opensource-src-4.4.3.tar.gz
   if [ -f $ARCHIVE ]
   then mkdir -p $SRC.tmp && tar xzf $ARCHIVE -C $SRC.tmp --strip-components=1 && mv $SRC.tmp $SRC || exit 2
   else
      echo "!!! missing $SRC"
      echo "!!! download qt-embedded-linux-opensource-src-4.4.3.tar.gz from"
      echo "!!! https://download.qt.io/archive/qt/4.4/ into $TOP/_import"
      exit 2
   fi
fi
command -v g++ > /dev/null || { echo "!!! g++ not found"; exit 2; }

# patches (each once; a stamp file next to the sources)
for p in patches/*.patch
do
   stamp=$SRC/.cmm-$(basename $p .patch)
   [ -f $stamp ] && continue
   if patch -p1 -N -s -d $SRC --dry-run < $p > /dev/null 2>&1
   then patch -p1 -N -s -d $SRC < $p || exit 2
   fi
   touch $stamp
done

# g++ and gcc of today for sources of 2008
mkdir -p $BIN $REF
for c in g++ gcc
do
   std=""; [ $c = g++ ] && std="-std=gnu++98 -fpermissive"
   # (not through ccache: it looks for the compiler in PATH and would find this wrapper again)
   real=$(command -v $c)
   case $real in *ccache*) [ -x /usr/bin/$c ] && real=/usr/bin/$c ;; esac
   printf '#!/bin/sh\n# wrapper for the build of Qt 4.4.3 (2008) by a current compiler\nexec %s %s -w "$@"\n' "$real" "$std" > $BIN/$c
   chmod +x $BIN/$c
done
PATH=$BIN:$PATH
export PATH

cd $REF || exit 2
if [ ! -f Makefile ]
then
   $SRC/configure -embedded x86_64 -confirm-license -static -release -fast \
      -no-qt3support -no-webkit -no-phonon -no-phonon-backend -no-svg -no-xmlpatterns \
      -no-opengl -no-openssl -no-dbus -no-nis -no-cups -no-iconv -no-glib -no-accessibility \
      -no-freetype -qt-zlib -no-libtiff -no-libmng -no-libjpeg -qt-libpng -no-gif \
      -nomake examples -nomake demos -nomake tools -nomake docs -depths 32 \
      -D QT_NO_QWS_MULTIPROCESS -prefix $TOP/_build/qt4/install > configure.log 2>&1 ||
      { tail -20 configure.log; echo "!!! configure failed ($REF/configure.log)"; exit 1; }
fi
# (the tools first: the build of QtGui runs uic)
# (a log for every run: census.sh, cmm-census.sh and build-weak.sh take the commands of all the
# sources from make*.log, and a later run compiles only what changed)
LOG=make-$(date +%Y%m%d-%H%M%S).log
if [ -n "$TOOLS_ONLY" ]
then
   make -j$JOBS sub-moc sub-rcc sub-uic > $LOG 2>&1 ||
      { grep -m5 ' error\| Error ' $LOG; echo "!!! make failed ($REF/$LOG)"; exit 1; }
   ls -l bin/moc bin/rcc bin/uic
   exit
fi
make -j$JOBS sub-moc sub-rcc sub-uic > $LOG 2>&1 &&
make -j$JOBS sub-corelib sub-gui >> $LOG 2>&1 ||
   { grep -m5 ' error\| Error ' $LOG; echo "!!! make failed ($REF/$LOG)"; exit 1; }
ls -l lib/libQtCore.a lib/libQtGui.a
