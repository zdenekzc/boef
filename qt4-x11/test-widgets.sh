#!/bin/sh
# Pure cmm --pasm X11 smoke test: cmm for every C/C++ source, ld for the link.
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-x11
APP=$OUT/widgets
LIBSTDCXX=$(gcc -print-file-name=libstdc++.so)
LIBGCC_S=$(gcc -print-file-name=libgcc_s.so)
[ -f "$LIBSTDCXX" ] || { echo "libstdc++.so not found (gcc -print-file-name)"; exit 2; }
[ -f "$LIBGCC_S" ] || { echo "libgcc_s.so not found (gcc -print-file-name)"; exit 2; }
# crtbegin.o / crtend.o of gcc: __dso_handle (atexit of libc_nonshared.a), the lists of the
# constructors and destructors - a part of the start code, as crt1.o / crti.o / crtn.o
CRTBEGIN=$(gcc -print-file-name=crtbegin.o)
CRTEND=$(gcc -print-file-name=crtend.o)
mkdir -p "$APP"
# The list of the compiled sources of Qt: the default set, or the full set with
# CMM_CLASSES=$OUT/full-cmm-classes.txt (the result of build-cmm-classes.sh with CMM_RESULT).
CMM_CLASSES=${CMM_CLASSES:-$OUT/cmm-classes.txt}
# The headers of C of the system, as cmm-compile.sh (REAL=0: the replacement headers of cmm).
REAL_OPTIONS=""
if [ "${REAL:-1}" = 1 ]
then
   HOST_GXX=${HOST_GXX:-}
   . "$TOP/cmm/host/host.sh"
   host_probe "$OUT/predef.$$.h"
   mv -f "$OUT/predef.$$.h" "$OUT/predef.h"
   REAL_OPTIONS="-imacros $OUT/predef.h -isystem $TOP/cminirt/include/cxx-std $STD"
fi

# Build the runtime with cmm as well; no host compiler objects are used.
mkdir -p "$OUT/runtime"
$TOP/cmm/cmm.bin --lib-headers --lib-inline --mangle=itanium $REAL_OPTIONS --pasm "$OUT/runtime/cminirt.asm" \
   -I "$TOP/cminirt" "$TOP/cminirt/cminirt.c" > "$OUT/runtime/cminirt.log" 2>&1 || {
      tail -30 "$OUT/runtime/cminirt.log"; exit 1;
   }

# Compile the application itself with cmm (not with a host C++ compiler).
$TOP/cmm/cmm.bin --lib-headers --lib-inline --mangle=itanium $REAL_OPTIONS --pasm "$APP/widgets.asm" \
   -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE \
   -I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $OUT/x11inc \
   "$TOP/qt4-x11/tests/widgets.cpp" > "$APP/widgets.log" 2>&1 || { tail -30 "$APP/widgets.log"; exit 1; }

objs=""
for src in $(awk '/^OK/{print $2}' "$CMM_CLASSES")
do
   name=$(basename "$src" .cpp)
   name=${name%.c}   # (qgrayraster.c, harfbuzz.c)
   objs="$objs $OUT/cmm/$name.o"
done

# Link directly with ld. No gcc/g++ driver and no g++ fallback objects.
ld -o "$APP/widgets.bin" \
   /usr/lib64/crt1.o /usr/lib64/crti.o "$CRTBEGIN" \
   "$APP/widgets.o" "$OUT/runtime/cminirt.o" $objs \
   -L/lib64 -lX11 -lXext -lpthread -lrt -ldl -lm -lz -lpng "$LIBSTDCXX" "$LIBGCC_S" -lc \
   "$CRTEND" /usr/lib64/crtn.o \
   -dynamic-linker /lib64/ld-linux-x86-64.so.2 > "$APP/link.log" 2>&1 || {
      grep -m30 'undefined\|multiple definition' "$APP/link.log"
      # the missing symbols, each once: $APP/undefined.txt
      grep "undefined reference to" "$APP/link.log" | sed "s/.*undefined reference to \`\(.*\)'.*/\1/" | sort -u > "$APP/undefined.txt"
      printf '  X11 widgets: the link is not complete, %s symbols are missing (%s)\n' "$(wc -l < "$APP/undefined.txt")" "$APP/undefined.txt"
      exit 1;
   }

timeout 30 "$APP/widgets.bin" > "$APP/widgets.out" 2>&1
code=$?
if [ "$code" -eq 0 ] && grep -q '^tree 1 text ok$' "$APP/widgets.out"
then printf '  X11 widgets OK (pure cmm --pasm and ld)\n'
else printf '  X11 widgets FAIL exit code %s (%s)\n' "$code" "$APP/widgets.out"; exit 1
fi
