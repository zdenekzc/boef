#!/bin/sh
# build-qedit.sh - qedit (../qedit) with Qt 4.4.3 compiled by cmm: its sources, the sources of
# ../utils, the code of moc 4.4.3 and the runtime compiled by cmm --pasm against the headers of
# _build/qt4-x11/include, linked by ld with the objects of Qt of the full set
# (_build/qt4-x11/cmm/*.o, build-cmm-classes.sh) - no object of g++, no library of Qt.
# As ../qedit/build-cmm-real.sh (the real libstdc++) and test-widgets.sh (the link).
#   sh qt4-x11/build-qedit.sh           compile and link => _build/qt4-x11/qedit/qedit.bin
#   REUSE=1 sh qt4-x11/build-qedit.sh   objects newer than their source and cmm.bin are kept
#   RUN=1 ...                           also run it for a moment (QEDIT_QUIT_MS: it closes itself)
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-x11
B=$OUT/qedit
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}
CMM_CLASSES=${CMM_CLASSES:-$OUT/full-cmm-classes.txt}
mkdir -p "$B/cmm" "$B/moc" || exit 2

SOURCES="view-main view edit tree prop info colorbutton toolbutton area files opt code-utils"
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
DEFS=${DEFS:-"USE_AREA USE_FILES"}

src_of () { if [ -f "$TOP/qedit/$1.cc" ]; then echo "$TOP/qedit/$1.cc"; else echo "$TOP/qview/$1.cc"; fi; }

HOST_GXX=${HOST_GXX:-}
. "$TOP/cmm/host/host.sh"
host_probe "$B/predef.h"

D_CMM=""; D_MOC=""
for d in $DEFS; do D_CMM="$D_CMM -D $d"; D_MOC="$D_MOC -D$d"; done
QT_DEFS="-D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE"
QT_INC="-isystem $OUT/include -isystem $OUT/include/QtCore -isystem $OUT/include/QtGui -isystem $OUT/x11inc"   # (library headers: inline functions on demand)
MOC_INC="-I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui"
INC="-I $TOP/qedit -I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
CMM="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_INC $STD $QT_DEFS $INC $D_CMM"   # (before /usr/include: Qt 4.8 of the system is there)

fail=0
echo "1. cmm (Qt 4.4.3 of _build/qt4-x11, the real libstdc++)"
MOC_SOURCES=""
for h in $MOC_HEADERS
do
   "$MOC" $D_MOC $MOC_INC $INC "$TOP/qedit/$h.h" -o "$B/moc/${h}_moc.cpp" || exit 2
   MOC_SOURCES="$MOC_SOURCES ${h}_moc"
done
OBJECTS=""
for f in $SOURCES $UTILS $MOC_SOURCES
do
   src=$(src_of "$f"); [ -f "$TOP/utils/$f.cc" ] && src=$TOP/utils/$f.cc
   [ -f "$B/moc/$f.cpp" ] && src=$B/moc/$f.cpp
   OBJECTS="$OBJECTS $B/cmm/$f.o"
   if [ -n "${REUSE:-}" ] && [ -f "$B/cmm/$f.o" ] && [ "$B/cmm/$f.o" -nt "$src" ] && [ "$B/cmm/$f.o" -nt "$CMM_BIN" ]
   then printf "  %-12s %s\n" "$f" "kept"; continue
   fi
   rm -f "$B/cmm/$f.o"
   $CMM --pasm "$B/cmm/$f.asm" "$src" > "$B/cmm/$f.log" 2>&1
   if [ -f "$B/cmm/$f.o" ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' "$B/cmm/$f.log" | cut -c1-150)"; fail=1; fi
   printf "  %-12s %s\n" "$f" "$r"
done
rm -f "$B/cmm/cminirt.o"
$CMM --pasm "$B/cmm/cminirt.asm" "$TOP/cminirt/cminirt.c" > "$B/cmm/cminirt.log" 2>&1
if [ -f "$B/cmm/cminirt.o" ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' "$B/cmm/cminirt.log" | cut -c1-150)"; fail=1; fi
printf "  %-12s %s\n" cminirt "$r"
OBJECTS="$OBJECTS $B/cmm/cminirt.o"
[ $fail = 0 ] || exit 1

echo "2. link (ld, the objects of Qt 4.4.3 compiled by cmm)"
LIBSTDCXX=$(gcc -print-file-name=libstdc++.so)
LIBGCC_S=$(gcc -print-file-name=libgcc_s.so)
CRTBEGIN=$(gcc -print-file-name=crtbegin.o)
CRTEND=$(gcc -print-file-name=crtend.o)
qt_objs=""
for src in $(awk '/^OK/{print $2}' "$CMM_CLASSES")
do
   name=$(basename "$src" .cpp); name=${name%.c}
   qt_objs="$qt_objs $OUT/cmm/$name.o"
done
rm -f "$B/qedit.bin"
ld -o "$B/qedit.bin" /usr/lib64/crt1.o /usr/lib64/crti.o "$CRTBEGIN" \
   $OBJECTS $qt_objs \
   -L/lib64 -lX11 -lXext -lpthread -lrt -ldl -lm -lz -lpng "$LIBSTDCXX" "$LIBGCC_S" -lc \
   "$CRTEND" /usr/lib64/crtn.o \
   -dynamic-linker /lib64/ld-linux-x86-64.so.2 > "$B/link.log" 2>&1
grep "undefined reference to" "$B/link.log" | sed "s/.*undefined reference to \`\(.*\)'.*/\1/" | sort -u > "$B/undefined.sym"
c++filt < "$B/undefined.sym" > "$B/undefined.txt"
if [ ! -f "$B/qedit.bin" ] || [ -s "$B/link.log" ]
then
   grep -m5 'multiple definition' "$B/link.log"
   echo "  FAIL: $(wc -l < "$B/undefined.sym") undefined symbols ($B/undefined.txt)"
   exit 1
fi
echo "  $B/qedit.bin (no object of g++, no library of Qt)"
