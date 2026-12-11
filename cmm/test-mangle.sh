#!/bin/sh
# --mangle=itanium (docs/plan.md step 7.15): the programs of tests-basic compiled by the pasm
# generator with function and method names by the Itanium ABI (since 7.24 also constructors C1
# and destructors D1) give the same output; the names are readable by c++filt (labels in the .asm text)
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/mangle
mkdir -p $OUT
ok=0; fail=0
for src in tests-basic/*.c
do
   p=$(basename $src .c)
   want=tests-basic/$p.txt
   [ -f $want ] || continue
   r="OK"
   rm -f $OUT/$p.o
   if ! $CMM --mangle=itanium --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1; then r="FAIL  cmm"
   elif ! gcc -no-pie -w -I ../cminirt $OUT/$p.o ../cminirt/cminirt.c -o $OUT/$p -lm > $OUT/$p.gcc 2>&1; then r="FAIL  gcc"
   elif ! (cd tests-basic && ../$OUT/$p) > $OUT/$p.out 2>&1 || ! cmp -s $OUT/$p.out $want; then r="FAIL  output (diff $OUT/$p.out $want)"
   fi
   case $r in OK) ok=$((ok+1)) ;; *) fail=$((fail+1)); echo "  $p $r" ;; esac
done
# name of an overloaded function for c++filt
if ! grep -q "_Z8pick_inti" $OUT/tploverload.asm; then echo "  tploverload: missing name _Z8pick_inti"; fail=$((fail+1)); fi
# constructor and destructor (step 7.24): string::string(char const*), string::~string()
if ! grep -q "_ZN6stringC1EPKc" $OUT/classargs.asm || ! grep -q "_ZN6stringD1Ev" $OUT/classargs.asm; then
   echo "  classargs: missing _ZN6stringC1EPKc / _ZN6stringD1Ev"; fail=$((fail+1)); fi
echo "  $ok OK, $fail FAIL"
[ $fail -eq 0 ]
