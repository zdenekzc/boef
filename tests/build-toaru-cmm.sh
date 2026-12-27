#!/bin/sh
# build-toaru-cmm.sh - build the kernel of ToaruOS 2.3.2 with cmm --pasm + pasm and
# start QEMU with it (the root file system is the ramdisk of the release ISO).
# The same experiment as tests/build-toaru-cmini.sh of /abc/cmini, with cmm in the place of
# cmini; see toaru-compile/README.md.
#
#   sh tests/build-toaru-cmm.sh
#   START=headless TOARU_GUI=0 sh tests/build-toaru-cmm.sh            # no window (serial shell)
#   START=headless TOARU_GUI=0 CHECK=1 sh tests/build-toaru-cmm.sh    # boot, run uname, ps and
#                                                                     # lspci in the guest, stop
#
# Run from anywhere; everything is created in _build/ of this repository:
#   _build/toaru-kernel/   kernel.mb built by toaru-compile/build-kernel.sh (assignment.txt:
#                          the compiler of every kernel .c - cmm for all of them),
#                          ramdisk.tgz (the root file system of the ISO)
#   _build/toaru-userland/ root/ - what cmm compiled of the userland (mod/*.ko: the modules
#                          of the kernel, lib/libc.so, lib/libtoaru_*.so, lib/ld.so, bin/*), ramdisk.tgz - the ramdisk of the ISO
#                          with it
#   _build/toaru-cmm-vm/   QEMU monitor/FIFO/log of the running VM
#
# Needs: _import/toaruos-src + _import/toaruos-2.3.2.iso (seeded from
# /abc/tiny/_import/download when present),
# qemu-system-x86_64, isoinfo, python3, gcc, make, binutils (ld, nm).
# TCC=, START=, TOARU_GUI=, WORK=, CHECK= can be overridden in the environment; TCC_ONLY=,
# TCC_ALL=, CMM_ONLY= are passed to build-kernel.sh.
set -e

TOP=$(cd "$(dirname "$0")/.." && pwd)
cd "$TOP" || exit 2
B=$TOP/_build
TCC=${TCC:-/abc/tiny/_build/tcc-toaru/bin/x86_64-toaru-tcc}
export TCC

say() { echo "== $*"; }
die() { echo "build-toaru-cmm.sh: $*" >&2; exit 2; }
need() {
   command -v "$1" > /dev/null 2>&1 || die "missing $1 (package $2: sudo dnf install $2)"
}
need python3 python3
need make make
need gcc gcc
need ld binutils
need isoinfo genisoimage
need qemu-system-x86_64 qemu-system-x86

# ---- 1. the ToaruOS sources and ISO (_import is not part of git) ----
mkdir -p "$TOP/_import"
if [ ! -d "$TOP/_import/toaruos-src" ]; then
   if [ -d /abc/tiny/_import/download/toaruos-src ]; then
      say "copying ToaruOS 2.3.2 sources from /abc/tiny/_import/download/toaruos-src"
      cp -a /abc/tiny/_import/download/toaruos-src "$TOP/_import/toaruos-src"
   else
      die "missing _import/toaruos-src (git clone --depth 1 --branch v2.3.2 https://github.com/klange/toaruos.git _import/toaruos-src)"
   fi
fi
if [ ! -f "$TOP/_import/toaruos-2.3.2.iso" ]; then
   if [ -f /abc/tiny/_import/download/image.iso ]; then
      say "copying the ToaruOS 2.3.2 ISO from /abc/tiny/_import/download/image.iso"
      cp /abc/tiny/_import/download/image.iso "$TOP/_import/toaruos-2.3.2.iso"
   else
      die "missing _import/toaruos-2.3.2.iso (image.iso of https://github.com/klange/toaruos/releases/tag/v2.3.2)"
   fi
fi

# ---- 2. cmm and pasm of this repository (host binaries) ----
say "building pasm and cmm (make -C asm, make -C cmm)"
make -s -C asm
make -s -C cmm

# ---- 3. the cross TinyCC: only for a kernel source that cmm would not compile (none now) ----
if [ ! -x "$TCC" ]; then
   say "no cross TinyCC ($TCC): every kernel source has to be compiled by cmm"
fi

# ---- 4. the kernel: cmm + pasm (toaru-compile/build-kernel.sh) ----
say "building the ToaruOS kernel with cmm + pasm"
sh "$TOP/toaru-compile/build-kernel.sh"
[ -f "$B/toaru-kernel/kernel.mb" ] || die "missing $B/toaru-kernel/kernel.mb"
[ -s "$B/toaru-kernel/ramdisk.tgz" ] || die "missing $B/toaru-kernel/ramdisk.tgz (the ramdisk of the ISO)"
say "compiled by cmm: $(grep -c '^cmm ' "$B/toaru-kernel/assignment.txt") of $(grep -c . "$B/toaru-kernel/assignment.txt") kernel sources ($B/toaru-kernel/assignment.txt)"

