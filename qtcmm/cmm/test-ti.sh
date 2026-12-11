#!/bin/sh
# Soubor instanci .ti (docs/plan.md bod 7.17): tests-weak/weak-a.c a weak-b.c prelozene s --ti
# (metody instanci Sequence <int> jen jako deklarace), zaverecny krok cmm --instances prelozi
# instance jednou; linkovani a vystup (pasm). Instance funkcnich sablon (bod 7.20):
# tests-weak/tif-a.c, tif-b.c. Samopreklad: TI=1 sh cmm-self.sh
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/ti
R=../cminirt
mkdir -p $OUT
ok=0; fail=0
result ()   # nazev, linkovani, ocekavany vystup
{
   if ! eval "$2" > $OUT/$1.link 2>&1; then echo "  $1 FAIL  linkovani ($OUT/$1.link)"; fail=$((fail+1)); return; fi
   if ! $OUT/$1 > $OUT/$1.out 2>&1 || ! cmp -s $OUT/$1.out $3; then echo "  $1 FAIL  vystup"; fail=$((fail+1)); return; fi
   ok=$((ok+1))
}
# weak: metody instanci trid (Sequence <int>); tif: instance funkcnich sablon z tif.h (bod 7.20,
# radky F), tif-itanium: i pretizene vzory (pick) - jmena nezavisi na poradi
for set in weak tif tif-itanium
do
   base=${set%-itanium}; mopt=""; [ $set = tif-itanium ] && mopt="--mangle=itanium"
   for g in pasm
   do
      n=$set-$g
      rm -f $OUT/$n-*.o
      ti=$OUT/$n.ti
      rm -f $ti $ti.cc
      objs=""
      for f in a b ti
      do
         if [ $f = ti ]; then src="--instances $ti"; opt="$mopt"; else src=tests-weak/$base-$f.c; opt="$mopt --ti $ti"; fi
         $CMM $opt --pasm $OUT/$n-$f.asm $src > $OUT/$n-$f.log 2>&1
         objs="$objs $OUT/$n-$f.o"
      done
      # jednotky nemaji tela instanci (jen zaverecny krok)
      if nm $OUT/$n-a.o 2>/dev/null | grep -q " [Tt] \(Sequence_int_add\|tsq_int\)$"; then echo "  $n: telo instance v jednotce"; fail=$((fail+1)); fi
      [ $set = tif-itanium ] && ! grep -q "^F.*pick" $ti && { echo "  $n: pick neni v .ti"; fail=$((fail+1)); }
      ld="gcc -no-pie"
      result ti-$n "$ld $objs $R/cminirt.c -I $R -o $OUT/ti-$n -lm" tests-weak/$base.txt
   done
done
# kontrola ODR (bod 7.18): jina definice vzoru v jednotkach (-D ODR_BIG), proti hlavicce v zaverecnem
# kroku, specializace jen v jedne jednotce (-D ODR_SPEC) => chyba zaverecneho kroku; stejna definice => O.K.
odr ()   # nazev, ocekavano (ok / ODR), prikazy jednotek ... ; posledni argument: volby zaverecneho kroku
{
   name=$1; want=$2; shift 2
   ti=$OUT/$name.ti; rm -f $ti $ti.cc
   while [ $# -gt 1 ]; do $CMM --ti $ti --pasm $OUT/$name.asm $1 > $OUT/$name.log 2>&1 || { echo "  $name FAIL  jednotka"; fail=$((fail+1)); return; }; shift; done
   if $CMM $1 --instances $ti --pasm $OUT/$name-ti.asm > $OUT/$name-ti.log 2>&1; then got=ok; else got=err; fi
   if [ $want = ok ] && [ $got = ok ]; then ok=$((ok+1)); return; fi
   if [ $want = ODR ] && [ $got = err ] && grep -q "error: ODR" $OUT/$name-ti.log; then ok=$((ok+1)); return; fi
   echo "  $name FAIL  ocekavano $want ($OUT/$name-ti.log)"; fail=$((fail+1))
}
odr odr-same ok   tests-weak/odr-a.c tests-weak/odr-b.c ""
odr odr-units ODR tests-weak/odr-a.c "-D ODR_BIG tests-weak/odr-b.c" ""
odr odr-final ODR tests-weak/odr-a.c "-D ODR_BIG"
odr odr-spec ODR  tests-weak/odr-c.c "-D ODR_SPEC tests-weak/odr-c.c" ""
odr odr-func ODR  tests-weak/odr-d.c "-D ODR_FUNC tests-weak/odr-d.c" ""
odr odr-func-final ODR tests-weak/odr-d.c "-D ODR_FUNC"
odr odr-arg-same ok tests-weak/odr-e.c tests-weak/odr-e.c ""
odr odr-arg ODR    tests-weak/odr-e.c "-D ODR_PT tests-weak/odr-e.c" ""
odr odr-arg-final ODR tests-weak/odr-e.c "-D ODR_PT"
echo "  $ok OK, $fail FAIL"
[ $fail -eq 0 ]
