#!/bin/sh
# run-t-basic.sh <generated.cpp> - interpret a c2cpp output (.t => C++) with
# cmm.bin --basic and Qt 5. Qt objects/methods use basicqt.so (QUiLoader and
# metaobjects); declarations outside metaobjects use qt-inline.so and libffi.
#
#   QT_QPA_PLATFORM=offscreen sh cmm/run-t-basic.sh _output/tests/t-examples/button_output.cpp

set -u
cd "$(dirname "$0")" || exit 2
ROOT=$(cd .. && pwd)
CMM=${CMM:-./cmm.bin}

. ./qt-env.sh
. ./basic-qt-env.sh
[ "${qt_env_ok:-0}" = 1 ] || exit 1

[ $# = 1 ] || { echo "usage: run-t-basic.sh <generated.cpp>"; exit 2; }
src=$1
case "$src" in
   /*) ;;
   *)  src=$(cd "$(dirname "$src")" 2> /dev/null && pwd)/$(basename "$src") ;;
esac
[ -f "$src" ] || { echo "run-t-basic.sh: missing file: $src"; exit 2; }

# Options from every `// compile:` comment in the generated file.
opts=$(sed -n 's|^[[:space:]]*//[[:space:]]*compile[[:space:]]*:[[:space:]]*||p' "$src" | tr '\n' ' ')
pkgs=""
set -- $opts
while [ $# -gt 0 ]; do
   case "$1" in
      -P|--pkg) if [ $# -ge 2 ]; then pkgs="$pkgs $2"; shift 2; else shift; fi ;;
      -P*) pkgs="$pkgs ${1#-P}"; shift ;;
      *) shift ;;                         # link-only options are not used by the interpreter
   esac
done
[ -n "$pkgs" ] || pkgs="Qt5Widgets"
QT_ISYSTEM=""
for d in $(pkg-config --cflags-only-I $pkgs | sed 's/-I//g'); do
   QT_ISYSTEM="$QT_ISYSTEM -isystem $d"
done
QT_ISYSTEM="$QT_ISYSTEM -isystem $QT_SUPPORT"

# -fno-foreign-symbols: with -isystem the interpreter would turn --lib-headers on, and there
# connect (sender, & C::signal, receiver, & D::method) has no overload; basicqt.so does it by QMetaMethod
exec "$CMM" -fno-foreign-symbols $BASIC_QT_LOAD $QT_ISYSTEM -I "$ROOT/grm" --basic "$src"
