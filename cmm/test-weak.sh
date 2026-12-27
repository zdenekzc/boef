#!/bin/sh
# Template instances with separate compilation (docs/plan.md step 7.16): tests-weak/weak-a.c and
# weak-b.c use the same instances (Sequence <int>, twice <int>); each unit separately, then linking.
# Explicit instances and extern template (step 7.19): tests-weak/expl-a.c, expl-b.c.
# The instances are weak symbols (nm: W) - one copy after linking; until 2026-12-24 only with
# --weak-instances (otherwise static / local in every file).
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
for mode in weak
do
   opt=""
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
if nm $OUT/expl-b.o | grep -q " [TtWw] _ZN3BoxIiE5twiceEv"; then echo "  nm: Box <int>::twice in expl-b"; fail=$((fail+1)); fi
# a method of an instance is a weak symbol; one copy in the linked program
if ! nm $OUT/weak-a.o | grep -q " W _ZN8SequenceIiE3addERKi"; then echo "  nm: Sequence <int>::add is not weak"; fail=$((fail+1)); fi
echo "  $ok OK, $fail FAIL"
[ $fail -eq 0 ]
