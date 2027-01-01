#!/bin/sh
# run-t-cpp.sh <generated.cpp> [<dump>] - compile a c2cpp output (.cpp generated from a
# .t source) with cmm.bin and Qt 5, link it and run it.
#
# The generated .cpp carries its options in a trailing comment
#   // compile: -P Qt5Widgets -lstdc++ -fPIC
# (-P packages are expanded with pkg-config; the other flags go to the g++ link).
# cmm reads the Qt headers through -isystem, --lib-headers: with the templates of the
# headers (QList, QScopedPointer) and connect (sender, & C::signal, receiver, & D::method);
# qt-inline.o (inline functions of
# the Qt headers) and cmmqt.o (signal receivers) come from cmm/qt-env.sh.
#
# <dump> (default: the source with .dump): declarations and AST of the program
# for the tabs Classes and Tree of view/view.py.
#
#   sh cmm/run-t-cpp.sh ../_output/t-examples/button_output.cpp
#
# Exit code 2 = usage/missing file, 1 = compile/link failure.

set -u
cd "$(dirname "$0")" || exit 2
ROOT=$(cd .. && pwd)
CMM=${CMM:-./cmm.bin}

. ./qt-env.sh
[ "${qt_env_ok:-0}" = 1 ] || exit 1

[ $# = 1 ] || [ $# = 2 ] || { echo "usage: run-t-cpp.sh <generated.cpp> [<dump>]"; exit 2; }
src=$1
dump=${2:-}   # absolute, the current directory is cmm
case "$src" in
   /*) ;;
   *)  src=$(cd "$(dirname "$src")" 2> /dev/null && pwd)/$(basename "$src") ;;
esac
[ -f "$src" ] || { echo "run-t-cpp.sh: missing file: $src"; exit 2; }

# Options from every `// compile:` comment in the generated file.
opts=$(sed -n 's|^[[:space:]]*//[[:space:]]*compile[[:space:]]*:[[:space:]]*||p' "$src" | tr '\n' ' ')
pkgs=""
extra=""
# The option string comes from the source file; split it into words.
set -- $opts
while [ $# -gt 0 ]; do
   case "$1" in
      -P|--pkg)
         if [ $# -ge 2 ]; then pkgs="$pkgs $2"; shift 2; else shift; fi
         ;;
      -P*)
         pkgs="$pkgs ${1#-P}"; shift
         ;;
      *)
         extra="$extra $1"; shift
         ;;
   esac
done
[ -n "$pkgs" ] || pkgs="Qt5Widgets"

QT_ISYSTEM=""
for d in $(pkg-config --cflags-only-I $pkgs | sed 's/-I//g'); do
   QT_ISYSTEM="$QT_ISYSTEM -isystem $d"
done
QT_ISYSTEM="$QT_ISYSTEM -isystem $QT_SUPPORT"
QT_LIBS=$(pkg-config --libs $pkgs)

out_dir=$(dirname "$src")
base=$(basename "$src" .cpp)
asm=$out_dir/$base.asm
obj=$out_dir/$base.o
bin=$out_dir/$base.bin
[ -n "$dump" ] || dump=$out_dir/$base.dump

# cminirt.o is the C runtime of cmm's pasm output.
if [ ! -f "$QT_BUILD/cminirt.o" ] || [ "$ROOT/cminirt/cminirt.c" -nt "$QT_BUILD/cminirt.o" ]; then
   gcc -c -w "$ROOT/cminirt/cminirt.c" -I "$ROOT/cminirt" -o "$QT_BUILD/cminirt.o" || exit 1
fi

rm -f "$obj" "$dump"
echo "CMM: $CMM --lib-headers $QT_ISYSTEM --pasm $asm $src"
$CMM --lib-headers $QT_ISYSTEM -I "$ROOT/grm" \
   --dump-decl --dump-ast --dump-program --dump-out "$dump" --pasm "$asm" "$src" || exit 1
[ -s "$obj" ] || { echo "run-t-cpp.sh: missing object: $obj"; exit 1; }

echo "LINK: g++ -no-pie ... $QT_LIBS $extra"
g++ -no-pie -Wl,--gc-sections "$obj" "$QT_BUILD/cminirt.o" \
    "$QT_BUILD/cmmqt.o" "$QT_BUILD/qt-inline.o" $QT_LIBS $extra \
    -o "$bin" -lm || exit 1

cd "$ROOT" || exit 1
"$bin"
