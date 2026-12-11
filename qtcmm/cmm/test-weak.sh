#!/bin/sh
# Template instances with separate compilation (docs/plan.md step 7.16): tests-weak/weak-a.c and
# weak-b.c use the same instances (Sequence <int>, twice <int>); each unit separately, then linking.
# Explicit instances and extern template (step 7.19): tests-weak/expl-a.c, expl-b.c.
# Without an option: instances local to the file; --weak-instances: weak symbols (nm: W).
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/weak
R=../cminirt
mkdir -p $OUT
ok=0; fail=0
rm -f $OUT/*.o
check ()   # name, link command, expected output
{
   if ! eval "$2" > $OUT/$1.link 2>&1; then echo "  $1 FAIL  linking ($OUT/$1.link)"; fail=$((fail+1)); return; fi
   if ! $OUT/$1 > $OUT/$1.out 2>&1 || ! cmp -s $OUT/$1.out $3; then echo "  $1 FAIL  output"; fail=$((fail+1)); return; fi
   ok=$((ok+1))
}
for mode in local weak
do
   opt=""; [ $mode = weak ] && opt="--weak-instances"
   for f in a b
   do
      $CMM $opt --pasm $OUT/$mode-$f.asm tests-weak/weak-$f.c > $OUT/$mode-$f.pasm.log 2>&1
   done
   check $mode-pasm "gcc -no-pie $OUT/$mode-a.o $OUT/$mode-b.o $R/cminirt.c -I $R -o $OUT/$mode-pasm -lm" tests-weak/weak.txt
done
# explicit instances (step 7.19): expl-a.c template class Box <int>; ..., expl-b.c extern template
for f in a b
do
   $CMM --pasm $OUT/expl-$f.asm tests-weak/expl-$f.c > $OUT/expl-$f.pasm.log 2>&1
done
check expl-pasm "gcc -no-pie $OUT/expl-a.o $OUT/expl-b.o $R/cminirt.c -I $R -o $OUT/expl-pasm -lm" tests-weak/expl.txt
# extern template: unit b has no bodies (only U)
if nm $OUT/expl-b.o | grep -q " [TtWw] Box_int_twice"; then echo "  nm: Box_int_twice in expl-b"; fail=$((fail+1)); fi
# --weak-instances: the method of an instance is a weak symbol
if ! nm $OUT/weak-a.o | grep -q " W Sequence_int_add"; then echo "  nm: Sequence_int_add is not weak"; fail=$((fail+1)); fi
echo "  $ok OK, $fail FAIL"
[ $fail -eq 0 ]
