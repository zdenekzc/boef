#!/bin/sh
# install-qedit.sh - qedit of build-qedit.sh into the tree of the ramdisk of ToaruOS
# (_build/toaru-userland/root, packed by ../toaru-compile/repack-ramdisk.py):
#   /extras/qedit/qedit.bin           the program (Qt 4.4.3 inside)
#   /extras/qedit/qedit-desktop.sh    starts the desktop and qedit in it (the kernel option
#                                     start=/extras/qedit/qedit-desktop.sh)
#   /extras/qedit/qedit.sh            qedit in the running desktop (the menu Applications / Extras)
#   /extras/qt4/lib/fonts/*.qpf       the bitmap fonts of Qt for Embedded Linux
#   /extras/input/example.c           the file qedit opens at its start (../input/example.c)
#   APP=qview sh qt4-toaru/install-qedit.sh: /extras/qview/qview.bin, qview-desktop.sh and
#   tools.ini (the menu Examples: the programs of /extras/examples)
#   QT_SO=1: the program of QT_SO=1 build-qedit.sh, /lib/libQtCore.so.4 and /lib/libQtGui.so.4
#   QT_ISA=arm64: the program of QT_ISA=arm64 build-qedit.sh into _build/toaru-userland-arm64/root
#   (../toaru-compile/arm64/build-userland-arm64.sh puts the tree into the ramdisk)
set -e
APP=${APP:-qedit}
TOP=$(cd "$(dirname "$0")/.." && pwd)
U=$TOP/_build/toaru-userland
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
BIN=$TOP/_build/qt4-toaru/$APP/$APP.bin
STRIP=strip
if [ -n "${QT_SO:-}" ]
then
   BIN=$TOP/_build/qt4-toaru/$APP-so/$APP.bin
   mkdir -p "$U/root/lib" "$U/linklib"
   for so in libQtCore.so.4 libQtGui.so.4; do
      strip -o "$U/root/lib/$so" "$TOP/_build/qt4-toaru/so/$so"
   done
fi
if [ "${QT_ISA:-}" = arm64 ]
then
   U=$TOP/_build/toaru-userland-arm64
   BIN=$TOP/_build/qt4-toaru/$APP-arm64/$APP.bin
   STRIP=aarch64-linux-gnu-strip
fi
[ -f "$BIN" ] || { echo "install-qedit.sh: missing $BIN (APP=$APP sh qt4-toaru/build-qedit.sh)" >&2; exit 2; }
D=$U/root/extras
mkdir -p "$D/$APP" "$D/qt4/lib/fonts" "$D/input"
$STRIP -o "$D/$APP/$APP.bin" "$BIN"
# (helvetica: the default font of the widgets; fixed, courier: the editor)
cp "$SRC"/lib/fonts/helvetica_*.qpf "$SRC"/lib/fonts/fixed_*.qpf "$SRC"/lib/fonts/courier_*.qpf "$D/qt4/lib/fonts/" 2> /dev/null || true
cp "$TOP/input/example.c" "$D/input/"
cat > "$D/$APP/$APP-desktop.sh" <<SH
#!/bin/esh
export QT_QWS_FONTDIR=/extras/qt4/lib/fonts
export CMFB_SIZE=1000x700
/bin/live-session &
sleep 4
cd /extras/$APP
exec /extras/$APP/$APP.bin
SH
chmod 755 "$D/$APP/$APP-desktop.sh"
# (the menu Extras of the panel: the program in the running desktop - ../toaru-compile/build-extras.sh)
cat > "$D/$APP/$APP.sh" <<SH
#!/bin/esh
export QT_QWS_FONTDIR=/extras/qt4/lib/fonts
export CMFB_SIZE=1000x700
cd /extras/$APP
exec /extras/$APP/$APP.bin
SH
chmod 755 "$D/$APP/$APP.sh"
if [ "$APP" = qview ] && [ "${QT_ISA:-}" = arm64 ] && [ ! -d "$D/examples" ]
then
   # (aarch64: no build-extras.sh yet - the sources of the examples, as ../toaru-compile/build-extras.sh)
   mkdir -p "$D/examples"
   cp "$TOP"/tiny-ide/demo/*.c "$D/examples/"
   for n in avl btree dama jezdec veze heapsort quicksort; do cp "$TOP/tests/examples/$n.cc" "$D/examples/"; done
fi
if [ "$APP" = qview ]
then
   # the menu Examples: the programs that toaru-compile/build-extras.sh puts into /extras/examples
   {
      echo "[cmm-examples]"; echo "title = C-- examples"; echo "files ="
      for n in avl btree dama jezdec veze heapsort quicksort; do echo "    examples/$n.cc"; done
      echo; echo "[c-examples]"; echo "title = C examples"; echo "files ="
      echo "    examples/hello.c"; echo "    input/example.c"
   } > "$D/qview/tools.ini"
fi
echo "$APP for ToaruOS: root/extras/$APP/$APP.bin ($(stat -c %s "$D/$APP/$APP.bin") bytes)"
