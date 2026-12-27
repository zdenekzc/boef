#!/bin/sh
# build-extras.sh - mini-commander (/bin/mc) and tiny-ide (/bin/tiny-ide) for ToaruOS 2.3.2,
# compiled by cmm --pasm with the headers of ToaruOS and the small curses of
# toaru-compile/curses (one byte per cell, escape sequences of the terminal), linked by GNU ld
# as the applications of build-apps.sh (dynamically, with libc.so).
#
#   sh toaru-compile/build-extras.sh        after build-kernel.sh, build-libc.sh, build-apps.sh
#
# Results in _build/toaru-userland: obj/extras/, root/bin/mc, root/bin/tiny-ide, root/etc/panel.menu
# (the menu Applications with Extras),
# root/extras/{mini-commander,tiny-ide,examples} (the sources, for a look in the system).
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
SRC=$TOP/_build/toaru-kernel/src
U=$TOP/_build/toaru-userland
OBJ=$U/obj/extras
CMM=$TOP/cmm/cmm.bin
die() { echo "build-extras.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make -C cmm)"
[ -f $U/lib/libc.so ] && [ -f $U/exec.ld ] || die "missing the libc and exec.ld of $U (sh toaru-compile/build-libc.sh, build-apps.sh)"
rm -rf "$U/obj/extras" "$U/root/extras/mini-commander" "$U/root/extras/tiny-ide" "$U/root/extras/examples" "$U/root/bin/mc" "$U/root/bin/tiny-ide"
mkdir -p $OBJ $U/root/bin $U/root/extras
# (TOARU_CMINI: the name of the port to ToaruOS in the sources, as in /abc/cmini;
#  TOARU_CMM: tiny-ide compiles with cmm - /extras/cmm/cmm.bin of build-cmm.sh)
CMMF="$CMM --far-externs --lib-headers -imacros $TOP/toaru-compile/predef.h -D TOARU_CMINI=1 -D TOARU_CMM=1 -I $TOP/toaru-compile/curses -I $TOP/toaru-compile/include -I $SRC/base/usr/include"
cc() {   # cc DIR NAME => $OBJ/DIR-NAME.o
   timeout 300 $CMMF -I $TOP/$1 --pasm $OBJ/$(basename $1)-$2.asm $TOP/$1/$2.c > $OBJ/$(basename $1)-$2.log 2>&1 && [ -s $OBJ/$(basename $1)-$2.o ] ||
      { grep -a -m3 -E 'error' $OBJ/$(basename $1)-$2.log; die "$1/$2.c is not compiled"; }
   objcopy --remove-section .eh_frame --remove-section .rela.eh_frame $OBJ/$(basename $1)-$2.o
}
link() {   # link PROGRAM OBJECTS
   p=$1; shift
   ld -nostdlib --hash-style=sysv -z noseparate-code -z norelro -z max-page-size=0x1000 -T $U/exec.ld -Ttext-segment=0x40000000 \
      --dynamic-linker /lib/ld.so -rpath-link $U/linklib --no-undefined \
      -o $U/root/bin/$p $U/lib/crt0.o $U/lib/crti.o "$@" $U/lib/crtn.o -L $U/linklib -lc > $OBJ/$p-link.log 2>&1 ||
      { grep -m5 -E 'undefined|error' $OBJ/$p-link.log; die "$p is not linked"; }
}
cc toaru-compile/curses curses8
cc toaru-compile/curses glue
objs=""
for n in mc cmd operations dialog filelist init panel ui view_edit progress; do cc mini-commander $n; objs="$objs $OBJ/mini-commander-$n.o"; done
link mc $objs $OBJ/curses-curses8.o $OBJ/curses-glue.o
objs=""
for n in main app editor runner ui dialogs; do cc tiny-ide $n; objs="$objs $OBJ/tiny-ide-$n.o"; done
link tiny-ide $objs $OBJ/curses-curses8.o $OBJ/curses-glue.o
mkdir -p $U/root/extras/mini-commander $U/root/extras/tiny-ide $U/root/extras/examples
cp $TOP/mini-commander/*.c $TOP/mini-commander/*.h $TOP/mini-commander/README.md $U/root/extras/mini-commander/
cp $TOP/tiny-ide/*.c $TOP/tiny-ide/*.h $TOP/tiny-ide/README.md $U/root/extras/tiny-ide/
cp $TOP/tiny-ide/demo/*.c $U/root/extras/examples/
# (programs in C-- of tests/examples: cmm compiles them in the system with its runtime)
for n in avl btree dama jezdec veze heapsort quicksort; do cp $TOP/tests/examples/$n.cc $U/root/extras/examples/; done
# the menu Applications of the panel: the one of ToaruOS with Extras - mini-commander and tiny-ide
# in a terminal, qedit and qview (their scripts of ../qt4-toaru/install-qedit.sh)
mkdir -p $U/root/etc
awk '{ print } $0 == "&settings,folder,Settings" { print "&extras,folder,Extras" }' $SRC/base/etc/panel.menu > $U/root/etc/panel.menu
cat >> $U/root/etc/panel.menu <<'MENU'
:extras
exec terminal mc,folder,Mini Commander
exec terminal tiny-ide,c,Tiny IDE
exec /extras/qedit/qedit.sh,file,qedit
exec /extras/qview/qview.sh,applications-generic,qview
MENU
grep -q '^&extras' $U/root/etc/panel.menu || die "no Extras in the menu (the menu of the panel changed: $SRC/base/etc/panel.menu)"
echo "extras: mc ($(stat -c %s $U/root/bin/mc) bytes), tiny-ide ($(stat -c %s $U/root/bin/tiny-ide) bytes) by cmm (root/bin)"
