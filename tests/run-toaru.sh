#!/bin/bash
# tests/run-toaru.sh - ToaruOS with qview in a QEMU window (graphical desktop)
#
#   ./tests/run-toaru.sh
#
# What it does (everything can be deleted and run again at any time):
#   1. checks the tools/packages; missing ones are listed with an install hint,
#   2. downloads into _import/ what is missing (tests/toaru-import.sh, sha256 checked): the
#      ToaruOS 2.3.2 ISO, the sources of Qt 4.4.3, the cross gcc runtime (gcc_local),
#   3. builds the flat ToaruOS sysroot (_build/toaru-sysroot) from the ISO: crt0.o,
#      crti.o, crtn.o, libc.a (with our qsort), the headers of qt4-toaru/sysroot/include
#      and libtoaru-compat.a,
#   4. builds Qt 4.4.3 (static, QWS) with the hybrid compiler
#      (host gcc + target libc/libstdc++ from gcc_local): _build/qt-toaru,
#   5. builds qview for ToaruOS: _build/qview/qview-toaru.bin (BACKEND=yutani - a window
#      of the ToaruOS desktop; the Yutani client sources are extracted from the ISO),
#   6. packs qview-toaru.bin, QPF fonts and the session script into /extras of the
#      stock ramdisk: _build/ramdisk.tgz and _build/kernel.mb, and, when isoinfo,
#      genisoimage, mkfs.fat, mmd, mcopy and fallocate are present, _build/toaru-qt.iso,
#   7. starts a VISIBLE QEMU: the ToaruOS desktop (Yutani, wallpaper, panel) with the
#      qview window.
#
# qview is also in /extras for the terminal: /extras/qview-toaru.bin
# Stop the VM:  kill $(cat _build/qemu.pid)
#
# Optional environment:
#   TOARU_ISO=/path/image.iso   use this ISO instead of the download
#   QT_SRC=/path/qt-4.4.3       Qt source tree (default _build/qt-toaru-src, unpacked from _import)
#   TOARU_GCC_LOCAL=/path       cross gcc runtime (default _import/gcc_local, downloaded)
#   VISIBLE=0                   no window (only the artifacts and the VM start message)
#   QEMU_DISPLAY=gtk|sdl        display backend (default gtk)
set -euo pipefail

REPO_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
TOARU_QT=$REPO_ROOT/qt4-toaru
BUILD=$REPO_ROOT/_build
TOP=$REPO_ROOT
. "$TOP/tests/toaru-import.sh"
ISO=${TOARU_ISO:-$IMPORT_ISO}
QT_SRC_GIVEN=${QT_SRC:-}
QT_SRC=${QT_SRC:-$BUILD/qt-toaru-src}
SYSROOT=$BUILD/toaru-sysroot
QTB=$BUILD/qt-toaru
TOARU_SRC=$BUILD/toaru-src
QVOUT=$BUILD/qview
PUSH=$BUILD/push/qt-toaru
WORK=$BUILD/qt-ramdisk
RAMDISK=$BUILD/ramdisk.tgz
KERNEL=$BUILD/kernel.mb
OUT_ISO=$BUILD/toaru-qt.iso
VISIBLE=${VISIBLE:-1}
QEMU_DISPLAY=${QEMU_DISPLAY:-gtk}

die() { echo "error: $*" >&2; exit 1; }
note() { echo "== $*"; }

mkdir -p "$BUILD"

