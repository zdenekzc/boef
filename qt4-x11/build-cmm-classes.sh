#!/bin/bash
# Compile the Qt 4.4.3 X11 sources needed by qview, entirely with cmm --pasm.
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
QT_SRC=$TOP/_library/qt4-x11-cmm
OUT=$TOP/_build/qt4-x11/cmm
STATUS=$TOP/_build/qt4-x11/status
RESULT=${CMM_RESULT:-$TOP/_build/qt4-x11/cmm-classes.txt}
SOURCES=$TOP/_build/qt4-x11/cmm-sources.txt
JOBS=${JOBS:-2}
mkdir -p "$OUT"
if [ "${REUSE:-0}" = 0 ]; then rm -rf "$STATUS"; fi
mkdir -p "$STATUS"
{
   if [ -n "${CMM_SOURCES_FILE:-}" ]; then
      grep -v '^#\|^$' "$CMM_SOURCES_FILE"
   else
      grep -v '^#\|^$' "$TOP/qt4/cmm-mix.txt"
      printf '%s\n' gui/itemviews/qtreeview.cpp
      printf '%s\n' corelib/tools/qstring.cpp corelib/tools/qbytearray.cpp
      printf '%s\n' corelib/kernel/qcoreapplication.cpp gui/text/qtextdocument.cpp
      printf '%s\n' gui/kernel/qboxlayout.cpp
   fi
   printf '%s\n' gui/kernel/cmm_support.cpp
   find "$QT_SRC/src/gui" -type f -name '*_x11.cpp' -printf '%P\n'
} | while read -r src; do
   # cmm-mix.txt also contains QWS-only sources from the Embedded archive.
   # Keep just sources present in the X11 tree; missing files are not cmm failures.
   [ -f "$QT_SRC/src/$src" ] && printf '%s\n' "$src"
done | sort -u > "$SOURCES"
export TOP OUT STATUS QT_SRC

compile_one ()
{
   src=$1
   st=$STATUS/$src.status
   obj=$OUT/$(basename "$src" .cpp).o
   if [ "${REUSE:-0}" != 0 ] && [ -f "$st" ] && grep -q '^OK' "$st" &&
      [ -f "$obj" ] && [ "$obj" -nt "$QT_SRC/src/$src" ] &&
      { [ "${REUSE}" = 2 ] || [ "$obj" -nt "$TOP/cmm/cmm.bin" ]; }
   then return
   fi
   mkdir -p "$(dirname "$st")"
   if sh "$TOP/qt4-x11/cmm-compile.sh" "$src" "$OUT"
   then printf 'OK   %s\n' "$src" > "$st"
   else
      log=$OUT/$(basename "$src" .cpp).log
      why=$(grep -a -m1 -E ' error: |^error: |Signal|Killed' "$log" | cut -c1-180)
      printf 'FAIL %s %s\n' "$src" "$why" > "$st"
   fi
}
export -f compile_one

xargs -r -P "$JOBS" -I SRC bash -c 'compile_one "$1"' _ SRC < "$SOURCES"
while read -r src; do
   [ -f "$STATUS/$src.status" ] && cat "$STATUS/$src.status"
done < "$SOURCES" | sort > "$RESULT"
ok=$(grep -c '^OK' "$RESULT" || true)
fail=$(grep -c '^FAIL' "$RESULT" || true)
printf 'Qt4 X11 pure cmm: %d OK, %d FAIL (%s)\n' "$ok" "$fail" "$RESULT"
[ "$fail" -eq 0 ]
