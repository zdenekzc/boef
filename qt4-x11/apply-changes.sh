#!/bin/sh
# Apply cmm compatibility patches to the ignored Qt X11 working tree and copy
# the changed sources to qt4-changes (original Qt sources are not committed).
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
SRC=$TOP/_library/qt4-x11-cmm
CHANGES=$TOP/qt4-changes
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
