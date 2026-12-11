#!/bin/sh
# run-cmm.sh <source.cc> - compile and run one C-- source
#
#   cmm.bin --pasm => .asm + .o (own assembler pasm), gcc -no-pie with cminirt.c, run
#
# Outputs in _output/<source directory>/, the source directory stays clean.
# cmm.bin looks for the C-- system headers in the directory include next to itself.
#
#   sh cmm/run-cmm.sh tests/examples/btree.cc

cd "$(dirname "$0")/.." || exit 2          # project root

[ "$1" = pasm ] && shift                   # former backend argument
[ $# = 1 ] || { echo "usage: run-cmm.sh <source.cc>"; exit 2; }
src=$1
[ -f "$src" ] || { echo "run-cmm.sh: file does not exist: $src"; exit 2; }
[ -x ./cmm/cmm.bin ] || { echo "run-cmm.sh: missing cmm/cmm.bin (make)"; exit 2; }

base=$(basename "$src"); name=${base%.*}
dir=_output/$(basename $(dirname "$src"))
mkdir -p "$dir"

rm -f "$dir/$name.o"
./cmm/cmm.bin --pasm "$dir/$name.asm" "$src" || exit 1
[ -s "$dir/$name.o" ] || { echo "run-cmm.sh: missing object $dir/$name.o"; exit 1; }
gcc -no-pie "$dir/$name.o" cminirt/cminirt.c -I cminirt -o "$dir/$name.bin" -lm || exit 1
"$dir/$name.bin"
