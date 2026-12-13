#!/bin/sh
# Prepare generated include trees for a pure cmm --pasm Qt X11 build (no g++).
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=$TOP/_library/qt4-x11-cmm
OUT=$TOP/_build/qt4-x11
mkdir -p "$OUT/include" "$OUT/cmm" "$OUT/moc" "$OUT/x11inc"
[ -d "$SRC/src/corelib" ] || { echo "missing $SRC"; exit 2; }
ln -sfn /usr/include/X11 "$OUT/x11inc/X11"

# Parallel compilations share one idempotent setup.
exec 9> "$OUT/setup.lock"
flock 9
sh "$TOP/qt4-x11/apply-changes.sh"
if [ ! -f "$OUT/include/.complete" ]
then
   rm -rf "$OUT/include/QtCore" "$OUT/include/QtGui"
   mkdir -p "$OUT/include/QtCore" "$OUT/include/QtGui"
   cp -as "$SRC/src/corelib/." "$OUT/include/QtCore/"
   cp -as "$SRC/src/gui/." "$OUT/include/QtGui/"
   # syncqt-style flat include names: <QtCore/qglobal.h>, <QtGui/qwidget.h>
   find "$SRC/src/corelib" -type f -name '*.h' -exec ln -sf '{}' "$OUT/include/QtCore/" \;
   find "$SRC/src/gui" -type f -name '*.h' -exec ln -sf '{}' "$OUT/include/QtGui/" \;
   # Public extensionless wrappers supplied by the Qt archive, redirected
   # directly to the real headers (their relative #include paths do not apply here).
   for mod in Core Gui
   do
      for w in "$SRC/include/Qt$mod"/Q*
      do
         [ -f "$w" ] || continue
         target=$(sed -n '1s|#include "\([^"]*\)"|\1|p' "$w")
         [ -n "$target" ] || continue
         dest=$(readlink -f "$(dirname "$w")/$target")
         # Some wrappers point to another wrapper in the same include directory.
         for depth in 1 2 3
         do
            case $dest in "$SRC/src/"*) break ;; esac
            next=$(sed -n '1s|#include "\([^"]*\)"|\1|p' "$dest")
            [ -n "$next" ] || break
            dest=$(readlink -f "$(dirname "$dest")/$next")
         done
         [ -f "$dest" ] && ln -sf "$dest" "$OUT/include/Qt$mod/$(basename "$w")"
      done
   done
   mkdir -p "$OUT/include/QtCore/private" "$OUT/include/QtGui/private"
   find "$SRC/src/corelib" -type f -name '*_p.h' -exec ln -sf '{}' "$OUT/include/QtCore/private/" \;
   find "$SRC/src/gui" -type f -name '*_p.h' -exec ln -sf '{}' "$OUT/include/QtGui/private/" \;
   touch "$OUT/include/.complete"
fi
cp "$TOP/qt4-x11/config/qconfig.h" "$OUT/include/QtCore/qconfig.h"

# A Qt 4 moc is only a source generator; every generated .cpp is compiled by cmm.
MOC=${MOC:-/abc/qt-headers/_build/qt4/ref/bin/moc}
[ -x "$MOC" ] || { echo "Qt 4 moc not found: $MOC (set MOC)"; exit 2; }
UIC=${UIC:-/abc/qt-headers/_build/qt4/ref/bin/uic}
[ -x "$UIC" ] || { echo "Qt 4 uic not found: $UIC (set UIC)"; exit 2; }
