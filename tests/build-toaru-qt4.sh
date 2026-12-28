#!/bin/sh
# build-toaru-qt4.sh - Qt 4.4.3 (Embedded, QWS) and qedit for ToaruOS 2.3.2, compiled by cmm,
# in the system of tests/build-toaru-cmm.sh (its kernel, libc, libraries and programs by cmm):
#   1. the sources of QtCore and QtGui by cmm --pasm (qt4-toaru/build-cmm-classes.sh; the few
#      that cmm does not compile yet by g++ - qt4-toaru/gxx-compile.sh)
#   2. qedit, the screen driver and the window of the desktop by cmm, linked by ld
#      (qt4-toaru/build-qedit.sh)
#   3. /extras/qedit in the ramdisk (qt4-toaru/install-qedit.sh, toaru-compile/repack-ramdisk.py)
#   4. QEMU with the desktop and qedit in it (start=/extras/qedit/qedit-desktop.sh)
#
#   sh tests/build-toaru-qt4.sh            build and start a visible QEMU
#   START=none sh tests/build-toaru-qt4.sh only build
#   CHECK=1 sh tests/build-toaru-qt4.sh    no window: a screenshot after a while, the faults of
#                                          programs from the log of the kernel (FAIL when qedit fell)
#   JOBS=6 ...                             cmm processes at once (default 4)
#   QT_SO=1 ...                            Qt in the shared libraries /lib/libQtCore.so.4, libQtGui.so.4
#                                          (qt4-toaru/build-qt-so.sh), the program linked with them
#   APP=qview ...                          qview (../qview: the editor with the compiler cmm inside,
#                                          the menus Examples and Project) in place of qedit
# Needs: the userland of tests/build-toaru-cmm.sh (run with START=none first).
# Downloaded into _import when missing (toaru-import.sh): the sources of Qt 4.4.3 and the cross gcc
# for ToaruOS with its libstdc++ (or TOARU_GCC_LOCAL=its directory); moc, uic, rcc of Qt 4.4.3 are
# compiled from the sources (or MOC, UIC, RCC, BOEF).
set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
U=$TOP/_build/toaru-userland
APP=${APP:-qedit}
export APP
say() { echo "== $*"; }
[ -f $U/lib/libc.so ] && [ -f $U/exec.ld ] || { echo "missing $U (START=none sh tests/build-toaru-cmm.sh)" >&2; exit 2; }
. "$TOP/tests/toaru-import.sh"
import_qt
import_gcc
import_qt_tools
say "Qt 4.4.3 for ToaruOS by cmm (the objects that are up to date are kept)"
REUSE=1 JOBS=${JOBS:-4} bash qt4-toaru/build-cmm-classes.sh || true
failed=$(awk '/^FAIL/{print $2}' _build/qt4-toaru/cmm-classes.txt)
if [ -n "$failed" ]; then say "by g++ (not compiled by cmm yet): $(echo $failed)"; sh qt4-toaru/gxx-compile.sh $failed; fi
if [ -n "${QT_SO:-}" ]
then
   say "Qt in shared libraries (cmm --pic)"
   QT_PIC=1 REUSE=1 JOBS=${JOBS:-4} bash qt4-toaru/build-cmm-classes.sh
   sh qt4-toaru/build-qt-so.sh
fi
say "$APP"
REUSE=1 sh qt4-toaru/build-qedit.sh
sh qt4-toaru/install-qedit.sh
python3 toaru-compile/repack-ramdisk.py _build/toaru-kernel/ramdisk.tgz $U/ramdisk.tgz $U/root
if [ "${CHECK:-0}" = 1 ]
then
   KERNEL_ARGS=debug GFX_START=/extras/$APP/$APP-desktop.sh GFX_WAIT=${GFX_WAIT:-50} bash toaru-compile/check-gfx.sh
   if strings _build/toaru-cmm-gfx/ttyS0.log | grep -a "SIGSEGV in /extras/$APP"
   then echo "== CHECK: FAIL ($APP fell)"; exit 1
   fi
   echo "== CHECK: O.K. (the desktop with $APP: _build/toaru-cmm-gfx/screen.ppm; no fault of $APP in the log of the kernel)"
   exit 0
fi
[ "${START:-live}" = none ] && { say "built: $U/ramdisk.tgz with /extras/$APP"; exit 0; }
say "QEMU: the desktop of ToaruOS with $APP (close the window to stop)"
accel="-accel kvm"; [ -r /dev/kvm ] && [ -w /dev/kvm ] || accel=""
exec qemu-system-x86_64 $accel -M pc -m 1024 -smp 2 -kernel _build/toaru-kernel/kernel.mb -initrd $U/ramdisk.tgz \
   -append "root=/dev/ram0 migrate start=/extras/$APP/$APP-desktop.sh vid=auto" -vga std \
   -audiodev none,id=snd0 -device AC97,audiodev=snd0 -netdev user,id=n0 -device e1000,netdev=n0 -no-reboot
