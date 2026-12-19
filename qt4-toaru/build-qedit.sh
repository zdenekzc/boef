#!/bin/sh
# build-qedit.sh - qedit (../qedit) for ToaruOS with Qt 4.4.3 Embedded (QWS) compiled by cmm:
#   the sources of qedit and of ../utils, the code of moc 4.4.3, the screen driver
#   cmfb/cmfb-qws.cpp, the window of the desktop cmfb/cmfb-yutani.c, the additions to the libc
#   compat/*.c and the runtime cminirt.c - all compiled by cmm --pasm for ToaruOS;
#   linked by GNU ld with the objects of Qt of build-cmm-classes.sh (_build/qt4-toaru/cmm/*.o),
#   with libstdc++.a / libgcc of the cross gcc for ToaruOS (TOARU_GCC_LOCAL) and, dynamically,
#   with libc.so and the libraries libtoaru_*.so compiled by cmm (../toaru-compile).
# As ../qt4-x11/build-qedit.sh (the same program for X11 of the host).
#   sh qt4-toaru/build-qedit.sh           => _build/qt4-toaru/qedit/qedit.bin
#   REUSE=1 ...                           objects newer than their source and cmm.bin are kept
#   APP=qview sh qt4-toaru/build-qedit.sh => _build/qt4-toaru/qview/qview.bin: qview (../qview, the
#                                         editor with the compiler cmm inside: its sources, the
#                                         sources of ../cmm and the assemblers, also by cmm)
#   QT_GXX="name ..."                     these objects of Qt from _build/qt4-toaru/gxx (g++) - for a search of a bug
set -u
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-toaru
APP=${APP:-qedit}
B=$OUT/$APP
U=$TOP/_build/toaru-userland
TSRC=$TOP/_build/toaru-kernel/src
GCC_LOCAL=${TOARU_GCC_LOCAL:-/abc/tiny/_build/gcc_local}
GCCLIB=$GCC_LOCAL/lib/gcc/x86_64-pc-toaru/10.3.0
CXXINC=$GCC_LOCAL/x86_64-pc-toaru/include/c++/10.3.0
TOOLS=${BOEF:-$TOP}/_build/qt4/ref/bin
[ -x "$TOOLS/moc" ] || TOOLS=/big/backup/boef-qt-03/_build/qt-toaru/bin
MOC=${MOC:-$TOOLS/moc}
CMM_BIN=${CMM_BIN:-$TOP/cmm/cmm.bin}
CMM_CLASSES=${CMM_CLASSES:-$OUT/cmm-classes.txt}
die() { echo "build-qedit.sh: $*" >&2; exit 2; }
[ -f "$U/lib/libc.so" ] && [ -f "$U/exec.ld" ] || die "missing the userland of ToaruOS compiled by cmm ($U: sh tests/build-toaru-cmm.sh)"
[ -f "$OUT/predef.h" ] && [ -f "$CMM_CLASSES" ] || die "missing the objects of Qt (bash qt4-toaru/build-cmm-classes.sh)"
mkdir -p "$B/cmm" "$B/moc" || exit 2

SOURCES="view-main view edit tree prop info colorbutton toolbutton area files opt code-utils"
MOC_HEADERS="view edit tree prop info area files"
UTILS="conv str inf textio envio"
DEFS=${DEFS:-"USE_AREA USE_FILES USE_CMFB"}
CMM_OWN=""
APPDIR=$TOP/qedit
if [ "$APP" = qview ]
then
   APPDIR=$TOP/qview
   SOURCES="view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import area files"
   DEFS="USE_QT4 USE_CMM USE_AREA USE_FILES USE_LAMBDA USE_CMFB"
   # the sources of the compiler ../cmm (as ../qt4-x11/build-qview.sh)
   CMM_OWN="cmm_lexer cmm_parser cmm_data cmm_product cmm_decl comp comp-passes comp-lower cmm-classes lower-lifetime
    cmm-passes sem-types type-rules c2cpp cpp-common cpp-lib c2py qt-comp
    c2py-qt instr-asm instr-asm-data instr-asm-stat instr-asm-class instr-pasm
    cminirt-host basic basic-expr basic-ffi dump cmm-front cmm-app"
fi

