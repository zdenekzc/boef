#!/bin/bash
# Compile the Qt 4.4.3 sources needed by qview with cmm --pasm.
# JOBS=2 sh qt4/build-cmm-classes.sh; results: _build/qt4/cmm-classes.txt

set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4/cmm
STATUS=$TOP/_build/qt4/status
RESULT=$TOP/_build/qt4/cmm-classes.txt
SOURCES=$TOP/_build/qt4/cmm-sources.txt
JOBS=${JOBS:-2}
mkdir -p "$OUT" "$STATUS"

{
   grep -v '^#\|^$' "$TOP/qt4/cmm-mix.txt"
   printf '%s\n' gui/itemviews/qtreeview.cpp
} | sort -u > "$SOURCES"
export TOP OUT STATUS

compile_one ()
{
   src=$1
   st=$STATUS/$src.status
   mkdir -p "$(dirname "$st")"
   if sh "$TOP/qt4/cmm-compile.sh" "$src" "$OUT"
   then printf 'OK   %s\n' "$src" > "$st"
   else
      log=$OUT/$(basename "$src" .cpp).log
      why=$(grep -a -m1 -E ' error: |^error: |Signal|Killed' "$log" | cut -c1-180)
      printf 'FAIL %s %s\n' "$src" "$why" > "$st"
   fi
}
export -f compile_one

xargs -r -P "$JOBS" -I SRC bash -c 'compile_one "$1"' _ SRC < "$SOURCES"
find "$STATUS" -type f -name '*.status' -exec cat {} + | sort > "$RESULT"
ok=$(grep -c '^OK' "$RESULT" || true)
fail=$(grep -c '^FAIL' "$RESULT" || true)
printf 'Qt4 cmm: %d OK, %d FAIL (%s)\n' "$ok" "$fail" "$RESULT"
[ "$fail" -eq 0 ]
