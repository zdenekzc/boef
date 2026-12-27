#!/bin/sh
# build-kuroko.sh - Kuroko (the language of ToaruOS 2.3.2), bim (the editor) and calculator
# compiled by cmm --pasm and linked by GNU ld as the ones of the ISO are:
#   /lib/libkuroko.so        kuroko/src/*.c without kuroko.c (cmm --pic)
#   /bin/kuroko              the interpreter: kuroko/src/*.c and lib/rline.c, --export-dynamic
#                            (the modules take the functions of the interpreter from it)
#   /lib/kuroko/NAME.so      the modules: kuroko/src/modules/module_NAME.c, lib/kuroko/NAME.c
#                            (_yutani2 - the windows of yutani for Kuroko, _waitpid)
#   /bin/bim                 bim/bim.c with libkuroko.so
#   /bin/calculator          apps/calculator.c with libkuroko.so and the libraries of yutani
# Every one of them without the threads of Kuroko (KRK_DISABLE_THREADS: krk_currentThread is a
# variable of libkuroko.so - cmm has no thread-local variables), so all of them replace the ones
# of the ISO together; the scripts of Kuroko (/lib/kuroko/*.krk, /usr/share/bim) stay.
#
#   sh toaru-compile/build-kuroko.sh      after build-libs.sh and build-apps.sh (which clears root/bin)
#
# The sources of Kuroko and bim are the submodules of toaruos (kuroko, bim): when the copy of
# build-kernel.sh has them empty, they are taken from _import/toaruos-src
# (git -C _import/toaruos-src submodule update --init kuroko bim).
# Results in _build/toaru-userland: kuroko.txt (the result of every source), obj/kuroko/.
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/kuroko
CMM=$TOP/cmm/cmm.bin
die() { echo "build-kuroko.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.so ] && [ -d $U/linklib ] && [ -f $U/exec.ld ] || die "missing the libraries of $U (build-libc.sh, build-libs.sh, build-apps.sh)"
for m in kuroko bim; do
   if [ ! -f $SRC/$m/README.md ]; then
      [ -f $TOP/_import/toaruos-src/$m/README.md ] || die "missing the submodule $m of _import/toaruos-src (git -C _import/toaruos-src submodule update --init kuroko bim)"
      rm -rf $SRC/$m
      cp -a $TOP/_import/toaruos-src/$m $SRC/$m
   fi
done
rm -rf $OBJ
mkdir -p $OBJ $U/root/lib/kuroko $U/root/bin
# (KRK_NO_DOCUMENTATION: the strings of the documentation are given by _Generic of C11, which
#  cmm does not read; help () of Kuroko has no texts then)
CMMF="$CMM --pic --far-externs --lib-headers -imacros $TOP/toaru-compile/predef.h -D NO_SSE -D KRK_DISABLE_THREADS -D KRK_NO_DOCUMENTATION -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC/kuroko/src -I $SRC"
ok=0; all=0
: > $U/kuroko.txt
# compile SRC OBJNAME [options]
# (the variables of the functions have names of their own: sh has no local variables)
compile() {
   c_src=$1; c_obj=$2; shift 2
   all=$((all+1))
   if ! { timeout 600 $CMMF "$@" --pasm $OBJ/$c_obj.asm $c_src > $OBJ/$c_obj.log 2>&1 && [ -s $OBJ/$c_obj.o ]; }; then
      echo "FAIL $c_obj: $(grep -a -m1 -E ' error: |^error: |Segmentation' $OBJ/$c_obj.log | sed "s|$SRC/||g" | cut -c1-160)" >> $U/kuroko.txt
      return 1
   fi
   objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/$c_obj.o
   ok=$((ok+1)); echo "cmm  $c_obj" >> $U/kuroko.txt
}
# the libraries a program or a library of the ISO needs (-lNAME ...)
needs() {
   if [ -f "$1" ]; then readelf -d "$1" | sed -n 's/.*(NEEDED).*\[lib\(.*\)\.so\]/-l\1/p' | tr '\n' ' '; else echo "-lc"; fi
}
LDSO="ld -nostdlib -shared --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/shared.ld"
LDEXE="ld -nostdlib --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/exec.ld -Ttext-segment=0x40000000 --dynamic-linker /lib/ld.so -rpath-link $U/linklib"
fail=0
link() {
   l_name=$1; shift
   if ! "$@" > $OBJ/$l_name-link.log 2>&1; then
      echo "FAIL $l_name: link: $(grep -m3 -E 'undefined|error' $OBJ/$l_name-link.log | sed 's/.*: undefined/undefined/' | sort -u | tr '\n' ' ' | cut -c1-200)" >> $U/kuroko.txt
      fail=1
   fi
}

# 1. the interpreter: its objects (for libkuroko.so and /bin/kuroko), rline of lib
core=""
for f in $(ls $SRC/kuroko/src/*.c | sort); do
   n=$(basename $f .c)
   compile $f $n && core="$core $OBJ/$n.o"
done
compile $SRC/lib/rline.c rline || true
lib_objs=$(echo $core | tr ' ' '\n' | grep -v '/kuroko\.o$' | tr '\n' ' ')
link libkuroko $LDSO -soname libkuroko.so -o $U/root/lib/libkuroko.so $U/lib/crti.o $lib_objs $U/lib/crtn.o -L $U/linklib $(needs $U/stock/lib/libkuroko.so)
[ -f $U/root/lib/libkuroko.so ] && cp $U/root/lib/libkuroko.so $U/linklib/libkuroko.so
link kuroko $LDEXE --export-dynamic -o $U/root/bin/kuroko $U/lib/crt0.o $U/lib/crti.o $core $OBJ/rline.o $U/lib/crtn.o -L $U/linklib $(needs $U/stock/bin/kuroko)

# 2. the modules
for f in $(ls $SRC/kuroko/src/modules/module_*.c $SRC/lib/kuroko/*.c | sort); do
   n=$(basename $f .c); n=${n#module_}
   compile $f mod_$n || continue
   link mod_$n $LDSO -o $U/root/lib/kuroko/$n.so $U/lib/crti.o $OBJ/mod_$n.o $U/lib/crtn.o -L $U/linklib $(needs $U/stock/lib/kuroko/$n.so)
done

# 3. bim and calculator
compile $SRC/bim/bim.c bim -I $SRC/bim &&
   link bim $LDEXE -o $U/root/bin/bim $U/lib/crt0.o $U/lib/crti.o $OBJ/bim.o $U/lib/crtn.o -L $U/linklib $(needs $U/stock/bin/bim)
compile $SRC/apps/calculator.c calculator &&
   link calculator $LDEXE -o $U/root/bin/calculator $U/lib/crt0.o $U/lib/crti.o $OBJ/calculator.o $U/lib/crtn.o -L $U/linklib $(needs $U/stock/bin/calculator)

echo "kuroko: $ok of $all sources by cmm (root/lib/libkuroko.so, root/bin/kuroko, root/lib/kuroko/*.so, root/bin/bim, root/bin/calculator)"
[ $ok = $all ] && [ $fail = 0 ] || { grep FAIL $U/kuroko.txt; exit 2; }
