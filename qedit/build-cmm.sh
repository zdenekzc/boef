#!/bin/sh
# build-cmm.sh - qedit with its sources compiled by cmm (cmm.bin --lib-headers --pasm, Qt 5),
# as ../qview/build-cmm.sh (docs/library-headers.md):
#   1. cmm:  the sources of qedit and the support sources of ../qview (opt, code-utils)
#            => ../_build/qedit-cmm/cmm/X.o; defines of the makefile without USE_LAMBDA, USE_GREP
#            the directories of Qt are -isystem: the other headers belong to the program, their
#            inline code is compiled by cmm (bodies read on demand); with WEAK=0 (or INLINE=1)
#            also the inline functions of Qt that cmm can compile (--lib-inline)
#   2. g++:  code of moc, utils, the support ../qview/cmm-std.cc (-D_GLIBCXX_USE_CXX11_ABI=0), and
#            - WEAK=1 (default): the same sources with weak symbols (virtual tables, inline
#              functions of the headers, instances of templates, implicit constructors)
#            - WEAK=0: the sources are not compiled by g++. cmm writes what every unit needs
#              (--lib-uses X.uses) and ../cmm/lib-support.py makes one file of C++ from it
#              (../_build/qedit-cmm/gcc0/support.cc): inline functions of the headers, methods of
#              instances of templates (virtual tables, type information, thunks, implicit
#              constructors and destructors of the classes are written by cmm)
#   3. link: qedit-cmm.bin (WEAK=0: qedit-cmm-0.bin), here; undefined symbols in
#            ../_build/qedit-cmm/undefined.txt (undefined.sym)
#   sh build-cmm.sh            all steps
#   sh build-cmm.sh link       only step 3
#   CMM_SOURCES="edit tree" OUT_BIN=x.bin sh build-cmm.sh link     only these sources from cmm

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
B=$TOP/_build/qedit-cmm
mkdir -p $B/cmm $B/gcc $B/weak $B/weak-noinit $B/moc || exit 2

SOURCES="view-main view edit tree prop info colorbutton toolbutton area files opt code-utils"
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
MODULES="Qt5Core Qt5Gui Qt5Widgets"
DEFS="USE_AREA USE_FILES"
WEAK=${WEAK:-1}
C=$B/cmm; [ $WEAK = 0 ] && C=$B/cmm0   # objects of cmm (WEAK=0: with --lib-uses)
mkdir -p $C $B/gcc0

src_of () { if [ -f $TOP/qedit/$1.cc ]; then echo $TOP/qedit/$1.cc; else echo $TOP/qview/$1.cc; fi; }

D_GCC=""; D_CMM=""
for d in $DEFS; do D_GCC="$D_GCC -D$d"; D_CMM="$D_CMM -D $d"; done
QT_CMM=""
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g'); do QT_CMM="$QT_CMM -isystem $d"; done
INC="-I $TOP/qedit -I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt"
GXX="g++ -g -w -fPIC -std=gnu++17 -D_GLIBCXX_USE_CXX11_ABI=0 $INC $(pkg-config --cflags $MODULES) $D_GCC"
MOC=$(pkg-config Qt5Core --variable host_bins)/moc

fail=0
if [ "$1" != link ]
then
   echo "1. cmm"
   for f in $SOURCES
   do
      rm -f $C/$f.o $C/$f.uses
      # WEAK=0: --lib-uses - what the unit needs from g++ (for the generated support.cc); the key
      # functions of the classes are then compiled under another name
      USES=""; [ $WEAK = 0 ] && USES="--lib-uses $C/$f.uses"
      # --lib-inline: also the inline functions of the headers of Qt are compiled by cmm when it can
      # (default with WEAK=0; INLINE=0 leaves them to support.cc)
      [ "${INLINE:-$((1 - WEAK))}" = 1 ] && USES="$USES --lib-inline"
      $TOP/cmm/cmm.bin --lib-headers --mangle=itanium $USES $QT_CMM $INC $D_CMM --pasm $C/$f.asm $(src_of $f) > $C/$f.log 2>&1
      if [ -f $C/$f.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $C/$f.log | cut -c1-150)"; fail=1; fi
      printf "  %-12s %s\n" $f "$r"
   done

   echo "2. g++"
   {
      for h in $MOC_HEADERS
      do
         $MOC $D_GCC $INC $h.h -o $B/moc/${h}_moc.cpp || exit 2
         echo "$GXX -c $B/moc/${h}_moc.cpp -o $B/gcc/${h}_moc.o"
      done
      [ $WEAK = 1 ] && for f in $SOURCES; do echo "$GXX -c $(src_of $f) -o $B/weak/$f.o && objcopy --weaken $B/weak/$f.o"; done
      for f in $UTILS; do echo "$GXX -c $TOP/utils/$f.cc -o $B/gcc/$f.o"; done
      echo "gcc -g -w -fPIC -I $TOP/cminirt -c $TOP/cminirt/cminirt.c -o $B/gcc/cminirt.o"
      echo "$GXX -fkeep-inline-functions -c $TOP/qview/cmm-std.cc -o $B/gcc/cmm-std.o"
   } > $B/gcc/commands.txt
   xargs -P ${JOBS:-$(nproc)} -I CMD sh -c 'CMD || echo "  FAIL: CMD" | cut -c1-200' < $B/gcc/commands.txt
