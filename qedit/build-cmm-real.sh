#!/bin/sh
# build-cmm-real.sh - qedit with its sources and the sources of ../utils compiled by cmm against
# the REAL C++ standard library of the host compiler (libstdc++), docs/library-headers.md,
# "The real libstdc++ compiled". string in the sources is the real std::string - there is no
# string class of C--, no ../qview/cmm-std.cc and no -D_GLIBCXX_USE_CXX11_ABI=0.
#   1. cmm:  cmm.bin --lib-headers --lib-inline -imacros PREDEF -isystem ... --pasm
#            the sources of qedit, opt and code-utils of ../qview, ../utils, the code of moc and
#            ../cminirt/cminirt.c (MOC_GXX=1, RT_GCC=1: by g++ / gcc as before)
#   2. link: qedit-cmm-real.bin, here. One generated file of support code compiled by g++
#            (../cmm/lib-support.py from the --lib-uses files: methods of instances of templates
#            that cmm did not make) only when the program does not link without it (SUPPORT=1:
#            always)
# The host tool chain (header directories, predefined macros, the link) without running gcc /
# g++ when it can be: ../cmm/host/host.sh (HOST_GXX=1: by g++). As ../qview/build-cmm-real.sh,
# docs/gcc-in-qview-build.md.
#   sh build-cmm-real.sh        all steps
#   REUSE=1 sh build-cmm-real.sh   objects newer than their source and cmm.bin are kept
#   CMM_FLAGS=-fone-class sh build-cmm-real.sh   options added to every call of cmm for the sources of the program
# Results in ../_build/qedit-real; exit code 0 = linked.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
B_SET=$B
B=${B:-$TOP/_build/qedit-real}
case $B in /*) ;; *) B=$PWD/$B;; esac
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}   # (CMM_BIN=../cmm/cmm-real.bin: the compiler compiled by cmm, ../cmm/build-cmm-real.sh)
case $CMM_BIN in /*) ;; *) CMM_BIN=$PWD/$CMM_BIN;; esac
mkdir -p $B/cmm $B/gcc $B/moc || exit 2

SOURCES="view-main view edit tree prop info colorbutton toolbutton area files opt code-utils"
GXX_SOURCES=""
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
MODULES="Qt5Core Qt5Gui Qt5Widgets"
DEFS=${DEFS:-"USE_AREA USE_FILES USE_LAMBDA"}
# QT=4 sh build-cmm-real.sh: with Qt 4 of the system (pkg-config QtCore QtGui, its moc) =>
# qedit-cmm-qt4.bin, ../_build/qedit-real-qt4 (docs/qt4.md)
if [ "$QT" = 4 ]
then
   MODULES="QtCore QtGui"
   [ -n "$B_SET" ] || B=$TOP/_build/qedit-real-qt4
   mkdir -p $B/cmm $B/gcc $B/moc || exit 2
   OUT_BIN=${OUT_BIN:-$TOP/qedit/qedit-cmm-qt4.bin}
fi

src_of () { if [ -f $TOP/qedit/$1.cc ]; then echo $TOP/qedit/$1.cc; else echo $TOP/qview/$1.cc; fi; }

. $TOP/cmm/host/host.sh
host_probe $B/predef.h

D_GCC=""; D_CMM=""
for d in $DEFS; do D_GCC="$D_GCC -D$d"; D_CMM="$D_CMM -D $d"; done
QT_CMM=""
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g'); do QT_CMM="$QT_CMM -isystem $d"; done
INC="-I $TOP/qedit -I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
CMM="$CMM_BIN ${CMM_FLAGS:-} --lib-headers --lib-inline -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_CMM $STD $INC $D_CMM"
GXX="g++ -g -w -fPIC -std=gnu++17 $INC $(pkg-config --cflags $MODULES) $D_GCC"
MOC=$(pkg-config Qt5Core --variable host_bins)/moc
[ "$QT" != 4 ] || MOC=$(pkg-config QtCore --variable moc_location)

fail=0
echo "1. cmm (the real libstdc++)"
MOC_SOURCES=""
for h in $MOC_HEADERS
do
   $MOC $D_GCC $INC $h.h -o $B/moc/${h}_moc.cpp || exit 2
   [ -n "$MOC_GXX" ] || MOC_SOURCES="$MOC_SOURCES ${h}_moc"
done
USES=""; OBJECTS=""
for f in $SOURCES $UTILS $MOC_SOURCES
do
   src=$(src_of $f); [ -f $TOP/utils/$f.cc ] && src=$TOP/utils/$f.cc
   [ -f $B/moc/$f.cpp ] && src=$B/moc/$f.cpp
   if [ -n "$REUSE" ] && [ -f $B/cmm/$f.o ] && [ -f $B/cmm/$f.uses ] && [ $B/cmm/$f.o -nt $src ] && [ $B/cmm/$f.o -nt $CMM_BIN ]
   then printf "  %-12s %s\n" $f "kept"; USES="$USES $B/cmm/$f.uses"; OBJECTS="$OBJECTS $B/cmm/$f.o"; continue
   fi
   rm -f "$B/cmm/$f.o" "$B/cmm/$f.uses"
   $CMM --lib-uses $B/cmm/$f.uses --pasm $B/cmm/$f.asm $src > $B/cmm/$f.log 2>&1
   if [ -f $B/cmm/$f.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/$f.log | cut -c1-150)"; fail=1; fi
   printf "  %-12s %s\n" $f "$r"
   USES="$USES $B/cmm/$f.uses"; OBJECTS="$OBJECTS $B/cmm/$f.o"
done
if [ -z "$RT_GCC" ]
then
   rm -f "$B/cmm/cminirt.o"
   $CMM --pasm $B/cmm/cminirt.asm $TOP/cminirt/cminirt.c > $B/cmm/cminirt.log 2>&1
   if [ -f $B/cmm/cminirt.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/cminirt.log | cut -c1-150)"; fail=1; fi
   printf "  %-12s %s\n" cminirt "$r"
   OBJECTS="$OBJECTS $B/cmm/cminirt.o"
fi
[ $fail = 0 ] || exit 1

rm -f "${B:?}"/gcc/*.o   # (objects of an earlier build: all of this directory are linked)
{
   [ -z "$MOC_GXX" ] || for h in $MOC_HEADERS; do echo "$GXX -c $B/moc/${h}_moc.cpp -o $B/gcc/${h}_moc.o"; done
   for f in $GXX_SOURCES; do echo "$GXX -c $(src_of $f) -o $B/gcc/$f.o"; done
   [ -z "$RT_GCC" ] || echo "gcc -g -w -fPIC -I $TOP/cminirt -c $TOP/cminirt/cminirt.c -o $B/gcc/cminirt.o"
} > $B/gcc/commands.txt
xargs -P ${JOBS:-$(nproc)} -I CMD sh -c 'CMD || echo "  FAIL: CMD" | cut -c1-200' < $B/gcc/commands.txt
[ ! -s $B/gcc/commands.txt ] || echo "  $(wc -l < $B/gcc/commands.txt) sources compiled by g++"

echo "2. link"
OUT_BIN=${OUT_BIN:-$TOP/qedit/qedit-cmm-real.bin}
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
[ -z "$HOST_DIR" ] || [ -n "$GCC_OBJECTS" ] || [ -s $B/gcc/commands.txt ] || echo "  gcc / g++ not run (headers and start files of $HOST_DIR, linked by ld)"
if [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
then echo "  $OUT_BIN"
else
   echo "  FAIL: $(wc -l < $B/undefined.sym) undefined symbols ($B/undefined.txt, mangled: undefined.sym)"
   exit 1
fi
