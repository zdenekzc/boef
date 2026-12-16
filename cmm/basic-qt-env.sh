# basic-qt-env.sh - shared libraries for C++ / Qt code interpreted by cmm --basic.
# Source after qt-env.sh. Sets BASIC_QT_LOAD and prepends it to CMM_LOAD.

BASIC_QT_LOAD=""
if [ "$qt_env_ok" = 1 ] && pkg-config --exists Qt5UiTools 2> /dev/null
then
   if [ ! -f "$QT_BUILD/basicqt.so" ] || [ "$QT_SUPPORT/basicqt.cc" -nt "$QT_BUILD/basicqt.so" ] ||
      [ "$QT_SUPPORT/basicqt.h" -nt "$QT_BUILD/basicqt.so" ] || [ "$QT_SUPPORT/cmmqt.cc" -nt "$QT_BUILD/basicqt.so" ]
   then
      $(pkg-config Qt5Core --variable host_bins)/moc "$QT_SUPPORT/cmmqt.h" -o "$QT_BUILD/moc_cmmqt.cpp" &&
      g++ -std=gnu++17 -fPIC -shared -w -I "$QT_BUILD" -I "$QT_SUPPORT" \
          $(pkg-config --cflags Qt5Widgets Qt5UiTools) \
          "$QT_SUPPORT/basicqt.cc" "$QT_SUPPORT/cmmqt.cc" \
          $(pkg-config --libs Qt5Widgets Qt5UiTools) -o "$QT_BUILD/basicqt.so" || qt_env_ok=0
   fi
   if [ ! -f "$QT_BUILD/qt-inline.so" ] || [ "$QT_BUILD/qt-inline.o" -nt "$QT_BUILD/qt-inline.so" ]
   then
      g++ -shared "$QT_BUILD/qt-inline.o" $QT_LIBS -o "$QT_BUILD/qt-inline.so" || qt_env_ok=0
   fi
   if [ "$qt_env_ok" = 1 ]
   then
      BASIC_QT_LOAD="$QT_BUILD/basicqt.so:$QT_BUILD/qt-inline.so"
      CMM_LOAD="${CMM_LOAD:+$CMM_LOAD:}$BASIC_QT_LOAD"
      export CMM_LOAD
   fi
else
   echo "  !!! Qt 5 UiTools development files not found (pkg-config Qt5UiTools)"
   qt_env_ok=0
fi