fi

echo "3. link (WEAK=$WEAK)"
CMM_OBJECTS=""
WEAK_OBJECTS=""
for f in $SOURCES
do
   case " ${CMM_SOURCES:-$SOURCES} " in
      *" $f "*)
         CMM_OBJECTS="$CMM_OBJECTS $C/$f.o"
         if [ $WEAK = 1 ]
         then
            # (cmm constructs the global objects of the unit itself: without the init array of g++)
            objcopy --remove-section .init_array --remove-section .rela.init_array $B/weak/$f.o $B/weak-noinit/$f.o || exit 1
            WEAK_OBJECTS="$WEAK_OBJECTS $B/weak-noinit/$f.o"
         fi ;;
      *) WEAK_OBJECTS="$WEAK_OBJECTS $B/weak/$f.o" ;;
   esac
done

link_program ()
{
   rm -f $OUT_BIN
   g++ -g -no-pie -Wl,--gc-sections -Wl,--no-demangle $CMM_OBJECTS $WEAK_OBJECTS $B/gcc/*.o $SUPPORT \
       $(pkg-config --libs $MODULES) -ldl -lm -o $OUT_BIN 2> $B/link.err
   grep -o "undefined reference to \`[^']*'" $B/link.err | sed "s/undefined reference to \`//; s/'\$//" | sort -u > $B/undefined.sym
   c++filt < $B/undefined.sym > $B/undefined.txt
   [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
}

DEFAULT_BIN=$TOP/qedit/qedit-cmm.bin; [ $WEAK = 0 ] && DEFAULT_BIN=$TOP/qedit/qedit-cmm-0.bin
OUT_BIN=${OUT_BIN:-$DEFAULT_BIN}
SUPPORT=""
if [ $WEAK = 0 ]
then
   # one file of support code for g++ instead of the sources compiled once more (cmm/lib-support.py):
   # first from what the units use, then also from what the linker still misses
   SUPPORT=$B/gcc0/support.o
   rm -f $B/gcc0/undefined-1.sym
   GXX0="$GXX -fkeep-inline-functions -fno-access-control -ffunction-sections -fdata-sections"
   USES=""
   for f in ${CMM_SOURCES:-$SOURCES}; do USES="$USES $C/$f.uses"; done
   python3 $TOP/cmm/lib-support.py -o $B/gcc0/support.cc $USES || exit 1
   $GXX0 -c $B/gcc0/support.cc -o $SUPPORT 2> $B/gcc0/support.err || { echo "  FAIL: g++ support.cc: $(grep -m1 'error' $B/gcc0/support.err | cut -c1-160)"; exit 1; }
   if ! link_program
   then
      cp $B/undefined.sym $B/gcc0/undefined-1.sym
      python3 $TOP/cmm/lib-support.py -u $B/gcc0/undefined-1.sym -o $B/gcc0/support.cc $USES || exit 1
      $GXX0 -c $B/gcc0/support.cc -o $SUPPORT 2> $B/gcc0/support.err || { echo "  FAIL: g++ support.cc (2): $(grep -m1 'error' $B/gcc0/support.err | cut -c1-160)"; exit 1; }
   fi
fi
if link_program
then echo "  $OUT_BIN"
else
   echo "  FAIL: $(wc -l < $B/undefined.sym) undefined symbols ($B/undefined.txt, mangled: undefined.sym), other errors: $(grep -c -v 'undefined reference\|in function\|more undefined' $B/link.err)"
   fail=1
fi
exit $fail
