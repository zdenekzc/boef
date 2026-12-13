#!/bin/sh
# Pure cmm --pasm X11 smoke test: cmm for every C/C++ source, ld for the link.
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-x11
APP=$OUT/widgets
mkdir -p "$APP"

# Compile the application itself with cmm (not with a host C++ compiler).
$TOP/cmm/cmm.bin --lib-headers --lib-inline --mangle=itanium --pasm "$APP/widgets.asm" \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE \
   -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $OUT/x11inc \
   "$TOP/qt4-x11/tests/widgets.cpp" > "$APP/widgets.log" 2>&1 || { tail -30 "$APP/widgets.log"; exit 1; }

objs=""
for src in $(awk '/^OK/{print $2}' "$OUT/cmm-classes.txt")
do
   name=$(basename "$src" .cpp)
   objs="$objs $OUT/cmm/$name.o"
done

# Link directly with ld. No gcc/g++ driver and no g++ fallback objects.
ld -o "$APP/widgets.bin" \
   /usr/lib64/crt1.o /usr/lib64/crti.o \
   "$APP/widgets.o" "$OUT/runtime/cminirt.o" $objs \
   -L/lib64 -lX11 -lXext -lpthread -lrt -ldl -lm -lz -lpng -lc \
   /usr/lib64/crtn.o \
   -dynamic-linker /lib64/ld-linux-x86-64.so.2 > "$APP/link.log" 2>&1 || {
      grep -m30 'undefined\|multiple definition' "$APP/link.log"; exit 1;
   }

timeout 30 "$APP/widgets.bin" > "$APP/widgets.out" 2>&1
code=$?
if [ "$code" -eq 0 ] && grep -q '^tree 1 text ok$' "$APP/widgets.out"
then printf '  X11 widgets OK (pure cmm --pasm and ld)\n'
else printf '  X11 widgets FAIL exit code %s (%s)\n' "$code" "$APP/widgets.out"; exit 1
fi
