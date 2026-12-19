#!/bin/sh
# build-kernel.sh - the kernel of ToaruOS 2.3.2 built by cmm --pasm + TinyCC + pasm
# (toaru-compile/README.md; the same experiment as toaru-compile/build-kernel.sh of
# /abc/cmini, with cmm in the place of cmini).
#
#   sh toaru-compile/build-kernel.sh
#
# What is built, per file:
#   kernel/*.c       cmm --lib-headers --pasm (it reads the headers of ToaruOS itself,
#                    predef.h holds the predefined macros); the cross TinyCC, when there
#                    is one, for a source cmm would not compile (none now)
#   irq.S            converted to pasm by gas2pasm.py, assembled by pasm
#   kernel-rt.asm    the inline assembly of the C sources as functions (patch-kernel.py)
#   ap-bootstrap.pasm  the startup code of the application processors (out of smp.c)
#   bootstrap.pasm   the entry of the kernel from the bootloader (from bootstrap.S)
#   symbols          generated like util/gensym.krk of ToaruOS (nm -> dq/db), by pasm
#   link             GNU ld with the link.ld of ToaruOS + .bootstrap64 (the 64 bit part of
#                    the entry, pasm cannot switch the mode inside one segment)
#
# Everything is created in _build/toaru-kernel (src = the patched copy of
# _import/toaruos-src, obj = the objects, assignment.txt = the compiler of every source,
# kernel.mb = the bootable kernel for qemu -kernel, ramdisk.tgz = the root of the ISO).
#
#   TCC=...          the cross TinyCC (default /abc/tiny/_build/tcc-toaru/bin/x86_64-toaru-tcc)
#   TCC_ONLY="kernel/misc/list.c ..."   sources that go to TinyCC (to isolate an error)
#   TCC_ALL=1        every source by TinyCC (the kernel without cmm, for comparison)
#   CMM_ONLY="..."   only these sources by cmm, the others by TinyCC

set -e
cd "$(dirname "$0")/.." || exit 2
TOP=$(pwd)
B=${B:-$TOP/_build/toaru-kernel}
SRC=$B/src
OBJ=$B/obj
CMM=$TOP/cmm/cmm.bin
PASM=$TOP/asm/pasm.bin
TCC=${TCC:-/abc/tiny/_build/tcc-toaru/bin/x86_64-toaru-tcc}
TCCLIB=$(dirname "$(dirname "$TCC")")/lib
TCCROOT=$B/tccroot                    # -B of tcc: the patched headers + the ones of tcc
die() { echo "build-kernel.sh: $*" >&2; exit 2; }
[ -x "$CMM" ] || die "missing $CMM (make)"
[ -x "$PASM" ] || die "missing $PASM (make -C asm)"
# (TinyCC is asked only for a source that cmm does not compile: none since 2026-12-19)
HAVE_TCC=0; [ -x "$TCC" ] && HAVE_TCC=1
[ -d "$TOP/_import/toaruos-src/kernel" ] || die "missing _import/toaruos-src (the sources of ToaruOS 2.3.2)"
for t in python3 ld nm; do
   command -v $t > /dev/null 2>&1 || die "missing $t (python3, binutils)"
done

# 1. the sources: a fresh copy with the patches of patch-kernel.py
mkdir -p $B
if [ ! -f $SRC/kernel/arch/x86_64/main.c ] || ! grep -q __arch_rdmsr $SRC/kernel/arch/x86_64/main.c 2>/dev/null ||
   [ $TOP/toaru-compile/patch-kernel.py -nt $B/patch.log ]; then
   rm -rf $SRC
   cp -a $TOP/_import/toaruos-src $SRC
   python3 $TOP/toaru-compile/patch-kernel.py $SRC > $B/patch.log || { cat $B/patch.log; exit 2; }
fi
rm -rf $OBJ
mkdir -p $OBJ
rm -f $B/libtcc1.a
[ $HAVE_TCC = 1 ] && { cp $TCCLIB/libtcc1.a $B/ 2>/dev/null || die "missing $TCCLIB/libtcc1.a"; }

