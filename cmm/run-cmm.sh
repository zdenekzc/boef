#!/bin/sh
# run-cmm.sh [backend] <zdroj.cc | zdroj.t> - prelozi a spusti jeden zdroj C--
#
#   backend: pasm (vychozi), py, t
#     pasm  - cmm.bin --pasm => .asm + .o (vlastni assembler pasm),
#             gcc -no-pie s cminirt.c, spusteni; navic <jmeno>.dump
#             (--dump-decl --dump-ast: zalozky Classes a Tree ve view.py)
#     py    - cmm.bin --c2py => Python (experiment) - jen prevod, nespousti se
#     t     - cmm.bin (ToCpp, c2cpp.cc) => C++ do <jmeno>.t.cpp - jen prevod,
#             nespousti se; parser v tomto modu neumi #include, zdroj tedy
#             musi byt samostatny (viz cmm_main.cc, vetev bez backendu)
#
# Vystupy v _output/<adresar zdroje>/, zdrojovy adresar zustava cisty.
# Pouziva view.py (Project menu: Run with C--); cmm.bin hleda systemove
# hlavicky C-- v adresari include vedle sebe.
#
#   sh cmm/run-cmm.sh pasm tests/examples/btree.cc

cd "$(dirname "$0")/.." || exit 2          # koren projektu boef

GEN=pasm
case $1 in pasm|py|t) GEN=$1; shift ;; esac

[ $# = 1 ] || { echo "usage: run-cmm.sh [pasm|py|t] <zdroj.cc|.t>"; exit 2; }
src=$1
[ -f "$src" ] || { echo "run-cmm.sh: soubor neexistuje: $src"; exit 2; }
[ -x ./cmm/cmm.bin ] || { echo "run-cmm.sh: chybi cmm/cmm.bin (make)"; exit 2; }

base=$(basename "$src"); name=${base%.*}
dir=_output/$(basename $(dirname "$src"))
mkdir -p "$dir"

case $GEN in
   pasm)
      # --dump-*: strom deklaraci a AST pro zalozky Classes a Tree ve view.py
      rm -f "$dir/$name.dump"
      ./cmm/cmm.bin --dump-decl --dump-ast --dump-out "$dir/$name.dump" \
                    --pasm "$dir/$name.asm" "$src" || exit 1
      [ -s "$dir/$name.o" ] || { echo "run-cmm.sh: chybi objekt $dir/$name.o"; exit 1; }
      gcc -no-pie "$dir/$name.o" cminirt/cminirt.c -o "$dir/$name.bin" -lm || exit 1
      "$dir/$name.bin"
      ;;
   py)
      # c2py.cc (experiment) - jen prevod do .py, nespousti se
      ./cmm/cmm.bin --c2py "$dir/$name.py" "$src" || exit 1
      echo "$dir/$name.py"
      ;;
   t)
      # c2cpp (ToCpp, volby -h/-c z dediny cmini .tt => .h + .cpp): vystup
      # jde cely do -h souboru (jako <jmeno>.t.cpp, jako v grm), -c je
      # povinna volba, kterou generator nepouziva
      ./cmm/cmm.bin -h "$dir/$name.t.cpp" -c "$dir/$name.t.code" "$src" || exit 1
      rm -f "$dir/$name.t.code"
      echo "$dir/$name.t.cpp"
      ;;
esac
