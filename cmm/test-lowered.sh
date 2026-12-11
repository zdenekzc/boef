#!/bin/sh
# --dump-lowered: AST pred backendy (po semantickych pruchodech a loweringu) jako text C--
# (dump.cc ToLowered); tests-lowered/X.c => vystup proti tests-lowered/X.txt
#   sh test-lowered.sh          vsechny
#   sh test-lowered.sh lowered  jen vybrane
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/lowered
mkdir -p $OUT
PROGRAMS="${*:-$(cd tests-lowered && ls *.c | sed 's/\.c$//')}"
ok=0; fail=0
for p in $PROGRAMS
do
   if $CMM --dump-lowered $OUT/$p.txt tests-lowered/$p.c > $OUT/$p.log 2>&1
   then
      if cmp -s $OUT/$p.txt tests-lowered/$p.txt
      then r="OK"
      else r="FAIL  vystup (diff $OUT/$p.txt tests-lowered/$p.txt)"
      fi
   else r="FAIL  cmm: $(grep -m1 -i 'error' $OUT/$p.log | cut -c1-100)"
   fi
   case $r in OK) ok=$((ok + 1)) ;; *) fail=$((fail + 1)) ;; esac
   printf "  %-12s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
