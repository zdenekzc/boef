#!/bin/sh
# run-cmm.sh [pasm|basic|py] <source.cc> - compile or interpret one C-- source
#
#   pasm  - cmm.bin --pasm => .asm + .o (own assembler pasm), gcc -no-pie with
#           cminirt.c, run (default); also NAME.dump (declarations and AST of
#           the program: the tabs Classes and Tree of view/view.py)
#   basic - cmm.bin --basic => interpret the program tree and run main directly
#   py    - cmm.bin --c2py => Python (experimental), only generate the .py file
#
# Outputs in _output/<source directory>/, the source directory stays clean.
# cmm.bin looks for the C-- system headers in the directory include next to itself.
#
#   sh cmm/run-cmm.sh tests/examples/btree.cc
#   sh cmm/run-cmm.sh basic tests/examples/btree.cc
#   sh cmm/run-cmm.sh py tests/examples/btree.cc

cd "$(dirname "$0")/.." || exit 2          # project root

GEN=pasm
case ${1:-} in pasm|basic|py) GEN=$1; shift ;; esac
[ $# = 1 ] || { echo "usage: run-cmm.sh [pasm|basic|py] <source.cc>"; exit 2; }
src=$1
[ -f "$src" ] || { echo "run-cmm.sh: file does not exist: $src"; exit 2; }
[ -x ./cmm/cmm.bin ] || { echo "run-cmm.sh: missing cmm/cmm.bin (make)"; exit 2; }

# a program with Qt (generated from .t by c2cpp: // compile: -P Qt5Widgets ...)
if [ $GEN != py ] && grep -q '^[[:space:]]*//[[:space:]]*compile[[:space:]]*:.*-P *Qt' "$src"
then
   case $src in /*) ;; *) src=$PWD/$src ;; esac
   case $GEN in
      basic) exec sh cmm/run-t-basic.sh "$src" ;;
      pasm)
         dir=$PWD/_output/$(basename "$(dirname "$src")")
         mkdir -p "$dir"
         exec sh cmm/run-t-cpp.sh "$src" "$dir/$(basename "${src%.*}").dump"
         ;;
   esac
fi

base=$(basename "$src"); name=${base%.*}
dir=_output/$(basename $(dirname "$src"))
mkdir -p "$dir"

case $GEN in
   basic)
      exec ./cmm/cmm.bin --basic "$src"
      ;;
   py)
      ./cmm/cmm.bin --c2py "$dir/$name.py" "$src" || exit 1
      echo "$dir/$name.py"
      ;;
   pasm)
      rm -f "$dir/$name.o" "$dir/$name.dump"
      ./cmm/cmm.bin --dump-decl --dump-ast --dump-program --dump-out "$dir/$name.dump" \
                    --pasm "$dir/$name.asm" "$src" || exit 1
      [ -s "$dir/$name.o" ] || { echo "run-cmm.sh: missing object $dir/$name.o"; exit 1; }
      gcc -no-pie "$dir/$name.o" cminirt/cminirt.c -I cminirt -o "$dir/$name.bin" -lm || exit 1
      "$dir/$name.bin"
      ;;
esac
