#!/bin/sh
# Apply cmm compatibility patches to the ignored Qt X11 working tree and copy
# the changed sources to _build/qt4-changes (only patches and scripts are committed).
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=${QT4_X11_SRC:-$TOP/_build/qt4-x11-src}
CHANGES=$TOP/_build/qt4-changes
for p in "$TOP"/qt4-x11/patches/*.patch
do
   [ -f "$p" ] || continue
   stamp=$SRC/.cmm-$(basename "$p" .patch)
   if [ ! -f "$stamp" ]
   then
      if patch -p1 -N -s -d "$SRC" --dry-run < "$p" > /dev/null 2>&1
      then patch -p1 -N -s -d "$SRC" < "$p"
      fi
      touch "$stamp"
   fi
   for f in $(sed -n 's|^+++ b/||p' "$p")
   do
      mkdir -p "$CHANGES/$(dirname "$f")"
      cp "$SRC/$f" "$CHANGES/$f"
   done
done
