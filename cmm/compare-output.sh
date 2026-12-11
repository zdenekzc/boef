#!/bin/sh
# Compare generated code before and after a compiler change (docs/refactoring.md, step 2).
#   sh compare-output.sh save DIR    write the pasm text of all test programs to DIR
#   sh compare-output.sh diff DIR    write them again to DIR.new and compare with DIR
# pasm is compared as text without label numbers (Lnn => L; .lst and .o are skipped),
# the compiler messages (*.log) byte by byte. preproc.cc and input/error.c fail on purpose (expected errors).
# Test programs: ../tests/examples, tests-basic, tests-nasm, tests-cmm, ../input
#   CMM=... sh compare-output.sh ...   another compiler binary (default ./cmm.bin)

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
      CMM_PASM=text $CMM --pasm $OUT/$d-$b.asm $src > $OUT/$d-$b.asm.log 2>&1 || echo "  pasm failed: $src"
   done
   for f in $OUT/*.asm
   do [ -f $f ] && sed 's/\bL[0-9][0-9]*\b/L/g' $f > $f.nolab
   done
   for f in $OUT/*.log
   do sed -i "s|$OUT/|OUT/|g" $f
   done
}

case "$1" in
save)
   [ -n "$2" ] || { echo "usage: $0 save DIR"; exit 2; }
   OUT=$(realpath -m "$2")
   gen $OUT
   echo "  saved to $OUT ($(ls $OUT | grep -vc '\.log$\|\.nolab$') files)"
   ;;
diff)
   [ -n "$2" ] || { echo "usage: $0 diff DIR"; exit 2; }
   OLD=$(realpath -m "$2"); NEW=$OLD.new
   [ -d $OLD ] || { echo "  $OLD does not exist (run save first)"; exit 2; }
   gen $NEW
   n=0
   for f in $OLD/*
   do
      b=$(basename $f)
      case $b in *.asm|*.lst|*.o) continue ;; esac
      if [ ! -f $NEW/$b ]
      then echo "  missing: $b"; n=$((n+1))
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
