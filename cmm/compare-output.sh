#!/bin/sh
# Compare generated code before and after a compiler change (docs/refactoring.md, step 2).
#   sh compare-output.sh save DIR    write the pasm text of all test programs to DIR
#   sh compare-output.sh diff DIR    write them again to DIR.new and compare with DIR
# pasm is compared as text without label numbers (Lnn => L; .lst and .o are skipped),
# the compiler messages (*.log) byte by byte. preproc.cc and input/error.c fail on purpose (expected errors).
# Test programs: ../tests/examples, tests-basic, tests-nasm, tests-cmm, ../input
# save keeps a copy of the compiler (DIR.cmm/cmm.bin with links to include and lib); diff first
# writes the old output again with that copy, so a change of the inputs (BIG=1: the sources of
# cmm) between save and diff is no difference
#   CMM=... sh compare-output.sh ...   another compiler binary (default ./cmm.bin)
#   NORM=1 sh compare-output.sh diff DIR   the numbers of the hidden variables of the lowering
#                                      (cm_t12, cm_q3, cm_ret2, ...) are left out of the comparison:
#                                      for a change of the order in which the lowering numbers them
#   FUNCS=1 sh compare-output.sh diff DIR  C, pasm text and LLVM IR are compared by their blocks
#                                      (functions, structures, data), not by their order, and
#                                      without the numbers of labels and hidden variables
#                                      (compare-funcs.py): for a change of the order of the functions
#   BIG=1 sh compare-output.sh ...     also the large inputs (about 2 minutes): the sources of
#                                      cmm itself (C and pasm text), and the programs of
#                                      ../tests/qt4-lib and ../tests/std-real with the real headers
#                                      of libstdc++ and Qt 4 as library headers (pasm text, the
#                                      options of test-qt4-lib.sh); skipped without Qt 4

cd "$(dirname "$0")" || exit 2
TOP=$(pwd)
CMM=${CMM:-$TOP/cmm.bin}

gen ()
{
   OUT=$1
   rm -rf $OUT; mkdir -p $OUT
   for src in ../tests/examples/*.cc tests-basic/*.c tests-nasm/*.c tests-cmm/*.c ../input/*.c
   do
      [ -f $src ] || continue
      b=$(basename $src); b=${b%.*}; d=$(basename $(dirname $src))
      $CMM --pasm-text --pasm $OUT/$d-$b.asm $src > $OUT/$d-$b.asm.log 2>&1 || echo "  pasm failed: $src"
   done
   for f in $OUT/*.asm
   do [ -f $f ] && sed 's/\bL[0-9][0-9]*\b/L/g' $f > $f.nolab
   done
   for f in $OUT/*.log
   do sed -i "s|$OUT/|OUT/|g; s|$(dirname $CMM)/include/|CMM/include/|g" $f   # (the replacement headers next to the compiler)
   done
}

# the large inputs (BIG=1): one run of cmm at a time (with the headers of Qt about 1 GB)
gen_big ()
{
   OUT=$1
   SELF_INC="-I . -I ../utils -I ../cminirt -I ../asm -D PYTHON_GRM"   # as cmm-self.sh
   for src in ../utils/conv.cc ../utils/str.cc ../utils/inf.cc ../utils/textio.cc ../utils/envio.cc \
              $(grep -v '^#' compiler-sources.txt) cmm_main.cc
   do
      b=$(basename $src); b=self-${b%.*}
      $CMM $SELF_INC --c $OUT/$b.c $src > $OUT/$b.c.log 2>&1 || echo "  c failed: $src"
      $CMM --pasm-text $SELF_INC --pasm $OUT/$b.asm $src > $OUT/$b.asm.log 2>&1 || echo "  pasm failed: $src"
   done
   pkg-config --exists QtCore QtGui 2> /dev/null || { echo "  (no Qt 4: the programs with library headers skipped)"; return; }
   SAVE_TOP=$TOP; TOP=$(cd .. && pwd)   # host.sh: TOP = the top directory
   . $TOP/cmm/host/host.sh
   host_probe $OUT/predef.h > /dev/null
   TOP=$SAVE_TOP
   QT_SYS=""
   for d in $(pkg-config --cflags-only-I QtCore QtGui | sed 's/-I//g'); do QT_SYS="$QT_SYS -isystem $d"; done
   for src in ../tests/qt4-lib/*.cc ../tests/std-real/*.cc
   do
      b=$(basename $src); d=$(basename $(dirname $src)); b=$d-${b%.*}
      $CMM --pasm-text --lib-headers --lib-inline -imacros $OUT/predef.h \
         -isystem $TOP/../cminirt/include/cxx-std $QT_SYS $STD -I $TOP/../cminirt -isystem $TOP/../tests/qt4-lib/inc \
         --pasm $OUT/$b.asm $src > $OUT/$b.asm.log 2>&1 || echo "  pasm failed: $src"
   done
   rm -f $OUT/predef.h
}

case "$1" in
save)
   [ -n "$2" ] || { echo "usage: $0 save DIR"; exit 2; }
   OUT=$(realpath -m "$2")
   rm -rf $OUT.cmm; mkdir -p $OUT.cmm
   cp $CMM $OUT.cmm/cmm.bin
   ln -s $TOP/include $OUT.cmm/include; ln -s $TOP/lib $OUT.cmm/lib
   gen $OUT
   echo "  saved to $OUT ($(ls $OUT | grep -vc '\.log$\|\.nolab$') files)"
   ;;
diff)
   [ -n "$2" ] || { echo "usage: $0 diff DIR"; exit 2; }
   OLD=$(realpath -m "$2"); NEW=$OLD.new
   [ -d $OLD ] || { echo "  $OLD does not exist (run save first)"; exit 2; }
   if [ -x $OLD.cmm/cmm.bin ]
   then (CMM=$OLD.cmm/cmm.bin; gen $OLD > /dev/null)   # the old compiler on today's inputs
   fi
   gen $NEW
   n=0
   if [ -n "$NORM" ]
   then
      for f in $OLD/* $NEW/*
      do
         case $f in *.c|*.ll|*.nolab) sed -i 's/\bcm_\([a-z]*\)[0-9][0-9]*\b/cm_\1N/g' $f ;; esac
      done
   fi
   for f in $OLD/*
   do
      b=$(basename $f)
      case $b in *.asm|*.lst|*.o) continue ;; esac
      if [ ! -f $NEW/$b ]
      then echo "  missing: $b"; n=$((n+1))
      elif [ -n "$FUNCS" ] && case $b in *.c|*.ll|*.nolab) true ;; *) false ;; esac
      then
         if ! python3 $TOP/compare-funcs.py $f $NEW/$b > $NEW.funcs 2>&1
         then echo "  differs: $b   ($(tail -1 $NEW.funcs | sed 's/^ *//'))"; sed -n '1,6p' $NEW.funcs; n=$((n+1))
         fi
      elif ! cmp -s $f $NEW/$b
      then echo "  differs: $b   (diff $f $NEW/$b)"; n=$((n+1))
      fi
   done
   for f in $NEW/*
   do
      b=$(basename $f)
      case $b in *.asm|*.lst|*.o) continue ;; esac
      [ -f $OLD/$b ] || { echo "  new: $b"; n=$((n+1)); }
   done
   echo "  $n differences"
   [ $n = 0 ]
   ;;
*)
   echo "usage: $0 save DIR | diff DIR"; exit 2 ;;
esac