# ---------------------------------------------------------------- packages
MISSING=()
need() { command -v "$1" > /dev/null 2>&1 || MISSING+=("$1: $2"); }
need gcc        "sudo dnf install gcc (apt install gcc)"
need g++        "sudo dnf install gcc-c++ (apt install g++)"
need make       "sudo dnf install make"
need python3    "sudo dnf install python3"
need tar        "sudo dnf install tar"
need gzip       "sudo dnf install gzip"
need isoinfo    "sudo dnf install genisoimage (apt install genisoimage)"
need qemu-system-x86_64 "sudo dnf install qemu-system-x86 (apt install qemu-system-x86)"
need fakeroot   "sudo dnf install fakeroot (apt install fakeroot) - without it sudo in the guest loses setuid"
need curl       "sudo dnf install curl"
need patch      "sudo dnf install patch"
[ -z "$QT_SRC_GIVEN" ] || [ -d "$QT_SRC" ] || MISSING+=("Qt 4.4.3 source tree: QT_SRC=$QT_SRC does not exist")
[ -z "${TOARU_ISO:-}" ] || [ -f "$ISO" ] || MISSING+=("ToaruOS ISO: TOARU_ISO=$ISO does not exist")
if [ ${#MISSING[@]} -gt 0 ]; then
   echo "missing packages/prerequisites:" >&2
   printf '  %s\n' "${MISSING[@]}" >&2
   exit 1
fi

if [ "$VISIBLE" = 1 ] && [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
   die "no graphical display (DISPLAY is not set); use VISIBLE=0 for the artifacts only"
fi

# ---------------------------------------------------------------- 1) downloads
[ -n "${TOARU_ISO:-}" ] || import_iso
import_gcc
GCC_LOCAL=$TOARU_GCC_LOCAL
if [ ! -d "$QT_SRC" ]; then
   # (a tree of its own: build-qt.sh patches it)
   import_qt
   note "unpacking Qt 4.4.3 into $QT_SRC"
   rm -rf "$QT_SRC.part"
   mkdir -p "$QT_SRC.part"
   tar -xzf "$IMPORT_QT" -C "$QT_SRC.part" --strip-components=1 || die "cannot unpack $IMPORT_QT"
   # what a current g++ refuses in the sources of 2008 (the patches of qt4/build-ref.sh)
   for p in "$REPO_ROOT"/qt4/patches/*.patch; do
      patch -p1 -N -s -d "$QT_SRC.part" < "$p" || die "patch failed: $p"
   done
   mv "$QT_SRC.part" "$QT_SRC"
fi
note "ISO: $ISO"

# kernel and ramdisk from the ISO (the ramdisk also carries the ToaruOS sources)
mkdir -p "$WORK"
isoinfo -R -i "$ISO" -x /kernel > "$WORK/kernel.orig" || die "cannot extract kernel from $ISO"
isoinfo -R -i "$ISO" -x /ramdisk.igz > "$WORK/ramdisk.igz" || die "cannot extract ramdisk.igz"
gzip -dc "$WORK/ramdisk.igz" | tar xf - -C "$WORK" lib usr/lib/libgcc_s.so usr/lib/libgcc_s.so.1 \
   src/lib/yutani.c src/lib/pex.c src/lib/hashmap.c src/lib/list.c 2> /dev/null \
   || die "the ISO ramdisk is missing lib/ or src/lib/ (not ToaruOS 2.3.2?)"

# ---------------------------------------------------------------- 2) sysroot
if [ ! -f "$SYSROOT/libc.a" ]; then
   note "building the flat ToaruOS sysroot ($SYSROOT)"
   mkdir -p "$SYSROOT/include"
   cp "$WORK/lib/crt0.o" "$WORK/lib/crti.o" "$WORK/lib/crtn.o" "$WORK/lib/libc.a" "$SYSROOT/"
fi
# the headers and the compat layer of the port may have changed since the sysroot was created
cp -a "$TOARU_QT/sysroot/include/." "$SYSROOT/include/"
TOARU_SYSROOT="$SYSROOT" TOARU_GCC_LOCAL="$GCC_LOCAL" sh "$TOARU_QT/scripts/build-compat.sh"
# the dynamic runtime (ld.so, libc.so, libtoaru_*.so) for qview and the decorators
rm -rf "$SYSROOT/dyn"
mkdir -p "$SYSROOT/dyn"
cp "$WORK"/lib/libc.so "$WORK"/lib/ld.so "$WORK"/lib/libm.so "$SYSROOT/dyn/"
cp "$WORK"/lib/libtoaru_*.so "$SYSROOT/dyn/"
cp "$WORK"/usr/lib/libgcc_s.so* "$SYSROOT/dyn/"
ln -sf libgcc_s.so.1 "$SYSROOT/dyn/libgcc_s.so"

# ---------------------------------------------------------------- 3) ToaruOS sources (Yutani client)
if [ ! -f "$TOARU_SRC/yutani.c" ]; then
   note "extracting the Yutani client sources into $TOARU_SRC"
   mkdir -p "$TOARU_SRC"
   cp "$WORK/src/lib/yutani.c" "$WORK/src/lib/pex.c" "$WORK/src/lib/hashmap.c" "$WORK/src/lib/list.c" "$TOARU_SRC/"
fi

# ---------------------------------------------------------------- 4) Qt 4.4.3
export TOARU_QT_BIN=$TOARU_QT/hybrid TOARU_GCC_LOCAL="$GCC_LOCAL" TOARU_SYSROOT="$SYSROOT"
# build-qt.sh also applies the port patches; an existing build is only refreshed
note "Qt 4.4.3 for ToaruOS (incremental build, patches applied)"
QT_SRC="$QT_SRC" QTB="$QTB" sh "$TOARU_QT/scripts/build-qt.sh" || die "Qt build failed"

# ---------------------------------------------------------------- 5) qview
note "building qview for ToaruOS"
TOARU_QTBUILD="$QTB" TOARU_SRC="$TOARU_SRC" OUT="$QVOUT" BACKEND=yutani \
   sh "$TOARU_QT/scripts/build-qview.sh" || die "qview build failed"

# ---------------------------------------------------------------- 6) ramdisk, kernel, iso
note "preparing the payload in /extras"
rm -rf "$PUSH" "$WORK/root"
mkdir -p "$PUSH/fonts"
cp "$QVOUT/qview-toaru.bin" "$PUSH/"
cp "$QT_SRC/lib/fonts/"*.qpf "$PUSH/fonts/"
cat > "$PUSH/qview-desktop.sh" <<'EOF'
#!/bin/esh
export QT_QWS_FONTDIR=/extras/fonts
/bin/live-session &
sleep 3
exec /extras/qview-toaru.bin
EOF
chmod 755 "$PUSH/qview-desktop.sh"

note "repacking the ramdisk with qview"
# The unpack and the repack must happen in ONE fakeroot session: without it the
# owner of the stock files (root, and setuid bits like /bin/sudo) is lost and the
# desktop shows blue icons, sudo refuses to work.
cat > "$WORK/pack.sh" <<'PACK'
set -e
rm -rf "$WORK/root"
mkdir -p "$WORK/root"
gzip -dc "$WORK/ramdisk.igz" | tar --same-owner -xf - -C "$WORK/root"
mkdir -p "$WORK/root/extras"
cp -a "$PUSH/." "$WORK/root/extras/"
chown -R 1000:1000 "$WORK/root/extras"
(cd "$WORK/root" && find . -mindepth 1 -maxdepth 1 -printf "%P\0" | tar --null --numeric-owner -cf - -T -) \
   | gzip -9 -n > "$RAMDISK"
PACK
export WORK PUSH RAMDISK
if command -v fakeroot > /dev/null; then
   fakeroot -- bash "$WORK/pack.sh"
else
   bash "$WORK/pack.sh"
fi
# kernel without the multiboot VBE request (QEMU's multiboot loader refuses it)
python3 -I - "$WORK/kernel.orig" "$KERNEL" <<'PY'
import struct, sys
data = bytearray(open(sys.argv[1], "rb").read())
idx = data.find(struct.pack("<I", 0x1BADB002))
if idx < 0: sys.exit("multiboot1 header not found in the kernel")
magic, flags, checksum = struct.unpack_from("<III", data, idx)
flags &= ~0x4
struct.pack_into("<III", data, idx, magic, flags, (-(magic + flags)) & 0xFFFFFFFF)
open(sys.argv[2], "wb").write(bytes(data))
PY
note "ramdisk: $RAMDISK"
note "kernel:  $KERNEL"

if command -v genisoimage > /dev/null && command -v mkfs.fat > /dev/null && \
   command -v mmd > /dev/null && command -v mcopy > /dev/null && command -v fallocate > /dev/null
then
   note "creating $OUT_ISO"
   rm -rf "$WORK/iso"
   mkdir -p "$WORK/iso"
   while IFS= read -r path; do
      [ -z "$path" ] && continue
      rel=${path#/}
      [ -z "$rel" ] && continue
      mkdir -p "$WORK/iso/$(dirname "$rel")"
      if isoinfo -R -i "$ISO" -x "$path" > "$WORK/.x" 2>/dev/null && [ -s "$WORK/.x" ]; then
         mv "$WORK/.x" "$WORK/iso/$rel"
      else rm -f "$WORK/.x"; mkdir -p "$WORK/iso/$rel"; fi
   done < <(isoinfo -R -f -i "$ISO")
   cp "$RAMDISK" "$WORK/iso/ramdisk.igz"
   cp "$KERNEL" "$WORK/iso/kernel"
   # the EFI loader lives inside the stock fat.img, not in the ISO directory
   isoinfo -R -i "$ISO" -x /fat.img > "$WORK/fat.orig" 2>/dev/null || die "cannot extract /fat.img"
   mcopy -i "$WORK/fat.orig" ::/efi/boot/bootx64.efi "$WORK/bootx64.efi" || die "cannot extract bootx64.efi from fat.img"
   SIZE=$(du -s -B 2048 "$WORK/iso/kernel" "$WORK/iso/ramdisk.igz" "$WORK/bootx64.efi" | awk '{s+=$1} END {print s+2000}')
   CLUSTERS=$((SIZE + 64)); ((CLUSTERS < 4200)) && CLUSTERS=4200
   fallocate -l $((CLUSTERS * 2048)) "$WORK/fat.img"
   mkfs.fat -F 16 -s 1 -S 2048 "$WORK/fat.img" > /dev/null
   mmd -i "$WORK/fat.img" ::/efi ::/efi/boot
   mcopy -i "$WORK/fat.img" "$WORK/iso/kernel" "::/kernel"
   mcopy -i "$WORK/fat.img" "$WORK/iso/ramdisk.igz" "::/ramdisk.igz"
   mcopy -i "$WORK/fat.img" "$WORK/bootx64.efi" "::/efi/boot/bootx64.efi"
   cp "$WORK/fat.img" "$WORK/iso/fat.img"
   genisoimage -V TOARUOS -R -J -b boot.sys -c bootcat -no-emul-boot -boot-load-size 44 \
      -eltorito-alt-boot -e fat.img -no-emul-boot -o "$OUT_ISO" "$WORK/iso" > /dev/null
   note "ISO:     $OUT_ISO"
else
   note "genisoimage/mtools missing - skipping $OUT_ISO (kernel+initrd are enough)"
fi

# ---------------------------------------------------------------- 7) visible QEMU
if [ "$VISIBLE" = 0 ]; then
   echo "VISIBLE=0: start manually with"
   echo "  qemu-system-x86_64 -M pc -m 1024 -kernel $KERNEL -initrd $RAMDISK -append 'root=/dev/ram0 migrate start=/extras/qview-desktop.sh' -vga std -display gtk"
   exit 0
fi
ACCEL=""
[ -w /dev/kvm ] && ACCEL="-enable-kvm"
note "starting ToaruOS in a QEMU window (desktop + qview)"
qemu-system-x86_64 -M pc -m 1024 -smp 2 $ACCEL \
   -kernel "$KERNEL" -initrd "$RAMDISK" \
   -append "root=/dev/ram0 migrate start=/extras/qview-desktop.sh" \
   -vga std -netdev user,id=n0 -device e1000,netdev=n0 -no-reboot \
   -display "$QEMU_DISPLAY" -serial "file:$BUILD/qemu-serial.log" \
   > "$BUILD/qemu.log" 2>&1 &
echo $! > "$BUILD/qemu.pid"
disown 2> /dev/null || true
echo "The desktop appears after about 15 s; qview is the window in the middle."
echo "Stop the VM:  kill \$(cat $BUILD/qemu.pid)"
