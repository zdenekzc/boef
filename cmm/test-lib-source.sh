#!/bin/sh
# test-lib-source.sh (make test-lib-source) - sources compiled with --lib-headers (every
# included file is a library header; the code of the headers is in objects of g++):
#   tests-libsrc/X.cc with X-impl.cpp: cmm.bin --lib-headers --pasm, linked
#       with X-impl.cpp compiled by g++, output against X.txt
#   tests-libsrc/X.cc without X-impl.cpp: only compiled (the object must be written)
#   a line "// cmm-options: ..." of X.cc: more options of cmm (-isystem DIR: the headers of the
#       library are there, the other headers belong to the program - their inline code is cmm's)
#   tests-libsrc/X.c: a source of C (the rules of C: C99 and GNU forms), linked by gcc alone,
#       output against X.txt (-I ../toaru-compile/include: stdarg.h of the builtins of cmm)

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/lib-source
mkdir -p $OUT
ok=0; fail=0
for src in tests-libsrc/*.cc tests-libsrc/*.c
do
   p=$(basename $src); p=${p%.*}
   rm -f $OUT/$p.o $OUT/$p
   OPTS=$(sed -n 's|^// cmm-options: ||p' $src)
   if ! $CMM --lib-headers $OPTS --pasm $OUT/$p.asm $src > $OUT/$p.log 2>&1 || [ ! -f $OUT/$p.o ]
   then r="FAIL  cmm: $(grep -m1 -i ' error' $OUT/$p.log | cut -c1-110)"
   elif [ "${src%.c}" != "$src" ]
   then
      if ! gcc -no-pie $OUT/$p.o -o $OUT/$p -lm 2> $OUT/$p.err
      then r="FAIL  gcc: $(grep -m1 -i 'error\|undefined' $OUT/$p.err | cut -c1-110)"
      elif $OUT/$p > $OUT/$p.out 2>&1 && cmp -s $OUT/$p.out tests-libsrc/$p.txt
      then r="OK"
      else r="FAIL  output (diff $OUT/$p.out tests-libsrc/$p.txt)"
      fi
   elif [ ! -f tests-libsrc/$p-impl.cpp ]
   then r="OK    (compiled)"
   elif ! g++ -w -no-pie tests-libsrc/$p-impl.cpp $OUT/$p.o -o $OUT/$p 2> $OUT/$p.err
   then r="FAIL  g++: $(grep -m1 -i 'error\|undefined' $OUT/$p.err | cut -c1-110)"
   elif $OUT/$p > $OUT/$p.out 2>&1 && cmp -s $OUT/$p.out tests-libsrc/$p.txt
   then r="OK"
   else r="FAIL  output (diff $OUT/$p.out tests-libsrc/$p.txt)"
   fi
   case $r in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-12s %s\n" $p "$r"
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