# 2. tcc: the headers (the patched ones of the sources, the ones of tcc: stddef.h,
#    stdarg.h, tccdefs.h)
rm -rf $TCCROOT && mkdir -p $TCCROOT/include
cp -a $SRC/base/usr/include/. $TCCROOT/include/
for h in alloca.h float.h stdarg.h stdalign.h stdatomic.h stdbool.h stddef.h stdnoreturn.h tccdefs.h tgmath.h varargs.h; do
   cp $TCCLIB/include/$h $TCCROOT/include/ 2>/dev/null || true
done

# 3. the C sources: cmm first, tcc for the rest
cd $B
TCCF="$TCC -B$TCCROOT -I $SRC -D _KERNEL_ -D KERNEL_ARCH=x86_64 -D COMPILER_VERSION=\"tcc-0.9.28\""
CMMF="$CMM --lib-headers -imacros $TOP/toaru-compile/predef.h -I $TOP/toaru-compile/include -I $SRC/base/usr/include -I $SRC -D _KERNEL_ -D KERNEL_ARCH=x86_64"
n_cmm=0; n_tcc=0; n_fail=0
: > $B/assignment.txt
for f in $(find $SRC/kernel -name '*.c' | grep -v aarch64 | sort); do
   r=${f#$SRC/}
   n=$(echo $r | sed 's|/|_|g; s|\.c$||')
   use_cmm=1
   case " ${TCC_ONLY:-} ${TCC_ALL:+.} " in *". "*|*" $r "*) use_cmm=0;; esac
   if [ -n "${CMM_ONLY:-}" ]; then
      case " $CMM_ONLY " in *" $r "*) ;; *) use_cmm=0;; esac
   fi
   if [ $use_cmm = 1 ] && timeout 300 $CMMF -D COMPILER_VERSION=\"cmm\" --pasm $OBJ/$n.asm $f > $OBJ/$n.log 2>&1 && [ -s $OBJ/$n.o ]; then
      n_cmm=$((n_cmm+1)); echo "cmm    $r" >> $B/assignment.txt
   elif [ $HAVE_TCC = 1 ] && rm -f $OBJ/$n.o && $TCCF -c -o $OBJ/$n.o $f > $OBJ/$n-tcc.log 2>&1 && [ -s $OBJ/$n.o ]; then
      n_tcc=$((n_tcc+1))
      echo "tcc    $r$([ $use_cmm = 1 ] && echo ": $(grep -a -m1 -E ' error: |^error: ' $OBJ/$n.log | sed "s|$SRC/||g" | cut -c1-160)")" >> $B/assignment.txt
   else
      n_fail=$((n_fail+1))
      if [ $HAVE_TCC = 1 ]; then echo "FAIL   $r: $(grep -a -m1 -i error $OBJ/$n-tcc.log | head -1 | cut -c1-150)" >> $B/assignment.txt
      else echo "FAIL   $r: $(grep -a -m1 -E ' error: |^error: ' $OBJ/$n.log | sed "s|$SRC/||g" | cut -c1-160) (no cross TinyCC $TCC for it)" >> $B/assignment.txt
      fi
   fi
done
echo "kernel .c: $n_cmm by cmm, $n_tcc by tcc, $n_fail failed"
[ $n_fail = 0 ] || { echo "see $B/assignment.txt"; exit 2; }

# 4. the assembly: irq.S by gas2pasm + pasm, the hand-written parts
python3 $TOP/toaru-compile/gas2pasm.py $SRC/kernel/arch/x86_64/irq.S $OBJ/kernel_irq.asm > /dev/null
for a in kernel-rt ap-bootstrap bootstrap; do
   ext=asm; [ -f $TOP/toaru-compile/$a.pasm ] && ext=pasm
   cp $TOP/toaru-compile/$a.$ext $B/
   (cd $B && $PASM -c $a.$ext > $OBJ/$a.log 2>&1) || { cat $OBJ/$a.log; exit 2; }
   mv $B/$a.o $OBJ/$a.o
