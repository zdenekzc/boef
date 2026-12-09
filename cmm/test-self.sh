#!/bin/sh
# test-self.sh (make test-self) - samopreklad cmm generatorem pasm (cmm-self.sh):
#   1. cmm.bin prelozi zdroje cmm i knihovnu pasm (../asm/*.c) => objekty primo,
#      gcc jen cminirt.c a linkovani => ../_build/self/pasm1/cmm-self.bin
#   2. cmm-self.bin prelozi priklady z ../tests/examples (--pasm, gcc -no-pie), vystup
#      se porovna se vzorem (tests/examples/expected; quicksort, heapsort - posledni
#      radek O.K.)
#   3. pevny bod: cmm-self.bin prelozi zdroje cmm znovu (../_build/self/pasm2) -
#      .asm a .lst musi byt bajtove shodne s krokem 1

cd "$(dirname "$0")" || exit 2
fail=0
S1=../_build/self/pasm1
S2=../_build/self/pasm2
EX=../tests/examples

echo "samopreklad: cmm.bin => pasm (i knihovna pasm) => objekty primo"
sh cmm-self.sh ./cmm.bin $S1 || exit 1

echo "priklady: cmm-self.bin --pasm"
T=../_build/self/examples
rm -rf $T; mkdir -p $T
gcc -std=gnu11 -w -c ../cminirt/cminirt.c -o $T/cminirt.o || exit 1
ok=0; bad=""
# jako X86 v ../tests/common.sh
for p in dama jezdec quicksort heapsort veze avl btree classes dtors floats objcopy strings defaults chars dyncast sequence dictionary pointers fixes
do
   f=$EX/$p.cc
   if $S1/cmm-self.bin --pasm $T/$p.asm $f > $T/$p.log 2>&1 &&
      gcc -no-pie $T/$p.o $T/cminirt.o -o $T/$p.bin -lm 2>> $T/$p.log &&
      (cd $T && timeout 10 ./$p.bin > $p.out 2>&1)
   then
      if [ -f $EX/expected/$p.txt ]
      then cmp -s $T/$p.out $EX/expected/$p.txt
      else [ "$(tail -n 1 $T/$p.out)" = "O.K." ]
      fi && { ok=$((ok+1)); continue; }
   fi
   bad="$bad $p"
done
if [ -z "$bad" ]
then echo "  OK    $ok programu, vystup = vzor"
else echo "  FAIL  vystup se lisi od vzoru:$bad"; fail=1
fi

echo "pevny bod: cmm-self.bin => pasm"
rm -rf $S2
sh cmm-self.sh $S1/cmm-self.bin $S2 || exit 1
n=0; diff=""
for f in $S1/*.asm $S1/*.lst
do
   n=$((n+1))
   cmp -s $f $S2/$(basename $f) || diff="$diff $(basename $f)"
done
if [ -z "$diff" ]
then echo "  OK    $n souboru (asm lst) shodnych (cmm.bin a cmm-self.bin)"
else echo "  FAIL  lisi se:$diff"; fail=1
fi
[ $fail = 0 ]
