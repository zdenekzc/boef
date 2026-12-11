#!/bin/sh
# Programy, ktere cmm musi odmitnout: tests-errors/*.c, prvni radek "// error: TEXT" -
# cmm.bin --pasm skonci chybou a vypise TEXT (docs/language-limits.md)
#   sh test-errors.sh            vsechny
#   sh test-errors.sh op-and     jen vybrane

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/${TEST_PREFIX}errors
mkdir -p $OUT

PROGRAMS="${*:-$(cd tests-errors && ls *.c | sed 's/\.c$//')}"
ok=0; fail=0
for p in $PROGRAMS
do
   src=tests-errors/$p.c
   want=$(head -1 $src | sed 's|^// error: ||')
   if $CMM --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1
   then r="FAIL  cmm prelozil bez chyby (cekano: $want)"
   elif grep -F -q -- "$want" $OUT/$p.log
   then r="OK"
   else r="FAIL  jina chyba: $(grep -m1 'error' $OUT/$p.log | cut -c1-120)"
   fi
   case $r in OK) ok=$((ok + 1)) ;; *) fail=$((fail + 1)) ;; esac
   printf "  %-18s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
