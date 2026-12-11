#!/bin/sh
# Test of the pasm generator (instr-pasm.cc): ../tests/examples/*.cc, tests-nasm/*.c, tests-basic/*.c
# => cmm.bin --pasm x.asm (instruction lists, pasm library => x.o, x.lst) => gcc -no-pie
# => output against the expected text
#   sh test-pasm.sh            all programs
#   sh test-pasm.sh dama       selected programs only

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}   # CMM=../_build/self/pasm1/cmm-self.bin - self-compiled cmm (cmm-self.sh)
OUT=../_build/test/${TEST_PREFIX}pasm   # TEST_PREFIX=pself- (test-self.sh)
mkdir -p $OUT

PROGRAMS="${*:-dama jezdec quicksort heapsort veze avl btree classes dtors floats objcopy strings defaults chars dyncast sequence dictionary pointers $(cd tests-nasm 2>/dev/null && ls *.c | sed 's/\.c$//') $(cd tests-cmm 2>/dev/null && ls *.c | sed 's/\.c$//') $(cd tests-basic 2>/dev/null && ls *.c | sed 's/\.c$//')}"
# output against the expected text; quicksort, heapsort (random data, no pattern) - last line O.K.
same ()
{
   if [ -f "$2" ]; then cmp -s "$1" "$2"; else [ "$(tail -n 1 "$1")" = "O.K." ]; fi
}

# x.o (written by cmm.bin) => x
link_prog ()
{
   gcc -no-pie $OUT/$1.o ../cminirt/cminirt.c -I ../cminirt -o $OUT/$1 -lm 2> $OUT/$1.err
}

# phase 1 (printed text, CMM_PASM=text) gives the same object and listing as phase 2 (nodes)
same_phases ()
{
   mkdir -p $OUT/text
   CMM_PASM=text $CMM --pasm $OUT/text/$1.asm $2 > /dev/null 2>&1 &&
      cmp -s $OUT/$1.o $OUT/text/$1.o && cmp -s $OUT/$1.lst $OUT/text/$1.lst
}

ok=0; fail=0
for p in $PROGRAMS
do
   # tests-cmm/x.skip: generators that skip the test; token "plain" = skipped with --plain-classes
   if [ -f tests-cmm/$p.skip ] && grep -qw "pasm" tests-cmm/$p.skip
   then printf "  %-11s %s\n" $p "skipped (pasm - tests-cmm/$p.skip)"; continue
   fi
   if [ -n "$CMM_PLAIN_CLASSES" ] && [ -f tests-cmm/$p.skip ] && grep -qw plain tests-cmm/$p.skip
   then printf "  %-11s %s\n" $p "skipped (plain-classes - tests-cmm/$p.skip)"; continue
   fi
   if [ -f tests-nasm/$p.c ]
   then src=tests-nasm/$p.c; exp=tests-nasm/$p.txt
   elif [ -f tests-cmm/$p.c ]
   then src=tests-cmm/$p.c; exp=tests-cmm/$p.txt
   elif [ -f tests-basic/$p.c ]
   then src=tests-basic/$p.c; exp=tests-basic/$p.txt
   else src=../tests/examples/$p.cc; exp=../tests/examples/expected/$p.txt
   fi
   rm -f $OUT/$p.o
   if $CMM --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1
   then
      if link_prog $p
      then
         if timeout 10 ./$OUT/$p > $OUT/$p.out 2>&1 && same $OUT/$p.out $exp
         then r="OK"
            if ! same_phases $p $src
            then r="FAIL  phase 1 (CMM_PASM=text) != phase 2: .o or .lst"
            fi
         else r="FAIL  output (diff $OUT/$p.out $exp)"
         fi
      else r="FAIL  gcc: $(head -1 $OUT/$p.err | cut -c1-110)"
      fi
   else r="FAIL  cmm: $(grep -m1 -i 'error' $OUT/$p.log | cut -c1-110)"
   fi
   case $r in OK) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-11s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
