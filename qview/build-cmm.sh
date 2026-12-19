#!/bin/sh
# build-cmm.sh - qview with its own sources compiled by cmm (cmm.bin --lib-headers --pasm, Qt 5):
#   1. cmm:  the sources of qview (SOURCES) => ../_build/qview-cmm/cmm/X.o
#            defines of the build by g++ without USE_LAMBDA, USE_DBUS, USE_GREP (docs/library-headers.md)
#   2. g++:  the same sources once more with weak symbols (../_build/qview-cmm/weak): virtual tables,
#            inline functions, instances of templates; and the rest - code of moc for the headers, the compiler cmm (as in qview/Makefile),
#            utils, cminirt, the support
#            cmm-std.cc - with the old ABI of std::string (-D_GLIBCXX_USE_CXX11_ABI=0: one
#            pointer, as cmm takes it) => ../_build/qview-cmm/gcc
#   3. link: qview-cmm.bin (here, next to qview.bin); undefined symbols in ../_build/qview-cmm/undefined.txt (undefined.sym)
#   sh build-cmm.sh            all steps
#   sh build-cmm.sh link       only step 3 (after a change of cmm-std.cc: step 2 for it, too)
#   CMM_SOURCES="edit tree" OUT_BIN=x.bin sh build-cmm.sh link
#                              only these sources from cmm, the others from g++ (to find the
#                              source that runs wrong)
# Needs Qt 5 (pkg-config) and ../cmm/cmm.bin.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
B=$TOP/_build/qview-cmm
mkdir -p $B/cmm $B/gcc $B/weak $B/moc $B/x11/inc || exit 2
ln -sfn /usr/include/X11 $B/x11/inc/X11   # <X11/Xlib.h> for cmm without the whole /usr/include

SOURCES="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import qt-import area files"
MOC_HEADERS="view edit tree prop info area files"
CMM_LIB="cmm_lexer.cpp cmm_parser.cpp cmm_data.cpp cmm_product.cpp cmm_decl.cc comp.cc comp-passes.cc comp-lower.cc cmm-classes.cc
 lower-lifetime.cc cmm-passes.cc sem-types.cc type-rules.cc c2cpp.cc c2py.cc cpp-common.cc cpp-lib.cc qt-comp.cc c2py-qt.cc
 instr-asm.cc instr-asm-data.cc instr-asm-stat.cc instr-asm-class.cc instr-pasm.cc basic.cc basic-expr.cc basic-ffi.cc cminirt-host.cc dump.cc cmm-front.cc cmm-app.cc"
UTILS="conv str inf textio envio"
MODULES="Qt5Core Qt5Gui Qt5Widgets Qt5UiTools x11"
DEFS="USE_QT5 USE_CMM USE_XLIB USE_AREA USE_FILES USE_QT_IMPORT"

D_GCC=""; D_CMM=""
for d in $DEFS; do D_GCC="$D_GCC -D$d"; D_CMM="$D_CMM -D $d"; done
QT_CMM=""
# INLINE=1: also the inline functions of the headers of Qt are compiled by cmm (--lib-inline)
LIB_INLINE=""; [ "${INLINE:-0}" = 1 ] && LIB_INLINE="--lib-inline"
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g'); do QT_CMM="$QT_CMM -isystem $d"; done
INC="-I $TOP/qview -I $TOP/utils -I $TOP/cmm -I $TOP/cminirt"
GXX="g++ -g -w -fPIC -D_GLIBCXX_USE_CXX11_ABI=0 -DPYTHON_GRM -DGRAM_COMPAT $INC $(pkg-config --cflags $MODULES) $D_GCC"
MOC=$(pkg-config Qt5Core --variable host_bins)/moc

