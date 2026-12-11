# qt-env.sh - common part of the Qt tests (sourced: . ./qt-env.sh): what the C-- programs that
# call Qt need from the host compiler and from Qt
#   QT_ISYSTEM     -isystem options for cmm.bin (include directories of Qt 5 Widgets)
#   QT_LIBS        options for linking (pkg-config --libs)
#   QT_BUILD       directory ../_build/qt (absolute)
#   $QT_BUILD/qt-inline.o   inline functions of the Qt headers as weak symbols
#                           (g++ -fkeep-inline-functions; made once)
#   $QT_BUILD/cmmqt.o       signals connected to functions of C-- (../cminirt/qt/cmmqt.cc, moc);
#                           QT_SUPPORT = ../cminirt/qt (cmmqt.h, also in QT_ISYSTEM)
#   $QT_BUILD/qt.sym        symbols defined by the Qt libraries and by qt-inline.o
# qt_env_ok = 1 when Qt 5 and g++ are available (otherwise a notice was printed).

qt_env_ok=1
if ! pkg-config --exists Qt5Widgets 2> /dev/null
then
   echo "  !!! Qt 5 development files not found (pkg-config Qt5Widgets) - test skipped"
   echo "  !!! install: dnf install qt5-qtbase-devel / apt install qtbase5-dev"
   qt_env_ok=0
elif ! command -v g++ > /dev/null
then
   echo "  !!! g++ not found (inline functions of the Qt headers) - test skipped"
   qt_env_ok=0
fi

if [ $qt_env_ok = 1 ]
then
   mkdir -p ../_build/qt
   QT_BUILD=$(cd ../_build/qt && pwd)
   QT_ISYSTEM=""
   for d in $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I//g')
   do QT_ISYSTEM="$QT_ISYSTEM -isystem $d"
   done
   QT_LIBS=$(pkg-config --libs Qt5Widgets)
   if [ ! -f $QT_BUILD/qt-inline.o ]
   then
      echo '#include <QtWidgets>' > $QT_BUILD/qt-inline.cc
      g++ -std=gnu++17 -fPIC -w -fkeep-inline-functions $(pkg-config --cflags Qt5Widgets) \
          -c $QT_BUILD/qt-inline.cc -o $QT_BUILD/qt-inline.o || { echo "  !!! g++ failed (qt-inline.o)"; qt_env_ok=0; }
   fi
   # signals of Qt connected to functions of C-- (../cminirt/qt/cmmqt.h, moc)
   QT_SUPPORT=$(cd ../cminirt/qt && pwd)
   QT_ISYSTEM="$QT_ISYSTEM -isystem $QT_SUPPORT"
   if [ $qt_env_ok = 1 ] && { [ ! -f $QT_BUILD/cmmqt.o ] || [ $QT_SUPPORT/cmmqt.cc -nt $QT_BUILD/cmmqt.o ] || [ $QT_SUPPORT/cmmqt.h -nt $QT_BUILD/cmmqt.o ]; }
   then
      $(pkg-config Qt5Core --variable host_bins)/moc $QT_SUPPORT/cmmqt.h -o $QT_BUILD/moc_cmmqt.cpp &&
      g++ -std=gnu++17 -fPIC -w -I $QT_BUILD -I $QT_SUPPORT $(pkg-config --cflags Qt5Widgets) \
          -c $QT_SUPPORT/cmmqt.cc -o $QT_BUILD/cmmqt.o || { echo "  !!! moc or g++ failed (cmmqt.o)"; qt_env_ok=0; }
   fi
   if [ $qt_env_ok = 1 ] && [ ! -f $QT_BUILD/qt.sym ]
   then
      libdir=$(pkg-config --variable=libdir Qt5Core)
      { for l in Core Gui Widgets
        do nm -D --defined-only $libdir/libQt5$l.so.5 | awk '{ print $3 }' | sed 's/@.*//'
        done
        nm --defined-only $QT_BUILD/qt-inline.o | awk '{ print $3 }'
      } | sort -u > $QT_BUILD/qt.sym
   fi
fi