src_of () { if [ -f "$APPDIR/$1.cc" ]; then echo "$APPDIR/$1.cc"; else echo "$TOP/qview/$1.cc"; fi; }

D_CMM=""; D_MOC=""
for d in $DEFS; do D_CMM="$D_CMM -D $d"; D_MOC="$D_MOC -D$d"; done
# (toaru-compile/include before the headers of the port: its _cheader.h - __redirect (stat,
#  __statns) as cmm reads it - and its syscall.h without inline assembly)
STD="-isystem $CXXINC -isystem $CXXINC/x86_64-pc-toaru -isystem $CXXINC/backward -isystem $GCCLIB/include -isystem $TOP/toaru-compile/include -isystem $TOP/qt4-toaru/sysroot/include"
QT_DEFS="-D __linux__=1 -D QT_NO_QWS_MULTIPROCESS -D _REENTRANT -D QT_NO_USING_NAMESPACE -D QT_MOC_COMPAT -D QT_NO_DEBUG"
QT_INC="-isystem $OUT/include -isystem $OUT/include/QtCore -isystem $OUT/include/QtGui"
MOC_INC="-I $OUT/include -I $OUT/include/QtCore -I $OUT/include/QtGui -I $TOP/qt4-toaru/cmfb"
INC="-I $APPDIR -I $TOP/qview -I $TOP/utils -I $TOP/gram -I $TOP/cmm -I $TOP/cminirt -I $TOP/qt4-toaru/cmfb -I $B/moc"
CMM="$CMM_BIN --lib-headers --lib-inline --mangle=itanium -imacros $OUT/predef.h -isystem $TOP/cminirt/include/cxx-std $STD $QT_INC $QT_DEFS $INC $D_CMM"
# (sources of C: the headers of the port - the ones of ToaruOS with its additions)
CMMC="$CMM_BIN --far-externs --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $TOP/qt4-toaru/sysroot/include -I $TOP/qt4-toaru/cmfb -I $TOP/cminirt"

fail=0
one () {   # one NAME SOURCE COMMAND...
   n=$1; src=$2; shift 2
   OBJECTS="$OBJECTS $B/cmm/$n.o"
   if [ -n "${REUSE:-}" ] && [ -f "$B/cmm/$n.o" ] && [ "$B/cmm/$n.o" -nt "$src" ] && [ "$B/cmm/$n.o" -nt "$CMM_BIN" ]
   then printf "  %-14s %s\n" "$n" "kept"; return
   fi
   rm -f "$B/cmm/$n.o"
   "$@" --pasm "$B/cmm/$n.asm" "$src" > "$B/cmm/$n.log" 2>&1
   if [ -f "$B/cmm/$n.o" ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' "$B/cmm/$n.log" | cut -c1-150)"; fail=1; fi
   printf "  %-14s %s\n" "$n" "$r"
}

echo "1. cmm (Qt 4.4.3 of _build/qt4-toaru, the headers of ToaruOS and of its libstdc++)"
OBJECTS=""
for h in $MOC_HEADERS
do "$MOC" $D_MOC $MOC_INC $INC "$APPDIR/$h.h" -o "$B/moc/${h}_moc.cpp" || exit 2
done
"$MOC" $MOC_INC "$TOP/qt4-toaru/cmfb/cmfb-qws.cpp" -o "$B/moc/cmfb-qws.moc" || exit 2
one toaru-cxx-init "$TOP/qt4-toaru/compat/toaru-cxx-init.cc" $CMM
for f in $SOURCES; do one "$f" "$(src_of "$f")" $CMM; done
for f in $UTILS; do one "$f" "$TOP/utils/$f.cc" $CMM; done
for h in $MOC_HEADERS; do one "${h}_moc" "$B/moc/${h}_moc.cpp" $CMM; done
if [ -n "$CMM_OWN" ]
then
   make -s -C "$TOP/cmm" parser > /dev/null   # (the generated sources of the parser)
   for f in $CMM_OWN
   do
      src=$TOP/cmm/$f.cc; [ -f "$TOP/cmm/$f.cpp" ] && src=$TOP/cmm/$f.cpp
      one "$f" "$src" $CMM
   done
   # the assemblers of the generators (C): one object of each library, only its interface is global
   asm_library ()   # directory, pattern of the global symbols ("" = all), sources
   {
      dir=$1; keep=$2; shift 2
      mkdir -p "$B/$dir"; objs=""
      for f in "$@"
      do
         rm -f "$B/$dir/$f.o"
         $CMMC -I "$TOP/$dir" --pasm "$B/$dir/$f.asm" "$TOP/$dir/$f.c" > "$B/$dir/$f.log" 2>&1
         if [ -f "$B/$dir/$f.o" ]; then r=OK; else r="FAIL: $(grep -a -m1 -E ' error: |^error: ' "$B/$dir/$f.log" | cut -c1-150)"; fail=1; fi
         printf "  %-14s %s\n" "$dir/$f" "$r"
         objs="$objs $B/$dir/$f.o"
      done
      [ $fail = 0 ] || return
      ld -r $objs -o "$B/$dir/lib.o" || fail=1
      [ -z "$keep" ] || { set -f; objcopy --wildcard $keep "$B/$dir/lib.o" || fail=1; set +f; }
      OBJECTS="$OBJECTS $B/$dir/lib.o"
   }
   asm_library asm "" pasmlib code def expr inst key oth asmlist
   one toaru-ffi-stub "$TOP/qt4-toaru/compat/toaru-ffi-stub.c" $CMMC
fi
one cmfb-qws "$TOP/qt4-toaru/cmfb/cmfb-qws.cpp" $CMM
one cmfb-yutani "$TOP/qt4-toaru/cmfb/cmfb-yutani.c" $CMMC
one toaru-compat "$TOP/qt4-toaru/compat/toaru-compat.c" $CMMC
one toaru-qsort "$TOP/qt4-toaru/compat/toaru-qsort.c" $CMMC
one cminirt "$TOP/cminirt/cminirt.c" $CMMC
[ $fail = 0 ] || exit 1

echo "2. link (ld: the objects of Qt compiled by cmm, libstdc++.a of the cross gcc, libc.so of cmm)"
qt_objs=""
for src in $(awk '/^OK/{print $2}' "$CMM_CLASSES")
do
   name=$(basename "$src" .cpp); name=${name%.c}
   case " ${QT_GXX:-} " in *" $name "*) qt_objs="$qt_objs $OUT/gxx/$name.o" ;; *) qt_objs="$qt_objs $OUT/cmm/$name.o" ;; esac
