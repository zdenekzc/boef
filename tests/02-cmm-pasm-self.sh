#!/bin/sh
# 02-cmm-pasm-self.sh - _output/cmm-pasm-self/: cmm prelozeny sam sebou generatorem pasm
#   (cmm/cmm-self.sh): cmm.bin --pasm => objekty primo z knihovny pasm (i knihovna
#   pasm ../asm/*.c), gcc jen cminirt.c a linkovani => cmm-self.bin;
#   ten prelozi priklady (--pasm, gcc -no-pie) a znovu sve zdroje - .asm a .lst musi
#   byt shodne (pevny bod)

. "$(dirname "$0")/common.sh"
begin cmm-pasm-self

D=$V/cmm-pasm-self; mkdir -p $D/cmm $D/examples
if sh cmm/cmm-self.sh ./cmm.bin $T/self1 > /dev/null 2>&1
then
   cp $T/self1/*.asm $T/self1/cmm-self.bin $D/cmm/
   ln -sfn ../../../cmm/include $D/cmm/include   # nahradni hlavicky C-- vedle prekladace
   for p in $X86
   do
      $D/cmm/cmm-self.bin --pasm $D/examples/$p.asm $(src_of $p) > /dev/null 2>&1 &&
         gcc -no-pie $D/examples/$p.o $T/cminirt.o -o $D/examples/$p.bin -lm 2> /dev/null
      rm -f $D/examples/$p.o
      run $D/examples $p
   done
   sh cmm/cmm-self.sh $D/cmm/cmm-self.bin $T/self2 > /dev/null 2>&1 &&
      (cd $T/self1 && for f in *.asm *.lst; do cmp -s $f $T/self2/$f || exit 1; done) && echo "pevny-bod" >> $T/ok
fi
report cmm-pasm-self "cmm prelozeny sam sebou generatorem pasm (cmm/*.asm, cmm-self.bin; examples - .asm z cmm-self.bin --pasm)"
finish
