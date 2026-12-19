#!/bin/sh
# build-qview.sh - qview (../qview: the editor of qedit with the compiler cmm inside - Run) with
# Qt 4.4.3 compiled by cmm: the sources of qview, of ../utils, of the compiler ../cmm, the code
# of moc 4.4.3, the runtime and the assemblers compiled by cmm --pasm against the headers of
# _build/qt4-x11/include, linked by ld with the objects of Qt of the full set
# (_build/qt4-x11/cmm/*.o, build-cmm-classes.sh) - no object of g++, no library of Qt.
# As build-qedit.sh (the link) and ../qview/build-cmm-real.sh (the sources of qview).
#   sh qt4-x11/build-qview.sh           compile and link => _build/qt4-x11/qview/qview.bin
#   REUSE=1 sh qt4-x11/build-qview.sh   objects newer than their source and cmm.bin are kept
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-x11
B=$OUT/qview
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}
CMM_CLASSES=${CMM_CLASSES:-$OUT/full-cmm-classes.txt}
mkdir -p "$B/cmm" "$B/moc" || exit 2

SOURCES="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import area files"
# the sources of the compiler ../cmm (as CMM_OWN of ../qview/build-cmm-real.sh)
CMM_OWN="cmm_lexer cmm_parser cmm_data cmm_product cmm_decl comp comp-passes comp-lower cmm-classes lower-lifetime
 cmm-passes sem-types type-rules c2cpp cpp-common cpp-lib c2py qt-comp
 c2py-qt instr-asm instr-asm-data instr-asm-stat instr-asm-class instr-pasm
 cminirt-host basic basic-expr basic-ffi dump cmm-front cmm-app"
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
DEFS=${DEFS:-"USE_QT4 USE_CMM USE_AREA USE_FILES USE_LAMBDA"}

src_of () { echo "$TOP/qview/$1.cc"; }

HOST_GXX=${HOST_GXX:-}
. "$TOP/cmm/host/host.sh"
host_probe "$B/predef.h"

D_CMM=""; D_MOC=""
for d in $DEFS; do D_CMM="$D_CMM -D $d"; D_MOC="$D_MOC -D$d"; done
QT_DEFS="-D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE"
QT_INC="-isystem $OUT/include -isystem $OUT/include/QtCore -isystem $OUT/include/QtGui -isystem $OUT/x11inc"   # (library headers: inline functions on demand)
MOC_INC="-I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui"
INC="-I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
CMM="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_INC $STD $QT_DEFS $INC $D_CMM"   # (before /usr/include: Qt 4.8 of the system is there)

fail=0
echo "1. cmm (Qt 4.4.3 of _build/qt4-x11, the real libstdc++)"
MOC_SOURCES=""
for h in $MOC_HEADERS
do
   "$MOC" $D_MOC $MOC_INC $INC "$TOP/qview/$h.h" -o "$B/moc/${h}_moc.cpp" || exit 2
   MOC_SOURCES="$MOC_SOURCES ${h}_moc"
done
OBJECTS=""
make -s -C "$TOP/cmm" parser > /dev/null   # (the generated sources of the parser)
for f in $SOURCES $UTILS $MOC_SOURCES $CMM_OWN
do
   src=$(src_of "$f"); [ -f "$TOP/utils/$f.cc" ] && src=$TOP/utils/$f.cc
   case " $(echo $CMM_OWN) " in *" $f "*) src=$TOP/cmm/$f.cc; [ -f "$TOP/cmm/$f.cpp" ] && src=$TOP/cmm/$f.cpp;; esac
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
# the assemblers of the generators (C): one object of each library, only its interface is global
CMM_C="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $STD"
asm_library ()   # directory, pattern of the global symbols ("" = all), sources
{
   dir=$1; keep=$2; shift 2
   mkdir -p "$B/$dir"; objs=""
   for f in "$@"
   do
      if [ -n "${REUSE:-}" ] && [ -f "$B/$dir/$f.o" ] && [ "$B/$dir/$f.o" -nt "$TOP/$dir/$f.c" ] && [ "$B/$dir/$f.o" -nt "$CMM_BIN" ]
      then r=kept
      else
         rm -f "$B/$dir/$f.o"
         $CMM_C -I "$TOP/$dir" --pasm "$B/$dir/$f.asm" "$TOP/$dir/$f.c" > "$B/$dir/$f.log" 2>&1
         if [ -f "$B/$dir/$f.o" ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' "$B/$dir/$f.log" | cut -c1-150)"; fail=1; fi
      fi
      printf "  %-12s %s\n" "$dir/$f" "$r"
      objs="$objs $B/$dir/$f.o"
   done
   [ $fail = 0 ] || return
   ld -r $objs -o "$B/$dir/lib.o" || fail=1
   [ -z "$keep" ] || { set -f; objcopy --wildcard $keep "$B/$dir/lib.o" || fail=1; set +f; }
   OBJECTS="$OBJECTS $B/$dir/lib.o"
}
asm_library asm "" pasmlib code def expr inst key oth asmlist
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
rm -f "$B/qview.bin"
ld -o "$B/qview.bin" /usr/lib64/crt1.o /usr/lib64/crti.o "$CRTBEGIN" \
   $OBJECTS $qt_objs \
   -L/lib64 -lX11 -lXext -lpthread -lrt -ldl -lm -lz -lpng -lffi "$LIBSTDCXX" "$LIBGCC_S" -lc \
   "$CRTEND" /usr/lib64/crtn.o \
   -dynamic-linker /lib64/ld-linux-x86-64.so.2 > "$B/link.log" 2>&1
grep "undefined reference to" "$B/link.log" | sed "s/.*undefined reference to \`\(.*\)'.*/\1/" | sort -u > "$B/undefined.sym"
c++filt < "$B/undefined.sym" > "$B/undefined.txt"
if [ ! -f "$B/qview.bin" ] || [ -s "$B/link.log" ]
then
   grep -m5 'multiple definition' "$B/link.log"
   echo "  FAIL: $(wc -l < "$B/undefined.sym") undefined symbols ($B/undefined.txt)"
   exit 1
fi
echo "  $B/qview.bin (no object of g++, no library of Qt)"
