#!/bin/sh
# build-cmm-real.sh - qview with its sources and the sources of ../utils compiled by cmm against
# the REAL C++ standard library of the host compiler (libstdc++), as ../qedit/build-cmm-real.sh
# (docs/library-headers.md, "The real libstdc++ compiled"): string is the real std::string,
# no cmm-std.cc, no objects of g++ of the same sources.
#   1. cmm:  cmm.bin --lib-headers --lib-inline -imacros PREDEF -isystem ... --pasm
#            the sources of qview and ../utils, and the code of moc (MOC_GXX=1: by g++ as before)
#   1b. cmm: the sources of the compiler ../cmm named in CMM_OWN
#   1c. cmm: ../cminirt/cminirt.c, the run-time library (RT_GCC=1: by gcc)
#   1d. cmm: the assembler ../asm (ASM_GCC=1: its library by gcc)
#   2. g++:  the other sources of the compiler cmm (as in qview/Makefile; none by default)
#   (what g++ still gives to this build and the order of its removal: ../docs/gcc-in-qview-build.md)
#   3. link: qview-cmm-real.bin, here (next to qview.bin: ../cmm/lib and ../cmm/include are
#            found from it); one generated file of support code compiled by g++
#            (../cmm/lib-support.py) only when the program does not link without it (SUPPORT=1: always)
#   sh build-cmm-real.sh            all steps
#   HOST_GXX=1 sh build-cmm-real.sh the header directories, the predefined macros and the link by g++
#   REUSE=1 sh build-cmm-real.sh    objects of cmm newer than their source and cmm.bin are kept
#   QVIEW=./qview-cmm-real.bin sh test-qview.sh    the scenarios of qview with it
# Results in ../_build/qview-real; exit code 0 = linked.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
if [ "$QT" = 4 ]; then B=${B:-$TOP/_build/qview-real-qt4}; fi
B=${B:-$TOP/_build/qview-real}
case $B in /*) ;; *) B=$PWD/$B;; esac
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}   # (CMM_BIN=../cmm/cmm-real.bin: the compiler compiled by cmm, ../cmm/build-cmm-real.sh)
case $CMM_BIN in /*) ;; *) CMM_BIN=$PWD/$CMM_BIN;; esac
mkdir -p $B/cmm $B/gcc $B/moc $B/x11/inc || exit 2
ln -sfn /usr/include/X11 $B/x11/inc/X11   # <X11/Xlib.h> for cmm without the whole /usr/include

SOURCES="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import qt-import area files"
MOC_HEADERS="view edit tree prop info area files"
CMM_LIB="cmm_lexer.cpp cmm_parser.cpp cmm_data.cpp cmm_product.cpp cmm_decl.cc comp.cc comp-passes.cc comp-lower.cc cmm-classes.cc
 lower-lifetime.cc cmm-passes.cc sem-types.cc type-rules.cc c2cpp.cc cpp-common.cc cpp-lib.cc
 c2py.cc qt-comp.cc c2py-qt.cc instr-asm.cc instr-asm-data.cc instr-asm-stat.cc instr-asm-class.cc instr-pasm.cc
 cminirt-host.cc basic.cc basic-expr.cc basic-ffi.cc dump.cc cmm-front.cc cmm-app.cc"
# the sources of ../cmm (CMM_LIB) that cmm compiles itself, by name without the suffix; the others
# (none now) are compiled by g++ (CMM_OWN="" gives all of them back to g++)
CMM_OWN=${CMM_OWN-"cmm_lexer cmm_parser cmm_data cmm_product cmm_decl comp comp-passes comp-lower cmm-classes lower-lifetime
 cmm-passes sem-types type-rules c2cpp cpp-common cpp-lib c2py qt-comp
 c2py-qt instr-asm instr-asm-data instr-asm-stat instr-asm-class instr-pasm
 cminirt-host basic basic-expr basic-ffi dump cmm-front cmm-app"}
UTILS="conv str inf textio envio"
MODULES="Qt5Core Qt5Gui Qt5Widgets Qt5UiTools x11"
DEFS="USE_QT5 USE_CMM USE_XLIB USE_AREA USE_FILES USE_QT_IMPORT USE_LAMBDA"
MOC_BIN=$(pkg-config Qt5Core --variable host_bins)/moc
if [ "$QT" = 4 ]
then
   # QT=4 sh build-cmm-real.sh: with Qt 4 of the system (pkg-config QtCore QtGui QtUiTools, its
   # moc) => _build/qview-real-qt4, qview-cmm-qt4.bin (../docs/qt4.md)
   MODULES="QtCore QtGui QtUiTools x11"
   DEFS="USE_QT4 USE_CMM USE_XLIB USE_AREA USE_FILES USE_QT_IMPORT USE_LAMBDA"
   MOC_BIN=$(pkg-config QtCore --variable moc_location)
   OUT_BIN=${OUT_BIN:-$TOP/qview/qview-cmm-qt4.bin}
fi

# the host tool chain: header directories, predefined macros, the link - without running gcc /
# g++ when it can be (../cmm/host/host.sh; HOST_GXX=1: by g++)
. $TOP/cmm/host/host.sh
host_probe $B/predef.h

D_GCC=""; D_CMM=""
for d in $DEFS; do D_GCC="$D_GCC -D$d"; D_CMM="$D_CMM -D $d"; done
QT_CMM=""
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g'); do QT_CMM="$QT_CMM -isystem $d"; done
INC="-I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
CMM="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $QT_CMM $STD $INC -I $B/x11/inc $D_CMM"
GXX="g++ -g -w -fPIC $INC $(pkg-config --cflags $MODULES) $D_GCC"
MOC=$MOC_BIN

fail=0
echo "1. cmm (the real libstdc++)"
MOC_SOURCES=""
for h in $MOC_HEADERS
do
   $MOC $D_GCC $INC $h.h -o $B/moc/${h}_moc.cpp || exit 2
   [ -n "$MOC_GXX" ] || MOC_SOURCES="$MOC_SOURCES ${h}_moc"
done
USES=""; OBJECTS=""
make -s -C ../cmm parser > /dev/null   # (the generated sources of the parser)
for f in $SOURCES $UTILS $MOC_SOURCES $CMM_OWN
do
   src=$TOP/qview/$f.cc; [ -f $TOP/utils/$f.cc ] && src=$TOP/utils/$f.cc
   case " $(echo $CMM_OWN) " in *" $f "*) src=$TOP/cmm/$f.cc; [ -f $TOP/cmm/$f.cpp ] && src=$TOP/cmm/$f.cpp;; esac
   [ -f $B/moc/$f.cpp ] && src=$B/moc/$f.cpp
   # (REUSE=1: an object newer than its source and than cmm.bin is kept - for work on the script)
   if [ -n "$REUSE" ] && [ -f $B/cmm/$f.o ] && [ -f $B/cmm/$f.uses ] && [ $B/cmm/$f.o -nt $src ] && [ $B/cmm/$f.o -nt $CMM_BIN ]
   then printf "  %-12s %s\n" $f "kept"; USES="$USES $B/cmm/$f.uses"; OBJECTS="$OBJECTS $B/cmm/$f.o"; continue
   fi
   rm -f "$B/cmm/$f.o" "$B/cmm/$f.uses"
   $CMM --lib-uses $B/cmm/$f.uses --pasm $B/cmm/$f.asm $src > $B/cmm/$f.log 2>&1
   if [ -f $B/cmm/$f.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/$f.log | cut -c1-150)"; fail=1; fi
   printf "  %-12s %s\n" $f "$r"
   USES="$USES $B/cmm/$f.uses"; OBJECTS="$OBJECTS $B/cmm/$f.o"
done
# the run-time library (a source of C: cmm gives its functions the names of C); RT_GCC=1: by gcc
if [ -z "$RT_GCC" ]
then
   rm -f "$B/cmm/cminirt.o"
   $CMM --pasm $B/cmm/cminirt.asm $TOP/cminirt/cminirt.c > $B/cmm/cminirt.log 2>&1
   if [ -f $B/cmm/cminirt.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/cminirt.log | cut -c1-150)"; fail=1; fi
   printf "  %-12s %s\n" cminirt "$r"
   OBJECTS="$OBJECTS $B/cmm/cminirt.o"
fi
# the assemblers of the generators (C): one object of each library, only its interface is global
# (the three have sources and functions of the same names) - as their Makefiles do; ASM_GCC=1:
# the libraries made by gcc (make -C ../asm ...)
ASM_LIBS="$TOP/asm/libpasm.a"
if [ -z "$ASM_GCC" ]
then
   ASM_LIBS=""
   CMM_C="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $B/predef.h -isystem $TOP/cminirt/include/cxx-std $STD"
   asm_library ()   # directory, pattern of the global symbols ("" = all), sources
   {
      dir=$1; keep=$2; shift 2
      mkdir -p $B/$dir; objs=""
      for f in "$@"
      do
         if [ -n "$REUSE" ] && [ -f $B/$dir/$f.o ] && [ $B/$dir/$f.o -nt $TOP/$dir/$f.c ] && [ $B/$dir/$f.o -nt $CMM_BIN ]
         then r=kept
         else
            rm -f "$B/$dir/$f.o"
            $CMM_C -I $TOP/$dir --pasm $B/$dir/$f.asm $TOP/$dir/$f.c > $B/$dir/$f.log 2>&1
            if [ -f $B/$dir/$f.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/$dir/$f.log | cut -c1-150)"; fail=1; fi
         fi
         printf "  %-12s %s\n" "$dir/$f" "$r"
         objs="$objs $B/$dir/$f.o"
      done
      [ $fail = 0 ] || return
      ld -r $objs -o $B/$dir/lib.o || fail=1
      [ -z "$keep" ] || { set -f; objcopy --wildcard $keep $B/$dir/lib.o || fail=1; set +f; }
      OBJECTS="$OBJECTS $B/$dir/lib.o"
   }
   asm_library asm "" pasmlib code def expr inst key oth asmlist
fi
[ $fail = 0 ] || exit 1

echo "2. g++"
rm -f "${B:?}"/gcc/*.o   # (objects of an earlier build: all of this directory are linked)
make -s -C ../cmm parser > /dev/null
[ -z "$ASM_GCC" ] || for l in asm; do make -s -C ../$l > /dev/null; done
{
   [ -z "$MOC_GXX" ] || for h in $MOC_HEADERS; do echo "$GXX -c $B/moc/${h}_moc.cpp -o $B/gcc/${h}_moc.o"; done
   for f in $CMM_LIB
   do
      case " $(echo $CMM_OWN) " in *" ${f%.*} "*) continue;; esac
      echo "$GXX -c $TOP/cmm/$f -o $B/gcc/$(basename ${f%.*}).o"
   done
   [ -z "$RT_GCC" ] || echo "gcc -g -w -fPIC -I $TOP/cminirt -c $TOP/cminirt/cminirt.c -o $B/gcc/cminirt.o"
} > $B/gcc/commands.txt
xargs -P ${JOBS:-$(nproc)} -I CMD sh -c 'CMD || echo "  FAIL: CMD" | cut -c1-200' < $B/gcc/commands.txt
[ ! -s $B/gcc/commands.txt ] || echo "  $(wc -l < $B/gcc/commands.txt) sources compiled by g++"

echo "3. link"
OUT_BIN=${OUT_BIN:-$TOP/qview/qview-cmm-real.bin}
GCC_OBJECTS=""
link_program ()
{
   rm -f "$OUT_BIN"
   GCC_OBJECTS=$(ls $B/gcc/*.o 2> /dev/null)
   host_link $OUT_BIN $B/link.err $OBJECTS $GCC_OBJECTS $ASM_LIBS $(pkg-config --libs $MODULES) -lffi -ldl -lm
   grep -o "undefined reference to \`[^']*'" $B/link.err | sed "s/undefined reference to \`//; s/'\$//" | sort -u > $B/undefined.sym
   c++filt < $B/undefined.sym > $B/undefined.txt
   [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
}
# Support code of g++ (../cmm/lib-support.py: methods of instances of templates and inline
# functions that cmm did not make) only when the program does not link without it - since
# 2026-12-16 qview links without it (../docs/gcc-in-qview-build.md part 4). SUPPORT=1: always.
# (hidden: the program is linked with -rdynamic - exported functions would all be kept, with
# what they call)
GXX0="$GXX -std=gnu++17 -fkeep-inline-functions -fno-access-control -ffunction-sections -fdata-sections -fvisibility=hidden"
support_code ()   # arguments of lib-support.py before the list of uses
{
   python3 $TOP/cmm/lib-support.py "$@" -o $B/gcc/support.cc $USES || exit 1
   $GXX0 -c $B/gcc/support.cc -o $B/gcc/support.o 2> $B/gcc/support.err ||
      { echo "  FAIL: g++ support.cc: $(grep -m1 'error' $B/gcc/support.err | cut -c1-160)"; exit 1; }
}
rm -f $B/gcc/support.cc $B/gcc/support.o $B/gcc/support.err
if [ -n "$SUPPORT" ] || ! link_program
then
   [ -n "$SUPPORT" ] || { cp $B/undefined.txt $B/missing.txt; echo "  $(wc -l < $B/undefined.sym) functions missing ($B/missing.txt): support code by g++"; }
   support_code
   if ! link_program
   then
      # (what the linker still misses: implicit constructors and operators - a second file)
      cp $B/undefined.sym $B/undefined-1.sym
      support_code -u $B/undefined-1.sym
   fi
fi
[ -n "$GCC_OBJECTS" ] || echo "  no object of g++"
[ -z "$HOST_DIR" ] || [ -n "$GCC_OBJECTS" ] || [ -s $B/gcc/commands.txt ] || echo "  gcc / g++ not run (headers and start files of $HOST_DIR, linked by ld)"
if link_program
then echo "  $OUT_BIN"
else
   echo "  FAIL: $(wc -l < $B/undefined.sym) undefined symbols ($B/undefined.txt, mangled: undefined.sym), other errors: $(grep -c -v 'undefined reference\|in function\|more undefined' $B/link.err)"
   exit 1
fi
