#!/bin/sh
# cmm-self.sh - samopreklad: cmm.bin prelozi sve zdroje generatorem pasm (--pasm,
# instr-pasm.cc) primo na objekty a gcc je slinkuje => cmm-self.bin
#
#   sh cmm-self.sh [CMM [ADRESAR]]
#      CMM      prekladac (vychozi ./cmm.bin; pevny bod: cmm-self.bin sam sebou)
#      ADRESAR  vystup (vychozi ../_build/self/pasm1): *.asm, *.lst, *.o, cmm-self.bin,
#               include -> ../cmm/include
#
# Po souborech (jako g++): kazdy .cc => .asm + .o (objekt primo z knihovny pasm);
# hlavicky (tridy, inline metody) v kazdem souboru, metody s telem mimo tridu jen
# v souboru s definici.  Struktury maji rozlozeni generatoru (polozka 8 bajtu), proto
# se generatorem preklada i knihovna pasm (../asm/*.c bez pasm.c) - uzly AsmOp
# predava instr-pasm.cc primo jejim funkcim.  gcc jen behovou knihovnu
# ../cminirt/cminirt.c a linkovani (-no-pie).
#
#   CC=prekladac    preklad cminirt.c a linkovani (vychozi gcc)

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
CMM=${1:-./cmm.bin}
O=${2:-../_build/self/pasm1}
mkdir -p $O || exit 2
O=$(cd $O && pwd)
case $CMM in /*) ;; *) CMM=$(pwd)/$CMM ;; esac
CC=${CC:-gcc}
CFLAGS="-std=gnu11 -g -w -I $TOP/cminirt -I $TOP/asm"

# zdrojove seznamy musi odpovidat boef-makefiles.py (cmm_OBJECTS)
SRC="../utils/conv.cc ../utils/str.cc ../utils/inf.cc ../utils/textio.cc ../utils/envio.cc
 cmm_parser.cpp cmm_product.cpp cmm_decl.cc comp.cc cmm-classes.cc c2cpp.cc
 c2py.cc cpp-common.cc instr-asm.cc instr-pasm.cc dump.cc cmm_main.cc"
PASM_SRC="../asm/pasmlib.c ../asm/code.c ../asm/def.c ../asm/expr.c ../asm/inst.c ../asm/key.c
 ../asm/oth.c ../asm/asmlist.c"

[ -f cmm_parser.cpp ] || { echo "cmm-self.sh: chybi parser z cmm.g (make parser)"; exit 2; }

# compile <zdroj> <jmeno> - objekt $O/<jmeno>.o (uspech => objs)
compile ()
{
   f=$1; b=$2
   # -D PYTHON_GRM a adresare hlavicek musi sedet s Makefile z boef-makefiles.py
   if ! $CMM -I . -I ../utils -I ../cminirt -I ../asm -D PYTHON_GRM --pasm $O/$b.asm $f > $O/$b.log 2>&1 ||
      grep -q "error" $O/$b.log || [ ! -f $O/$b.o ]
   then echo "  $b: cmm: $(grep -m1 -i error $O/$b.log | cut -c1-160)"; bad=1; return
   fi
   objs="$objs $O/$b.o"
}

objs=""; bad=0
for f in $SRC
do
   b=$(basename $f); b=${b%.*}
   compile $f $b
done
for f in $PASM_SRC
do
   b=$(basename $f); b=asm-${b%.*}
   compile $f $b
done
[ $bad = 0 ] || exit 1
$CC $CFLAGS -c $TOP/cminirt/cminirt.c -o $O/cminirt.o || exit 1
$CC -g -no-pie $objs $O/cminirt.o -o $O/cmm-self.bin -lm 2> $O/link.err ||
   { head -20 $O/link.err; exit 1; }
ln -sfn $TOP/cmm/include $O/include   # nahradni hlavicky vedle prekladace (jako cmm/include)
echo "  $O/cmm-self.bin"
