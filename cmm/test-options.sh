#!/bin/sh
# test-options.sh - the options of cmm.bin that change the result of a program
#   --wide-int: tests-options/wide-int.c by --basic and by --pasm, with the option
#               (wide-int.wide.txt) and without it (wide-int.txt)
#   -D, -U, -include, -iquote, -nostdinc: tests-options/preproc.c
#   -c, -S, -o, --listing, --version; the ignored options of gcc; -MD, -MMD, -MF, -MT, -MP
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/options
mkdir -p $OUT
ok=0; fail=0
result ()
{
   if [ "$2" = OK ]; then ok=$((ok + 1)); else fail=$((fail + 1)); fi
   printf "  %-18s %s\n" "$1" "$2"
}
for v in plain wide
do
   if [ $v = wide ]; then opt=--wide-int; exp=tests-options/wide-int.wide.txt; else opt=""; exp=tests-options/wide-int.txt; fi
   $CMM $CMM_FLAGS $opt --basic tests-options/wide-int.c 2>&1 | grep -v '\[cmm\]$\|^cmm: O\.K\.$\|^debug' > $OUT/basic-$v.out
   if cmp -s $OUT/basic-$v.out $exp; then result basic-$v OK; else result basic-$v "FAIL  diff $OUT/basic-$v.out $exp"; fi
   if $CMM $CMM_FLAGS $opt --pasm $OUT/pasm-$v.asm tests-options/wide-int.c > $OUT/pasm-$v.log 2>&1 &&
      gcc -no-pie -w $OUT/pasm-$v.o ../cminirt/cminirt.c -o $OUT/pasm-$v.bin -lm 2>> $OUT/pasm-$v.log
   then
      $OUT/pasm-$v.bin > $OUT/pasm-$v.out 2>&1
      if cmp -s $OUT/pasm-$v.out $exp; then result pasm-$v OK; else result pasm-$v "FAIL  diff $OUT/pasm-$v.out $exp"; fi
   else result pasm-$v "FAIL  $OUT/pasm-$v.log"
   fi
done
# the layout of the classes of the source: of the ABI (as g++) and, with -fno-abi-layout, of C--
for v in abi plain
do
   if [ $v = plain ]; then opt=-fno-abi-layout; exp=tests-options/abi-layout.plain.txt; else opt=""; exp=tests-options/abi-layout.txt; fi
   $CMM $CMM_FLAGS $opt --basic tests-options/abi-layout.cc 2>&1 | grep -v '\[cmm\]$\|^cmm: O\.K\.$\|^debug' > $OUT/layout-basic-$v.out
   if cmp -s $OUT/layout-basic-$v.out $exp; then result layout-basic-$v OK; else result layout-basic-$v "FAIL  diff $OUT/layout-basic-$v.out $exp"; fi
   if $CMM $CMM_FLAGS $opt --pasm $OUT/layout-$v.asm tests-options/abi-layout.cc > $OUT/layout-$v.log 2>&1 &&
      gcc -no-pie -w $OUT/layout-$v.o ../cminirt/cminirt.c -o $OUT/layout-$v.bin -lm 2>> $OUT/layout-$v.log
   then
      $OUT/layout-$v.bin > $OUT/layout-pasm-$v.out 2>&1
      if cmp -s $OUT/layout-pasm-$v.out $exp; then result layout-pasm-$v OK; else result layout-pasm-$v "FAIL  diff $OUT/layout-pasm-$v.out $exp"; fi
   else result layout-pasm-$v "FAIL  $OUT/layout-$v.log"
   fi
done
# a class of the source with an imported class of C++ (the attribute size) as a base or a member
# keeps the layout of C--: the size of the imported class is not in its declaration
exp=tests-options/abi-imported.txt
$CMM $CMM_FLAGS --import-classes --basic tests-options/abi-imported.cc 2>&1 | grep -v '\[cmm\]$\|^cmm: O\.K\.$\|^debug' > $OUT/imported-basic.out
if cmp -s $OUT/imported-basic.out $exp; then result layout-basic-imported OK; else result layout-basic-imported "FAIL  diff $OUT/imported-basic.out $exp"; fi
if $CMM $CMM_FLAGS --import-classes --pasm $OUT/imported.asm tests-options/abi-imported.cc > $OUT/imported.log 2>&1 &&
   gcc -no-pie -w $OUT/imported.o ../cminirt/cminirt.c -o $OUT/imported.bin -lm 2>> $OUT/imported.log
then
   $OUT/imported.bin > $OUT/imported-pasm.out 2>&1
   if cmp -s $OUT/imported-pasm.out $exp; then result layout-pasm-imported OK; else result layout-pasm-imported "FAIL  diff $OUT/imported-pasm.out $exp"; fi
