#!/bin/sh
# build-cmm-app.sh - qedit compiled as an application: ONE run of cmm for all the sources
# (cmm --dcl, ../docs/app-dcl.md). The headers of Qt and of libstdc++ are read once for all the
# sources; the declarations the sources use are kept in qedit.dcl and read from it by the next
# build. Otherwise as build-cmm-real.sh (the real libstdc++, the same options, the same link).
#   1. cmm:  cmm.bin --lib-headers --lib-inline ... --dcl qedit.dcl --dcl-dir DIR SOURCES
#            the sources of qedit, opt and code-utils of ../qview, ../utils and the code of moc;
#            ../cminirt/cminirt.c by a run of its own (C, no shared headers)
#   2. link: qedit-cmm-app.bin, here (support code by g++ only when the program does not link
#            without it, as in build-cmm-real.sh)
#   sh build-cmm-app.sh          qedit.dcl is used when it is there and up to date
#   FULL=1 sh build-cmm-app.sh   the headers are read, qedit.dcl is written again
# Results in ../_build/qedit-app (X.asm, X.o, X.uses, X.log; qedit.dcl, qedit.dcl.log);
# exit code 0 = linked.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
B=${B:-$TOP/_build/qedit-app}
case $B in /*) ;; *) B=$PWD/$B;; esac
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}
case $CMM_BIN in /*) ;; *) CMM_BIN=$PWD/$CMM_BIN;; esac
mkdir -p $B/cmm $B/gcc $B/moc || exit 2

SOURCES="view-main view edit tree prop info colorbutton toolbutton area files opt code-utils"
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
MODULES="Qt5Core Qt5Gui Qt5Widgets"
DEFS="USE_AREA USE_FILES USE_LAMBDA"

src_of () { if [ -f $TOP/qedit/$1.cc ]; then echo $TOP/qedit/$1.cc; else echo $TOP/qview/$1.cc; fi; }

. $TOP/cmm/host/host.sh
host_probe $B/predef.h

D_GCC=""; D_CMM=""
for d in $DEFS; do D_GCC="$D_GCC -D$d"; D_CMM="$D_CMM -D $d"; done
QT_CMM=""
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g'); do QT_CMM="$QT_CMM -isystem $d"; done
INC="-I $TOP/qedit -I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
CMM="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_CMM $STD $INC $D_CMM"
GXX="g++ -g -w -fPIC -std=gnu++17 $INC $(pkg-config --cflags $MODULES) $D_GCC"
MOC=$(pkg-config Qt5Core --variable host_bins)/moc

echo "1. cmm --dcl (one run for all the sources)"
ALL=""; USES=""; OBJECTS=""
for h in $MOC_HEADERS
do
   $MOC $D_GCC $INC $h.h -o $B/moc/${h}_moc.cpp || exit 2
done
for f in $SOURCES; do ALL="$ALL $(src_of $f)"; done
for f in $UTILS; do ALL="$ALL $TOP/utils/$f.cc"; done
for h in $MOC_HEADERS; do ALL="$ALL $B/moc/${h}_moc.cpp"; done
for f in $SOURCES $UTILS; do USES="$USES $B/cmm/$f.uses"; OBJECTS="$OBJECTS $B/cmm/$f.o"; done
for h in $MOC_HEADERS; do USES="$USES $B/cmm/${h}_moc.uses"; OBJECTS="$OBJECTS $B/cmm/${h}_moc.o"; done
rm -f $OBJECTS
[ -z "$FULL" ] || FULL_OPT="--dcl-full"
$CMM --dcl $B/qedit.dcl --dcl-dir $B/cmm $FULL_OPT ${JOBS:+--dcl-jobs $JOBS} $ALL
fail=0
for o in $OBJECTS; do [ -f $o ] || { echo "  FAIL: no $o"; fail=1; }; done
rm -f "$B/cmm/cminirt.o"
$CMM --pasm $B/cmm/cminirt.asm $TOP/cminirt/cminirt.c > $B/cmm/cminirt.log 2>&1
if [ -f $B/cmm/cminirt.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/cminirt.log | cut -c1-150)"; fail=1; fi
printf "  %-14s %s\n" cminirt "$r"
OBJECTS="$OBJECTS $B/cmm/cminirt.o"
[ $fail = 0 ] || exit 1

echo "2. link"
OUT_BIN=${OUT_BIN:-$TOP/qedit/qedit-cmm-app.bin}
rm -f "${B:?}"/gcc/*.o
GCC_OBJECTS=""
link_program ()
{
   rm -f "$OUT_BIN"
   GCC_OBJECTS=$(ls $B/gcc/*.o 2> /dev/null)
   host_link $OUT_BIN $B/link.err $OBJECTS $GCC_OBJECTS $(pkg-config --libs $MODULES) -ldl -lm
   grep -o "undefined reference to \`[^']*'" $B/link.err | sed "s/undefined reference to \`//; s/'\$//" | sort -u > $B/undefined.sym
   c++filt < $B/undefined.sym > $B/undefined.txt
   [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
}
rm -f $B/gcc/support.cc $B/gcc/support.o $B/gcc/support.err
if [ -n "$SUPPORT" ] || ! link_program
then
   [ -n "$SUPPORT" ] || { cp $B/undefined.txt $B/missing.txt; echo "  $(wc -l < $B/undefined.sym) functions missing ($B/missing.txt): support code by g++"; }
   python3 $TOP/cmm/lib-support.py -o $B/gcc/support.cc $USES || exit 1
   $GXX -fkeep-inline-functions -fno-access-control -ffunction-sections -fdata-sections -fvisibility=hidden -c $B/gcc/support.cc -o $B/gcc/support.o 2> $B/gcc/support.err ||
      { echo "  FAIL: g++ support.cc: $(grep -m1 'error' $B/gcc/support.err | cut -c1-160)"; exit 1; }
   link_program
fi
[ -n "$GCC_OBJECTS" ] || echo "  no object of g++"
if [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
then echo "  $OUT_BIN"
else
   echo "  FAIL: $(wc -l < $B/undefined.sym) undefined symbols ($B/undefined.txt, mangled: undefined.sym)"
   exit 1
fi
