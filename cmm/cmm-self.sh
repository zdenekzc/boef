#!/bin/sh
# cmm-self.sh - self compilation: cmm.bin compiles its own sources with the pasm generator
# (cmm.bin --pasm x.asm, object x.o directly from the pasm library) and gcc links them
# => cmm-self.bin
#
#   sh cmm-self.sh [CMM [DIRECTORY]]
#      CMM        compiler (default ./cmm.bin; fixed point: cmm-self.bin by itself)
#      DIRECTORY  output (default ../_build/self/pasm1): *.asm, *.o, *.lst, cmm-self.bin,
#                 include -> ../cmm/include
#
# File by file (like g++): each .cc => .asm + .o.  Structures have the layout of the generator
# (8 bytes per item), so the pasm library (../asm/*.c without pasm.c) is compiled by the
# generator too - instr-pasm.cc passes AsmOp nodes directly to its functions.  gcc compiles
# only cminirt-host.cc and cminirt.c and links (-no-pie).
#
#   CC=compiler     C compiler for the runtime (default gcc)
#   LINK=compiler   linker (default $CC)
#   TI=1            template instances through a .ti file (cmm --ti, final step cmm --instances)

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
CMM=${1:-./cmm.bin}
O=${2:-../_build/self/pasm1}
mkdir -p $O || exit 2
O=$(cd $O && pwd)
case $CMM in /*) ;; *) CMM=$(pwd)/$CMM ;; esac
CC=${CC:-gcc}
LINK=${LINK:-$CC}
CFLAGS="-std=gnu11 -g -w -I $TOP/cminirt -I $TOP/asm"

# the source list must match boef-makefiles.py (cmm_OBJECTS without cminirt-host.cc,
# which is compiled by gcc)
SRC="../utils/conv.cc ../utils/str.cc ../utils/inf.cc ../utils/textio.cc ../utils/envio.cc
 cmm_lexer.cpp cmm_parser.cpp cmm_data.cpp cmm_product.cpp cmm_decl.cc comp.cc comp-passes.cc comp-lower.cc cmm-classes.cc lower-lifetime.cc cmm-passes.cc sem-types.cc type-rules.cc c2cpp.cc c2py.cc
 cpp-common.cc cpp-lib.cc instr-asm.cc instr-asm-data.cc instr-asm-stat.cc instr-asm-class.cc instr-pasm.cc basic.cc basic-expr.cc basic-ffi.cc dump.cc cmm-front.cc cmm-app.cc cmm_main.cc"
PASM_SRC="../asm/pasmlib.c ../asm/code.c ../asm/def.c ../asm/expr.c ../asm/inst.c ../asm/key.c
 ../asm/oth.c ../asm/asmlist.c"

[ -f cmm_parser.cpp ] || { echo "cmm-self.sh: chybi parser z cmm.g (make parser)"; exit 2; }

# compile <source> <name> - object $O/<name>.o (success => objs)
compile ()
{
   f=$1; b=$2
   rm -f $O/$b.o
   if ! $CMM -I . -I ../utils -I ../cminirt -I ../asm -D PYTHON_GRM $TIOPT --pasm $O/$b.asm $f > $O/$b.log 2>&1 || grep -q "error" $O/$b.log
   then echo "  $b: cmm: $(grep -m1 -i error $O/$b.log | cut -c1-160)"; bad=1; return
   fi
   [ -f $O/$b.o ] || { echo "  $b: missing object"; bad=1; return; }
   objs="$objs $O/$b.o"
}

objs=""; bad=0
# TI=1: instance sablon z hlavicek do $O/cmm.ti, metody jen v objektu zaverecneho kroku (cmm --instances)
TIOPT=""
if [ "$TI" = 1 ]; then rm -f $O/cmm.ti $O/cmm.ti.cc; TIOPT="--ti $O/cmm.ti"; fi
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
libs=""
ldflags="-no-pie"
if [ "$TI" = 1 ]
then
   TIOPT=""
   compile "--instances $O/cmm.ti" cmm-ti   # kazda instance jednou (cmm.ti.cc: hlavicky a typedef)
fi
[ $bad = 0 ] || exit 1
$CC $CFLAGS -x c -c cminirt-host.cc -o $O/cminirt-host.o || exit 1
$CC $CFLAGS -c $TOP/cminirt/cminirt.c -o $O/cminirt.o || exit 1
# -rdynamic: cm_host_symbol (dlsym) hleda symboly cminirt v cmm-self.bin (jako cmm.bin)
$LINK -g $ldflags $objs $O/cminirt-host.o $O/cminirt.o $libs -o $O/cmm-self.bin -lffi -ldl -lm -rdynamic 2> $O/link.err ||
   { head -20 $O/link.err; exit 1; }
ln -sfn $TOP/cmm/include $O/include   # nahradni hlavicky vedle prekladace (jako cmm/include)
ln -sfn $TOP/cmm/lib $O/lib           # sablony Sequence, Dictionary (lib/cmm-containers.h)
echo "  $O/cmm-self.bin"
