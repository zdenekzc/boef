#!/bin/sh
# setup.sh - the sources of Qt 4.4.3 for Embedded Linux (QWS) and their include tree for the
# build of Qt for ToaruOS (as ../qt4-x11/setup.sh for the X11 package):
#   _build/qt4-toaru-src       the sources, unpacked once from _import (not in Git), with the
#                              patches of patches/ (the port to ToaruOS, /abc/boef/qt4-toaru)
#   _build/qt4-toaru/include   QtCore/, QtGui/: links to the headers, config/qconfig.h (QWS in
#                              one process, 32 bits of colour, bitmap fonts QPF, no FreeType,
#                              OpenGL, SVG, D-Bus, accessibility - the configuration of boef)
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
OUT=$TOP/_build/qt4-toaru
ARCHIVE=${QT4_TOARU_ARCHIVE:-$TOP/_import/qt-embedded-linux-opensource-src-4.4.3.tar.gz}
if [ ! -d "$SRC/src/corelib" ]
then
   [ -f "$ARCHIVE" ] || { echo "missing $SRC and the archive $ARCHIVE (set QT4_TOARU_ARCHIVE)"; exit 2; }
   mkdir -p "$SRC.tmp" && tar -xzf "$ARCHIVE" -C "$SRC.tmp" --strip-components=1 && mv "$SRC.tmp" "$SRC"
fi
mkdir -p "$OUT/include"
exec 9> "$OUT/setup.lock"
flock 9
for p in "$TOP"/qt4-toaru/patches/*.patch
do
   case $p in *qview-qt4-toaru*) continue ;; esac
   stamp=$SRC/.cmm-$(basename "$p" .patch)
   [ -f "$stamp" ] && continue
   if patch -p1 -N -s -d "$SRC" --dry-run < "$p" > /dev/null 2>&1; then patch -p1 -N -s -d "$SRC" < "$p"; fi
   touch "$stamp"
done
# the changes of the sources that cmm needs, shared with the X11 tree (../qt4-x11/patches:
# each one that applies to these sources; the ones of files of X11 only do not)
for p in "$TOP"/qt4-x11/patches/*.patch
do
   stamp=$SRC/.cmm-x11-$(basename "$p" .patch)
   [ -f "$stamp" ] && continue
   if patch -p1 -N -s -d "$SRC" --dry-run < "$p" > /dev/null 2>&1; then patch -p1 -N -s -d "$SRC" < "$p"; echo "applied" > "$stamp"; else echo "not applied" > "$stamp"; fi
done
# what a current g++ refuses (../qt4/patches): the sources that cmm does not compile go to g++
# (gxx-compile.sh); the changes that ../qt4-x11/patches made already do not apply
for p in "$TOP"/qt4/patches/*.patch
do
   stamp=$SRC/.gxx-$(basename "$p" .patch)
   [ -f "$stamp" ] && continue
   if patch -p1 -N -s -d "$SRC" --dry-run < "$p" > /dev/null 2>&1; then patch -p1 -N -s -d "$SRC" < "$p"; echo "applied" > "$stamp"; else echo "not applied" > "$stamp"; fi
done
# the mkspec of the port (qplatformdefs.h of linux-g++)
mkdir -p "$SRC/mkspecs/qws/linux-toaru-g++"
cp "$TOP"/qt4-toaru/mkspec/* "$SRC/mkspecs/qws/linux-toaru-g++/"
if [ ! -f "$OUT/include/.complete" ]
then
   rm -rf "$OUT/include/QtCore" "$OUT/include/QtGui"
   mkdir -p "$OUT/include/QtCore" "$OUT/include/QtGui"
   cp -as "$SRC/src/corelib/." "$OUT/include/QtCore/"
   cp -as "$SRC/src/gui/." "$OUT/include/QtGui/"
   find "$SRC/src/corelib" -type f -name '*.h' -exec ln -sf '{}' "$OUT/include/QtCore/" \;
   find "$SRC/src/gui" -type f -name '*.h' -exec ln -sf '{}' "$OUT/include/QtGui/" \;
   for mod in Core Gui
   do
      for w in "$SRC/include/Qt$mod"/Q*
      do
         [ -f "$w" ] || continue
         target=$(sed -n '1s|#include "\([^"]*\)"|\1|p' "$w")
         [ -n "$target" ] || continue
         dest=$(readlink -f "$(dirname "$w")/$target")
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
cmp -s "$TOP/qt4-toaru/config/qconfig.h" "$OUT/include/QtCore/qconfig.h" || { rm -f "$OUT/include/QtCore/qconfig.h"; cp "$TOP/qt4-toaru/config/qconfig.h" "$OUT/include/QtCore/qconfig.h"; }
rm -f "$OUT/include/QtCore/qconfig.cpp"; cp "$TOP/qt4-toaru/config/qconfig.cpp" "$OUT/include/QtCore/qconfig.cpp"