done
# (the sources that cmm does not compile yet: the objects of g++ of gxx-compile.sh, when they are there)
for src in $(awk '/^FAIL/{print $2}' "$CMM_CLASSES")
do
   name=$(basename "$src" .cpp); name=${name%.c}
   if [ -f "$OUT/gxx/$name.o" ]; then qt_objs="$qt_objs $OUT/gxx/$name.o"; echo "  (by g++: $src)"; else echo "  (missing: $src)"; fi
done
rm -f "$B/$APP.bin"
ld -nostdlib --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T "$U/exec.ld" -Ttext-segment=0x40000000 \
   --dynamic-linker /lib/ld.so --eh-frame-hdr -rpath-link "$U/linklib" -o "$B/$APP.bin" \
   "$U/lib/crt0.o" "$U/lib/crti.o" "$GCCLIB/crtbegin.o" \
   $OBJECTS $qt_objs \
   "$GCC_LOCAL/x86_64-pc-toaru/lib/libstdc++.a" "$GCCLIB/libgcc.a" "$GCCLIB/libgcc_eh.a" \
   -L "$U/linklib" -ltoaru_decorations -ltoaru_yutani -lc -lm "$GCCLIB/libgcc.a" \
   "$GCCLIB/crtend.o" "$U/lib/crtn.o" > "$B/link.log" 2>&1
grep "undefined reference to" "$B/link.log" | sed "s/.*undefined reference to \`\(.*\)'.*/\1/" | sort -u > "$B/undefined.sym"
c++filt < "$B/undefined.sym" > "$B/undefined.txt"
if [ ! -f "$B/$APP.bin" ] || grep -q 'undefined reference\|multiple definition' "$B/link.log"
then
   grep -m5 'multiple definition' "$B/link.log"
   echo "  FAIL: $(wc -l < "$B/undefined.sym") undefined symbols ($B/undefined.txt)"
   exit 1
fi
echo "  $B/$APP.bin ($(stat -c %s "$B/$APP.bin") bytes; Qt, $APP and the libc by cmm)"