fail=0
if [ "$1" != link ]
then
   echo "1. cmm"
   for f in $SOURCES
   do
      rm -f $B/cmm/$f.o $B/cmm/$f.uses
      USES=""; [ "$LIB_INLINE" != "" ] && USES="--lib-uses $B/cmm/$f.uses"
      $TOP/cmm/cmm.bin --lib-headers --mangle=itanium $LIB_INLINE $USES $QT_CMM $INC -I $B/x11/inc $D_CMM --pasm $B/cmm/$f.asm $f.cc > $B/cmm/$f.log 2>&1
      if [ -f $B/cmm/$f.o ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' $B/cmm/$f.log | cut -c1-150)"; fail=1; fi
      printf "  %-12s %s\n" $f "$r"
   done

   echo "2. g++"
   make -s -C ../cmm parser > /dev/null
   make -s -C ../asm > /dev/null
   {
      for h in $MOC_HEADERS
      do
         $MOC $D_GCC $INC $h.h -o $B/moc/${h}_moc.cpp || exit 2
         echo "$GXX -c $B/moc/${h}_moc.cpp -o $B/gcc/${h}_moc.o"
      done
      # the same sources by g++ with weak symbols (objcopy --weaken): the code of cmm replaces
      # their functions; virtual tables, inline functions of the headers, instances of templates
      # and implicit constructors come from g++ (cmm does not make them)
      for f in $SOURCES; do echo "$GXX -std=gnu++17 -c $TOP/qview/$f.cc -o $B/weak/$f.o && objcopy --weaken $B/weak/$f.o"; done
      for f in $CMM_LIB; do echo "$GXX -c $TOP/cmm/$f -o $B/gcc/$(basename ${f%.*}).o"; done
      for f in $UTILS; do echo "$GXX -c $TOP/utils/$f.cc -o $B/gcc/$f.o"; done
      echo "gcc -g -w -fPIC -I $TOP/cminirt -c $TOP/cminirt/cminirt.c -o $B/gcc/cminirt.o"
      echo "$GXX -std=gnu++17 -fkeep-inline-functions -c $TOP/qview/cmm-std.cc -o $B/gcc/cmm-std.o"
   } > $B/gcc/commands.txt
   # (only what is older than its source would be enough; the whole set takes a few minutes)
   xargs -P $(nproc) -I CMD sh -c 'CMD || echo "  FAIL: CMD" | cut -c1-200' < $B/gcc/commands.txt
else
   $GXX -std=gnu++17 -fkeep-inline-functions -c $TOP/qview/cmm-std.cc -o $B/gcc/cmm-std.o || exit 1
fi

echo "3. link"
# CMM_SOURCES: the sources taken from cmm (default: all); the others are only from g++
# A source taken from cmm constructs its global objects itself (the function of its init array):
# the weak object of g++ for it is used without its init array - the objects were constructed
# and destroyed twice (code-utils.cc: a destroyed std::map destroyed again at exit).
CMM_OBJECTS=""
WEAK_OBJECTS=""
mkdir -p $B/weak-noinit
for f in $SOURCES
do
   case " ${CMM_SOURCES:-$SOURCES} " in
      *" $f "*)
         objcopy --remove-section .init_array --remove-section .rela.init_array $B/weak/$f.o $B/weak-noinit/$f.o || exit 1
         CMM_OBJECTS="$CMM_OBJECTS $B/cmm/$f.o"
         WEAK_OBJECTS="$WEAK_OBJECTS $B/weak-noinit/$f.o" ;;
      *) WEAK_OBJECTS="$WEAK_OBJECTS $B/weak/$f.o" ;;
   esac
done
OUT_BIN=${OUT_BIN:-$TOP/qview/qview-cmm.bin}   # next to qview.bin: ../cmm/lib and ../cmm/include are found from it
link_program ()
{
   rm -f $OUT_BIN
   g++ -g -no-pie -Wl,--gc-sections -Wl,--no-demangle $CMM_OBJECTS $WEAK_OBJECTS $B/gcc/*.o $SUPPORT $TOP/asm/libpasm.a \
       $(pkg-config --libs $MODULES) -lffi -ldl -lm -rdynamic -o $OUT_BIN 2> $B/link.err
   grep -o "undefined reference to \`[^']*'" $B/link.err | sed "s/undefined reference to \`//; s/'\$//" | sort -u > $B/undefined.sym
   c++filt < $B/undefined.sym > $B/undefined.txt
   [ -f $OUT_BIN ] && [ ! -s $B/link.err ]
}
SUPPORT=""
if [ "$LIB_INLINE" != "" ]
then
   # INLINE=1: the code of cmm for inline functions and for methods of instances of templates calls
   # functions that the objects of g++ of the same sources need not have (another overload, a method
   # g++ makes inline): one generated file with them, as in ../qedit/build-cmm.sh (cmm/lib-support.py)
   mkdir -p $B/gcc0
   SUPPORT=$B/gcc0/support.o
   # (hidden: the program is linked with -rdynamic - exported functions would all be kept, with
   # what they call: inline code of the headers of gram that qview never uses)
   GXX0="$GXX -std=gnu++17 -fkeep-inline-functions -fno-access-control -ffunction-sections -fdata-sections -fvisibility=hidden"
   USES=""
   for f in ${CMM_SOURCES:-$SOURCES}; do USES="$USES $B/cmm/$f.uses"; done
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
