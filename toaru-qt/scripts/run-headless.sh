#!/bin/sh
# run-headless.sh - pack tests/build/hello4-toaru + the cmfb script + QPF fonts into the
# ramdisk, boot ToaruOS headless in QEMU, run the program and save its stdout.
#
#   TOARU_VM=/abc/tiny/scripts/toaru-vm.sh TOARU_MKISO=/abc/tiny/mc-toaru/mkiso.sh \
#   QT_SRC=/abc/qt-headers/_import/qt-embedded-linux-opensource-src-4.4.3 \
#   sh run-toaru.sh [script]        (default: hello4.script, expected: hello4.txt)
#
# SCRIPT=b64 uses tests/hello4shot.script (a screenshot instead of the hash comparison):
# the base64 picture is decoded by b64-to-ppm.py into $OUT/hello4-toaru.ppm.
#
# The shell wrapper has to send a doubled newline: the ToaruOS console drops the last
# byte of a write, and without it the shell does not run the line.
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
VM=${TOARU_VM:-/abc/tiny/scripts/toaru-vm.sh}
MKISO=${TOARU_MKISO:-/abc/tiny/mc-toaru/mkiso.sh}
TOP=$(cd "$(dirname "$MKISO")/.." && pwd)
QT_SRC=${QT_SRC:-/abc/qt-headers/_import/qt-embedded-linux-opensource-src-4.4.3}
OUT=${OUT:-$HERE/tests/out}
SHOT=${SCRIPT:-hello4.script}
[ "$SHOT" = b64 ] && SHOT=hello4shot.script
BIN=${OUT}/hello4-toaru
[ -x "$BIN" ] || BIN=$HERE/tests/build/hello4-toaru
[ -x "$BIN" ] || { echo "missing $BIN (run scripts/build-hello4.sh)"; exit 1; }

PAYLOAD=$(mktemp -d)
trap 'rm -rf "$PAYLOAD"' EXIT
mkdir -p "$PAYLOAD/fonts" "$OUT"
cp "$BIN" "$PAYLOAD/hello4-toaru"
cp "$QT_SRC/lib/fonts/"*.qpf "$PAYLOAD/fonts/"
cp "$HERE/tests/hello4.script" "$PAYLOAD/"
cp "$HERE/tests/hello4shot.script" "$PAYLOAD/"
sed "s|@OUT@|/tmp|" "$HERE/tests/hello4.script" > "$PAYLOAD/hello4.script"
cp "$HERE/tests/hello4shot.script" "$PAYLOAD/hello4shot.script"

cd "$TOP"
MC_BIN=/bin/true SRC_EXTRA="$PAYLOAD" "$MKISO" "$OUT/toaru-qt.iso" > "$OUT/mkiso.log" 2>&1
"$VM" stop > /dev/null 2>&1 || true
INITRD=_build/ramdisk.tgz HEADLESS=1 "$VM" start > "$OUT/vm-start.log" 2>&1
sleep 22
printf 'export QT_QWS_FONTDIR=/extras/fonts\n\n' > _build/work/in; sleep 1
printf 'export CMFB_SCRIPT=/extras/%s\n\n' "$SHOT" > _build/work/in; sleep 1
if [ "$SHOT" = hello4shot.script ]; then
   printf 'export CMFB_SIZE=320x200\n\n' > _build/work/in; sleep 1
fi
printf '/extras/hello4-toaru\n\n' > _build/work/in
sleep 30
"$VM" stop > /dev/null 2>&1 || true
cp _build/work/out.log "$OUT/hello4-toaru.log"

# the program's own lines ("text W", "hash ...", "clicked", "label", "b64 ...")
tr '\r' '\n' < "$OUT/hello4-toaru.log" | sed 's/\x1b\[[0-9;?]*[a-zA-Z]//g' \
   | grep -a -E "^(text |hash |clicked|label )" > "$OUT/hello4-toaru.txt" || true
cat "$OUT/hello4-toaru.txt"

if grep -q '^b64 [0-9]* [0-9]*' "$OUT/hello4-toaru.log"; then
   python3 -I "$HERE/scripts/b64-to-ppm.py" "$OUT/hello4-toaru.log" "$OUT/hello4-toaru.ppm"
fi
if [ "$SHOT" = hello4.script ]; then
   if cmp -s "$OUT/hello4-toaru.txt" "$HERE/tests/hello4.txt"; then
      echo "hello4: OK (identical with the reference)"
   else
      echo "hello4: output differs from tests/hello4.txt (see $OUT/hello4-toaru.txt)"
   fi
fi
