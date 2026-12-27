#!/bin/bash
# build-cmm-classes.sh - every source of QtCore and QtGui of Qt 4.4.3 Embedded for ToaruOS
# (cmm-sources.txt) compiled by cmm --pasm (cmm-compile.sh): _build/qt4-toaru/cmm/*.o,
# the result in _build/qt4-toaru/cmm-classes.txt (OK / FAIL with the first error).
#   JOBS=6 bash qt4-toaru/build-cmm-classes.sh
#   REUSE=1 ...   objects newer than their source and cmm.bin are kept; REUSE=2: every OK object
#   QT_ISA=arm64  for ToaruOS of aarch64: _build/qt4-toaru/cmm-arm64, cmm-classes-arm64.txt
#   QT_PIC=1      objects for the shared libraries (cmm --pic, x86_64): _build/qt4-toaru/cmm-pic,
#                 cmm-classes-pic.txt (build-qt-so.sh)
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
QT_SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
QT_ISA=${QT_ISA:-x86_64}
SFX=""; [ "$QT_ISA" = arm64 ] && SFX=-arm64
if [ -n "${QT_PIC:-}" ]; then SFX=$SFX-pic; CMM_OPTIONS="${CMM_OPTIONS:-} --pic"; export CMM_OPTIONS; fi
OUT=$TOP/_build/qt4-toaru/cmm$SFX
STATUS=$TOP/_build/qt4-toaru/status$SFX
RESULT=${CMM_RESULT:-$TOP/_build/qt4-toaru/cmm-classes$SFX.txt}
SOURCES=$TOP/_build/qt4-toaru/cmm-sources.txt
JOBS=${JOBS:-2}
sh "$TOP/qt4-toaru/setup.sh" || exit 2
mkdir -p "$OUT"
if [ "${REUSE:-0}" = 0 ]; then rm -rf "$STATUS"; fi
mkdir -p "$STATUS"
grep -v '^#\|^$' "${CMM_SOURCES_FILE:-$TOP/qt4-toaru/cmm-sources.txt}" > "$SOURCES"
export TOP OUT STATUS QT_SRC QT_ISA
compile_one ()
{
   src=$1
   st=$STATUS/$src.status
   name=$(basename "$src" .cpp); name=${name%.c}
   obj=$OUT/$name.o
   dep=$QT_SRC/src/$src
   case $src in rcc/*) dep=$QT_SRC/src/$(dirname "${src#rcc/}")/$(basename "$src" .cpp | sed 's/^qrc_//').qrc ;; esac
   case $src in moc/*) dep=$QT_SRC/src/$(dirname "${src#moc/}")/$(basename "$src" .cpp | sed 's/^moc_//').h ;; esac
   if [ "${REUSE:-0}" != 0 ] && [ -f "$st" ] && grep -q '^OK' "$st" &&
      [ -f "$obj" ] && [ "$obj" -nt "$dep" ] &&
      { [ "${REUSE}" = 2 ] || [ "$obj" -nt "$TOP/cmm/cmm.bin" ]; }
   then return
   fi
   mkdir -p "$(dirname "$st")"
   if sh "$TOP/cmm/mem-guard.sh" sh "$TOP/qt4-toaru/cmm-compile.sh" "$src" "$OUT" > /dev/null 2>&1
   then printf 'OK   %s\n' "$src" > "$st"
   else
      why=$(grep -a -m1 -E ' error: |^error: |Signal|Killed' "$OUT/$name.log" | cut -c1-180)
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
printf 'Qt4 for ToaruOS by cmm: %d OK, %d FAIL (%s)\n' "$ok" "$fail" "$RESULT"
[ "$fail" -eq 0 ]
