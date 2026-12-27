#!/bin/sh
# Test interpretu basic: cmm.bin --basic x.cc (prochazi strom, nic se nepreklada)
#   ../tests/examples/*.cc  proti ../tests/examples/expected/*.txt
#   tests-nasm/*.c          proti tests-nasm/*.txt
#   tests-basic/*.c         proti tests-basic/*.txt (zruseni lokalnich promennych, lower-lifetime.cc)
#   programy bez vzoru: jen navratovy kod 0
#   sh test-basic.sh            vsechny programy
#   sh test-basic.sh dama avl   jen vybrane
#
# Vystup programu = stdout a stderr v jednom souboru (poradi jako v terminalu). Hlasky samotneho cmm.bin na
# stderr se vynechavaji (radky s "[cmm]", "cmm: O.K." a "cmm: ..." z hlaseni o parseru).
#

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}   # CMM=../_build/self/s1/cmm-self.bin - samoprelozeny cmm (cmm-self.sh)
CMM="$CMM ${CMM_FLAGS:-}"   # CMM_FLAGS: options added to every call of cmm (CMM_FLAGS=--wide-int)
OUT=../_build/test/${TEST_PREFIX}basic
mkdir -p $OUT


PROGRAMS="${*:-dama jezdec avl btree veze classes chars floats objcopy sequence dictionary dyncast cout cmmfeat defaults dtors heapsort intmodel quicksort strings pointers $(cd tests-nasm 2>/dev/null && ls *.c | sed 's/\.c$//') $(cd tests-basic 2>/dev/null && ls *.c | sed 's/\.c$//')}"
ok=0; fail=0
for p in $PROGRAMS
do
   if [ -f tests-nasm/$p.c ]
   then src=tests-nasm/$p.c; exp=tests-nasm/$p.txt
   elif [ -f tests-basic/$p.c ]
   then src=tests-basic/$p.c; exp=tests-basic/$p.txt
   else src=../tests/examples/$p.cc; exp=../tests/examples/expected/$p.txt
   fi
   # tests-basic/x.skip se slovem basic: program interpret zatim neumi
   if [ -f tests-basic/$p.skip ] && grep -qw basic tests-basic/$p.skip
   then printf "  %-11s %s\n" $p "vynechano (tests-basic/$p.skip)"; continue
   fi
   # stdout i stderr programu do jednoho souboru (poradi jako v terminalu: cerr flushuje cout)
   if $CMM --basic $src > $OUT/$p.raw 2>&1
   then
      grep -v '\[cmm\]$\|^cmm: O\.K\.$\|: cmm: ' $OUT/$p.raw > $OUT/$p.all
      if [ -f $exp ]
      then
         if cmp -s $OUT/$p.all $exp; then r="OK"; else r="FAIL  vystup (diff $OUT/$p.all $exp)"; fi
      else r="OK    (bez vzoru)"
      fi
   else r="FAIL  rc=$? $(grep -v '\[cmm\]$' $OUT/$p.raw | head -1 | cut -c1-100)"
   fi
   case $r in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-11s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
