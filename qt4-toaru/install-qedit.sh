#!/bin/sh
# install-qedit.sh - qedit of build-qedit.sh into the tree of the ramdisk of ToaruOS
# (_build/toaru-userland/root, packed by ../toaru-compile/repack-ramdisk.py):
#   /extras/qedit/qedit.bin           the program (Qt 4.4.3 inside)
#   /extras/qedit/qedit-desktop.sh    starts the desktop and qedit in it (the kernel option
#                                     start=/extras/qedit/qedit-desktop.sh)
#   /extras/qt4/lib/fonts/*.qpf       the bitmap fonts of Qt for Embedded Linux
#   /extras/input/example.c           the file qedit opens at its start (../input/example.c)
#   APP=qview sh qt4-toaru/install-qedit.sh: /extras/qview/qview.bin, qview-desktop.sh and
#   tools.ini (the menu Examples: the programs of /extras/examples)
set -e
APP=${APP:-qedit}
TOP=$(cd "$(dirname "$0")/.." && pwd)
U=$TOP/_build/toaru-userland
SRC=${QT4_TOARU_SRC:-$TOP/_build/qt4-toaru-src}
BIN=$TOP/_build/qt4-toaru/$APP/$APP.bin
[ -f "$BIN" ] || { echo "install-qedit.sh: missing $BIN (APP=$APP sh qt4-toaru/build-qedit.sh)" >&2; exit 2; }
D=$U/root/extras
mkdir -p "$D/$APP" "$D/qt4/lib/fonts" "$D/input"
strip -o "$D/$APP/$APP.bin" "$BIN"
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
