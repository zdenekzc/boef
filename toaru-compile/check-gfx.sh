#!/bin/bash
# check-gfx.sh - the kernel of _build/toaru-kernel booted in QEMU with the graphical session
# (start=live-session), without a window: after GFX_WAIT seconds (default 30) the screen is
# saved by the monitor of QEMU (screendump) and its colours are counted - the desktop with its
# wallpaper has hundreds of them, a screen where the session did not start only a few.
#   bash toaru-compile/check-gfx.sh        prints GFX: O.K. / FAIL; the picture is
#                                          _build/toaru-cmm-gfx/screen.ppm
cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 2
B=$PWD/_build/toaru-kernel; W=$PWD/_build/toaru-cmm-gfx
R=$B/ramdisk.tgz; [ -s $PWD/_build/toaru-userland/ramdisk.tgz ] && R=$PWD/_build/toaru-userland/ramdisk.tgz   # (with what cmm compiled of the userland)
[ -f $B/kernel.mb ] && [ -s $B/ramdisk.tgz ] || { echo "check-gfx.sh: no $B/kernel.mb or ramdisk.tgz (sh toaru-compile/build-kernel.sh)"; exit 2; }
command -v qemu-system-x86_64 > /dev/null || { echo "check-gfx.sh: missing qemu-system-x86_64 (sudo dnf install qemu-system-x86)"; exit 2; }
mkdir -p $W; rm -f $W/mon.sock $W/screen.ppm
accel="-accel kvm"; [ -r /dev/kvm ] && [ -w /dev/kvm ] || accel=""
qemu-system-x86_64 $accel -M pc -m 1024 -smp 2 -kernel $B/kernel.mb -initrd $R \
   -append "root=/dev/ram0 migrate start=${GFX_START:-live-session} vid=auto ${KERNEL_ARGS:-}" -vga std \
   -audiodev none,id=snd0 -device AC97,audiodev=snd0 -netdev user,id=n0 -device e1000,netdev=n0 \
   -no-reboot -display none -serial file:$W/ttyS0.log -monitor unix:$W/mon.sock,server,nowait > $W/qemu.log 2>&1 &
Q=$!
sleep ${GFX_WAIT:-30}
python3 -I - $W <<'PY'
import socket, sys, time
s = socket.socket(socket.AF_UNIX)
s.connect(sys.argv[1] + "/mon.sock")
time.sleep(0.5); s.recv(4096)
s.send(("screendump %s/screen.ppm\n" % sys.argv[1]).encode()); time.sleep(2)
s.send(b"quit\n"); time.sleep(0.5)
PY
sleep 1; kill $Q 2> /dev/null
python3 -I - $W/screen.ppm <<'PY'
import sys
try:
    data = open(sys.argv[1], "rb").read()
except OSError:
    print("GFX: FAIL (no screen dump)"); sys.exit(1)
# P6 <width> <height> <max> and the pixels
parts = data.split(None, 4)
w, h, pix = int(parts[1]), int(parts[2]), parts[4]
colours = set()
for y in range(0, h, 16):
    for x in range(0, w, 16):
        i = (y * w + x) * 3
        colours.add(pix[i:i + 3])
ok = len(colours) > 200
print("GFX: %s (%dx%d, %d colours in the sampled points)" % ("O.K." if ok else "FAIL", w, h, len(colours)))
sys.exit(0 if ok else 1)
PY