done
(cd $OBJ && $PASM -c kernel_irq.asm > kernel_irq.log 2>&1) || { cat $OBJ/kernel_irq.log; exit 2; }

# 5. symbols.o (like util/gensym.krk: global symbols as an address + a name)
nm -g $OBJ/*.o 2>/dev/null | awk '$2 ~ /^[TDB]$/ {print $3}' | sort -u | grep -v -E '^(abs|kernel_symbols_start|kernel_symbols_end|_GLOBAL_OFFSET_TABLE_|start|start_mbi2|stack_top)$' > $B/symbols.list
{
  echo '; symbols.pasm - generated by build-kernel.sh (like util/gensym.krk of ToaruOS)'
  echo '        .x64'
  echo "        public  ks_start 'kernel_symbols_start'"
  echo "        public  ks_end 'kernel_symbols_end'"
  echo 'symbols segment use64 para'
  for s in $(cat $B/symbols.list); do echo "        extrn   $s: qword"; done
  echo 'ks_start:'
  for s in $(cat $B/symbols.list); do echo "        dq      $s"; echo "        db      '$s', 0"; done
  echo 'ks_end:'
  echo 'symbols ends'
  echo '        end'
} > $B/symbols.pasm
(cd $B && $PASM -c symbols.pasm > $OBJ/symbols.log 2>&1) || { cat $OBJ/symbols.log; exit 2; }
mv $B/symbols.o $OBJ/kernel_symbols.o

# 6. link.ld of ToaruOS + .bootstrap64 (the 64 bit part of the entry)
sed 's|\*(\.text)|*(.text)\n\t\t*(.bootstrap64)|' $SRC/kernel/arch/x86_64/link.ld > $B/link.ld
KOBJS=$(ls $OBJ/kernel_*.o 2>/dev/null | grep -v symbols)
LIBTCC=""; [ $n_tcc -gt 0 ] && LIBTCC=$B/libtcc1.a     # (the helpers of the objects of TinyCC)
ld -T $B/link.ld -o $B/misaka-kernel.64 $OBJ/bootstrap.o $OBJ/ap-bootstrap.o $OBJ/kernel-rt.o $KOBJS $OBJ/kernel_symbols.o $LIBTCC > $B/link.log 2>&1 || { cat $B/link.log; exit 2; }

# 7. kernel.mb: the VBE bit in the multiboot header cleared (qemu -kernel refuses
#    "multiboot knows VBE")
python3 -I - $B/misaka-kernel.64 $B/kernel.mb <<'PY'
import struct, sys
data = bytearray(open(sys.argv[1], "rb").read())
idx = data.find(struct.pack("<I", 0x1BADB002))
if idx < 0:
    sys.exit("multiboot1 header not found")
magic, flags, checksum = struct.unpack_from("<III", data, idx)
flags &= ~0x4
struct.pack_into("<III", data, idx, magic, flags, -(magic + flags) & 0xFFFFFFFF)
open(sys.argv[2], "wb").write(data)
print("kernel.mb: %d bytes, VBE bit cleared" % len(data))
PY

# 8. ramdisk.tgz: the initramfs of the ISO for -initrd (the tar root filesystem)
if [ ! -s $B/ramdisk.tgz ] && [ -f $TOP/_import/toaruos-2.3.2.iso ]; then
   if command -v isoinfo > /dev/null 2>&1; then
      isoinfo -R -i $TOP/_import/toaruos-2.3.2.iso -x /ramdisk.igz 2>/dev/null | gzip -dc > $B/ramdisk.tgz
   else
      echo "build-kernel.sh: no isoinfo (package genisoimage) - $B/ramdisk.tgz not extracted" >&2
   fi
fi
echo "build-kernel.sh: $B/kernel.mb (boot: qemu -kernel kernel.mb -initrd ramdisk.tgz -append 'root=/dev/ram0 migrate start=--headless')"
