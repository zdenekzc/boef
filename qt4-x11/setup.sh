#!/bin/sh
# Prepare generated include trees for a pure cmm --pasm Qt X11 build (no g++).
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_X11_SRC:-$TOP/_build/qt4-x11-src}
OUT=$TOP/_build/qt4-x11
# The sources of Qt 4.4.3 for X11: unpacked once from the archive (not in Git).
ARCHIVE=${QT4_X11_ARCHIVE:-$TOP/_import/qt-x11-opensource-src-4.4.3.tar.gz}
[ -f "$ARCHIVE" ] || ARCHIVE=${BOEF:-$TOP}/_import/qt-x11-opensource-src-4.4.3.tar.gz
if [ ! -d "$SRC/src/corelib" ]
then
   [ -f "$ARCHIVE" ] || { echo "missing $SRC and the archive $ARCHIVE (set QT4_X11_ARCHIVE)"; exit 2; }
   mkdir -p "$SRC.tmp" && tar -xzf "$ARCHIVE" -C "$SRC.tmp" --strip-components=1 && mv "$SRC.tmp" "$SRC"
fi
[ -d "$SRC/src/corelib" ] || { echo "missing $SRC"; exit 2; }
mkdir -p "$OUT/include" "$OUT/cmm" "$OUT/moc" "$OUT/x11inc"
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
cmp -s "$TOP/qt4-x11/config/qconfig.h" "$OUT/include/QtCore/qconfig.h" || cp "$TOP/qt4-x11/config/qconfig.h" "$OUT/include/QtCore/qconfig.h"   # (kept when the same: the output of moc depends on its time)
cp "$TOP/qt4-x11/config/qconfig.cpp" "$OUT/include/QtCore/qconfig.cpp"   # (included by qlibraryinfo.cpp)

# A Qt 4 moc is only a source generator; every generated .cpp is compiled by cmm.
# (the tools of Qt 4.4.3 built by g++: the reference build of /abc/boef, or its backup)
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
[ -x "$MOC" ] || { echo "Qt 4 moc not found: $MOC (set MOC)"; exit 2; }
UIC=${UIC:-$TOOLS/uic}
[ -x "$UIC" ] || { echo "Qt 4 uic not found: $UIC (set UIC)"; exit 2; }
