#!/bin/sh
# 01-cmm-pasm.sh - _output/cmm-pasm/: C-- => pasm (cmm.bin --pasm): program jako
#   seznam instrukci (asm/asmlist.h), knihovna pasm => objekt ELF64, vypis .lst,
#   text .asm (AsmPrint); gcc -no-pie; gram/gram.bin

. "$(dirname "$0")/common.sh"
begin cmm-pasm

D=$V/cmm-pasm/examples; mkdir -p $D
for p in $X86
do
   ./cmm/cmm.bin --pasm $D/$p.asm $(src_of $p) > /dev/null 2>&1 &&
      gcc -no-pie $D/$p.o $T/cminirt.o -o $D/$p.bin -lm 2> /dev/null
   rm -f $D/$p.o
   run $D $p
done
cmm_pasm ()
{
   ./cmm/cmm.bin $CMM_INC --pasm $2.asm $1 && [ -s $2.o ] && mv $2.o $(obj_of pasm $2) && rm -f $2.lst
}
sources cmm-pasm cmm_pasm
gram_program pasm gcc -no-pie $T/cminirt.o
cmm_program cmm-pasm               # cmm prelozeny timto generatorem => cmm/cmm.bin
report cmm-pasm "C-- => pasm (seznam instrukci, knihovna pasm => .o, vypis .lst; gcc -no-pie); gram/gram.bin"
finish