else result layout-pasm-imported "FAIL  $OUT/imported.log"
fi
# the preprocessor: -D and -U in their order, -include (two files, the second uses the first),
# -iquote; -nostdinc: a header of the directory include beside cmm.bin is not found
PP="-DGONE -UGONE -DKEPT=5 -include tests-options/inc/first.h -include tests-options/inc/second.h -iquote tests-options/inc"
$CMM $CMM_FLAGS $PP --basic tests-options/preproc.c 2>&1 | grep -v '\[cmm\]$\|^cmm: O\.K\.$\|^debug' > $OUT/preproc.out
if cmp -s $OUT/preproc.out tests-options/preproc.txt; then result preproc OK; else result preproc "FAIL  diff $OUT/preproc.out tests-options/preproc.txt"; fi
out=$($CMM $CMM_FLAGS $PP --basic tests-options/preproc.c 2>&1)
case "$out" in *"found ./include/stdio.h"*) result stdinc OK ;; *) result stdinc "FAIL  stdio.h of include not read" ;; esac
out=$($CMM $CMM_FLAGS -nostdinc $PP --basic tests-options/preproc.c 2>&1)
case "$out" in *"found ./include/stdio.h"*) result nostdinc "FAIL  stdio.h of include read" ;; *) result nostdinc OK ;; esac
# the output in the style of gcc: -c -o FILE (a name that does not end with .o), -S -oFILE,
# --listing; -c alone: the name of the source with .o in the current directory; -o alone: an error
G=$OUT/gcc
mkdir -p $G
rm -f $G/*
A=$(pwd)
case "$CMM" in /*) ACMM=$CMM ;; *) ACMM=$A/$CMM ;; esac
$CMM $CMM_FLAGS -c -o $G/w.c.obj --listing $G/w.list tests-options/wide-int.c > $G/c.log 2>&1
if [ -s $G/w.c.obj ] && [ -s $G/w.list ] && [ ! -f $G/w.c.obj.cmm-tmp.o ] && [ "$(ls $G | wc -l)" = 3 ] &&
   gcc -no-pie -w $G/w.c.obj ../cminirt/cminirt.c -o $G/w.bin -lm 2>> $G/c.log && $G/w.bin | cmp -s - tests-options/wide-int.txt
then result gcc-c OK; else result gcc-c "FAIL  $G/c.log"; fi
$CMM $CMM_FLAGS -S -o$G/w.s tests-options/wide-int.c > $G/s.log 2>&1
if grep -q "main" $G/w.s 2> /dev/null && [ ! -f $G/w.o ]; then result gcc-S OK; else result gcc-S "FAIL  $G/s.log"; fi
(cd $G && $ACMM $CMM_FLAGS -c $A/tests-options/wide-int.c > name.log 2>&1)
if [ -s $G/wide-int.o ]; then result gcc-name OK; else result gcc-name "FAIL  $G/name.log"; fi
out=$($CMM $CMM_FLAGS -o $G/prog tests-options/wide-int.c 2>&1)
case "$out" in *"linking is not done by cmm"*) result gcc-link OK ;; *) result gcc-link "FAIL  $(echo "$out" | tail -1)" ;; esac
case "$($CMM --version 2>&1)" in "cmm ("*) result version OK ;; *) result version FAIL ;; esac
# options of gcc that are read and ignored (-v names them); an unknown --option is an error
out=$($CMM $CMM_FLAGS -v -O2 -g -Wall -std=gnu++17 -fno-exceptions -m64 -pipe -c -o $G/ign.o tests-options/wide-int.c 2>&1)
case "$out" in *"the option -O2 is ignored"*"the option -m64 is ignored"*"cmm: O.K."*) result gcc-ignored OK ;; *) result gcc-ignored "FAIL  $(echo "$out" | tail -1)" ;; esac
out=$($CMM $CMM_FLAGS --no-such-option -c -o $G/ign.o tests-options/wide-int.c 2>&1)
case "$out" in *"Unknown option --no-such-option"*) result unknown OK ;; *) result unknown "FAIL  $(echo "$out" | tail -1)" ;; esac
# dependencies for make: -MD (FILE.d beside the output, all the files), -MMD -MF -MT -MP
# (without the headers of the compiler)
$CMM $CMM_FLAGS -MD -c -o $G/dep.o $PP tests-options/preproc.c > $G/dep.log 2>&1
if grep -q "^$G/dep.o: tests-options/preproc.c" $G/dep.d 2> /dev/null && grep -q "tests-options/inc/quoted.h" $G/dep.d &&
   grep -q "tests-options/inc/first.h" $G/dep.d && grep -q "include/cmm.h" $G/dep.d
then result dep-MD OK; else result dep-MD "FAIL  $G/dep.d"; fi
$CMM $CMM_FLAGS -MMD -MP -MF $G/user.dep -MT one -MT two -c -o $G/dep.o $PP tests-options/preproc.c > $G/dep.log 2>&1
if grep -q "^one two: tests-options/preproc.c" $G/user.dep 2> /dev/null && grep -q "^tests-options/inc/quoted.h:$" $G/user.dep &&
   ! grep -q "include/cmm.h\|cmm-containers.h" $G/user.dep
then result dep-MMD OK; else result dep-MMD "FAIL  $G/user.dep"; fi
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
