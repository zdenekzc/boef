#!/bin/sh
# build-qt-so.sh - Qt 4.4.3 for ToaruOS (x86_64) in shared libraries: libQtCore.so.4 and
# libQtGui.so.4 of the objects of QT_PIC=1 build-cmm-classes.sh (only the sources of Qt, by cmm
# --pic). A program over them (build-qedit.sh QT_SO=1) is compiled with --far-externs: it takes
# the data of Qt (QString::shared_null, staticMetaObject, ...) from the GOT, no copy of them - the
# libraries are linked with -Bsymbolic and use their own data. What they ask from libstdc++
# (operator new, __cxa_pure_virtual, __dynamic_cast, the virtual tables of the type information)
# comes from the program, which is linked with libstdc++.a; libc.so is a DT_NEEDED library.
#
#   QT_PIC=1 JOBS=6 bash qt4-toaru/build-cmm-classes.sh
#   sh qt4-toaru/build-qt-so.sh   => _build/qt4-toaru/so/{libQtCore.so.4,libQtGui.so.4}
set -e
TOP=$(cd "$(dirname "$0")/.." && pwd)
OUT=$TOP/_build/qt4-toaru
OBJ=$OUT/cmm-pic
LIST=$OUT/cmm-classes-pic.txt
U=$TOP/_build/toaru-userland
D=$OUT/so
die() { echo "build-qt-so.sh: $*" >&2; exit 2; }
[ -f "$LIST" ] || die "missing $LIST (QT_PIC=1 bash qt4-toaru/build-cmm-classes.sh)"
[ -f "$U/shared.ld" ] && [ -f "$U/linklib/libc.so" ] || die "missing the userland of ToaruOS ($U: sh tests/build-toaru-cmm.sh)"
! grep -q '^FAIL' "$LIST" || die "a source of Qt is not compiled ($LIST)"
mkdir -p "$D/obj"

# the module of a source: gui, 3rdparty/libpng => QtGui; zlib is in QtCore (qUncompress), as in Qt
core=""; gui=""
for src in $(awk '/^OK/{print $2}' "$LIST"); do
   rel=$src
   case $rel in moc/*) rel=${rel#moc/} ;; rcc/*) rel=${rel#rcc/} ;; esac
   name=$(basename "$src" .cpp); name=${name%.c}
   # (without .eh_frame, as the libraries of ../toaru-compile: no relocations of it in the library)
   objcopy --remove-section .eh_frame --remove-section .rela.eh_frame "$OBJ/$name.o" "$D/obj/$name.o"
   case $rel in gui/*|3rdparty/libpng/*) gui="$gui $D/obj/$name.o" ;; *) core="$core $D/obj/$name.o" ;; esac
done

link() {   # link SONAME OBJECTS... -- LIBRARIES...
   so=$1; shift
   ld -nostdlib -shared --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T "$U/shared.ld" \
      -Bsymbolic -soname "$so" -o "$D/$so" "$U/lib/crti.o" "$@" "$U/lib/crtn.o" > "$D/$so.log" 2>&1 ||
      { grep -m10 -E 'error|undefined|relocation' "$D/$so.log"; die "$so is not linked ($D/$so.log)"; }
   echo "  $D/$so ($(stat -c %s "$D/$so") bytes)"
}
link libQtCore.so.4 $core -L "$U/linklib" -lc
link libQtGui.so.4 $gui -L "$D" -l:libQtCore.so.4 -L "$U/linklib" -lc