# ---- 4b. the userland compiled by cmm: the modules of the kernel (build-modules.sh), the C
#          library (build-libc.sh: /lib/libc.so of every program), the libraries (build-libs.sh:
#          /lib/libtoaru_*.so), the applications (build-apps.sh: /bin); the ramdisk of the ISO with
#          them in the place of the stock ones ----
say "building the kernel modules with cmm"
sh "$TOP/toaru-compile/build-modules.sh"
say "building the C library with cmm (libc.a, libc.so)"
sh "$TOP/toaru-compile/build-libc.sh"
say "building the libraries with cmm (libtoaru_*.so)"
sh "$TOP/toaru-compile/build-libs.sh"
say "building the applications with cmm (/bin)"
sh "$TOP/toaru-compile/build-apps.sh"
say "building Kuroko, bim and calculator with cmm (/lib/libkuroko.so, /bin/kuroko, /bin/bim)"
sh "$TOP/toaru-compile/build-kuroko.sh"
say "building the dynamic linker with cmm (/lib/ld.so)"
sh "$TOP/toaru-compile/build-ld.sh"
say "building mini-commander and tiny-ide with cmm (/bin/mc, /bin/tiny-ide)"
sh "$TOP/toaru-compile/build-extras.sh"
say "building cmm for ToaruOS (/extras/cmm/cmm.bin, the compiler of tiny-ide)"
sh "$TOP/toaru-compile/build-cmm.sh"
python3 "$TOP/toaru-compile/repack-ramdisk.py" "$B/toaru-kernel/ramdisk.tgz" "$B/toaru-userland/ramdisk.tgz" "$B/toaru-userland/root"

# ---- 5. QEMU with the kernel built by cmm ----
WORK=${WORK:-$B/toaru-cmm-vm}
KERNEL=${KERNEL:-$B/toaru-kernel/kernel.mb}
INITRD=${INITRD:-$B/toaru-userland/ramdisk.tgz}
START=${START:-live}
TOARU_GUI=${TOARU_GUI:-1}
export WORK KERNEL INITRD START TOARU_GUI
VM=$TOP/toaru-compile/toaru-vm.sh

if [ "$START" = live ] && [ "$TOARU_GUI" != 0 ] &&
   [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
   die "START=live needs a display (DISPLAY / WAYLAND_DISPLAY); for no window use START=headless TOARU_GUI=0"
fi

# an older VM in our own working directory
bash "$VM" stop > /dev/null 2>&1 || true
say "starting QEMU ($START)"
# redirect to a file: the FIFO holder sleep of toaru-vm.sh inherits stderr and
# would keep a pipe of this script open forever (and it is not our output)
vmstart=$B/toaru-cmm-vm-start.log
if ! bash "$VM" start > "$vmstart" 2>&1; then
   cat "$vmstart" >&2
   exit 1
fi
cat "$vmstart"

if [ -n "${CHECK:-}" ]; then
   # the guest shell on the serial line: the kernel has booted, runs the user mode and answers
   [ "$START" = headless ] || die "CHECK=1 needs START=headless (the serial shell)"
   ok=0
   for k in 1 2 3 4 5 6 7 8 9 10 11 12; do
      sleep 5
      if bash "$VM" log 400 | grep -q 'root@livecd'; then ok=1; break; fi
   done
   if [ $ok = 1 ]; then
      bash "$VM" send 'uname -a' > /dev/null; sleep 2
      bash "$VM" send 'ps' > /dev/null; sleep 2
      bash "$VM" send 'cat /proc/version' > /dev/null; sleep 2
      bash "$VM" send 'lspci' > /dev/null; sleep 2
   fi
   bash "$VM" log 600 | grep -a -E 'Misaka|ToaruOS|^ *[0-9]+ |^[0-9a-f]+:[0-9a-f]+\.' | sort -u | head -40
   bash "$VM" stop > /dev/null 2>&1 || true
   # uname: the shell runs; lspci: /proc/pci is printed right (%04x of the kernel printf);
   # [enp0s4]: the modules were loaded (the network card has its kernel thread)
   if [ $ok = 1 ] && grep -a -q 'Misaka livecd' "$WORK/out.log" &&
      grep -a -q 'Ethernet controller' "$WORK/out.log" && grep -a -q 'enp0s4' "$WORK/out.log"; then
      echo "== CHECK: O.K. (the kernel booted to the shell: uname, ps with the thread of the network card, lspci)"
      exit 0
   fi
   echo "== CHECK: FAIL (no shell prompt, or uname / lspci / the network thread missing; log $WORK/out.log, kernel log $WORK/ttyS0.log)"
   exit 1
fi

case "$START" in
   live)
      echo "== ToaruOS desktop is booting in a QEMU window (kernel: $KERNEL)"
      ;;
   *)
      echo "== ToaruOS is booting; log: $WORK/out.log (send commands: WORK=$WORK bash $VM send '...')"
      ;;
esac
echo "== stop: WORK=$WORK bash $VM stop"
