#!/bin/sh
# test-self.sh (make test-self) - self compilation of cmm (cmm-self.sh) with the pasm generator:
#   1. cmm.bin (g++) compiles the sources of cmm and of the pasm library (../asm/*.c) with
#      --pasm, gcc compiles only cminirt-host.cc and cminirt.c => ../_build/self/pasm1/cmm-self.bin
#   2. tests with cmm-self.bin: test-pasm.sh (outputs in ../_build/test/pself-pasm)
#   3. fixed point: cmm-self.bin compiles the sources again (../_build/self/pasm2) - .asm and
#      .lst must be byte identical to step 1

cd "$(dirname "$0")" || exit 2
fail=0

# tests <prekladac> <prefix> - testy generatoru s danym cmm
tests ()
{
   CMM=$1; TEST_PREFIX=$2; export CMM TEST_PREFIX
   for t in "pasm:sh test-pasm.sh"
   do
      name=${t%%:*}; cmd=${t#*:}
      r=$($cmd 2>&1 | tail -1)
      printf "  %-7s %s\n" $name "$r"
      case $r in *" 0 FAIL") ;; *) fail=1 ;; esac
   done
   unset CMM TEST_PREFIX
}

# self <s1> <s2> <extensions> <description> <prefix> - self compilation, tests, fixed point
self ()
{
   s1=$1; s2=$2; exts=$3
   echo "self compilation: cmm.bin => $4"
   rm -rf $s1   # old files (deleted sources) would disturb the fixed point
   sh cmm-self.sh ./cmm.bin $s1 || { fail=1; return; }
   tests $s1/cmm-self.bin $5

   echo "fixed point: cmm-self.bin => $4"
   rm -rf $s2
   sh cmm-self.sh $s1/cmm-self.bin $s2 || { fail=1; return; }
   n=0; diff=""
   for ext in $exts
   do
      for f in $s1/*.$ext
      do
         n=$((n+1))
         cmp -s $f $s2/$(basename $f) || diff="$diff $(basename $f)"
      done
   done
   if [ -z "$diff" ]
   then echo "  OK    $n files ($exts) identical (cmm.bin and cmm-self.bin)"
   else echo "  FAIL  differ:$diff"; fail=1
   fi
}

self ../_build/self/pasm1 ../_build/self/pasm2 "asm lst" "pasm (with the pasm library) => objects" pself-
[ $fail = 0 ]
