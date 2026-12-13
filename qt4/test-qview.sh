#!/bin/sh
# test-qview.sh (make -C qview test-qview-qws) - ../qview with the reference build of Qt 4.4.3
# (QWS, everything compiled by g++) on the cmfb backend with the display in memory (cmfb-mem.c):
#   the script tests/qview.script opens a menu, types a text and selects a tab; the program must
#   end without an error. Its output (messages, hashes of the frame buffer) is the reference
#   for the mixed build (APP=qview sh test-mix.sh); pictures in ../_output/qview/qview*.ppm.
# Needs ../qview/qview-qws.bin (make -C qview qview-qws.bin; reference build: sh build-ref.sh).

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
OUT=$TOP/_build/qview/run
FONTS=$TOP/_library/qt4-cmm/lib/fonts
BIN=${QVIEW_BIN:-$TOP/qview/qview-qws.bin}
NAME=${QVIEW_NAME:-qws}
PICT=${QVIEW_PICT:-$TOP/_output/qview}
[ -x $BIN ] || { echo "  !!! missing $BIN (make -C qview qview-qws.bin) - test skipped"; exit 0; }
mkdir -p $OUT $PICT

sed "s|@OUT@/qview|$PICT/qview-$NAME|" tests/qview.script | grep -v '^#' > $OUT/$NAME.script
# (one program at a time: QWS uses a System V semaphore shared by the programs of a user)
LOCK=""; command -v flock > /dev/null && LOCK="flock $TOP/_build/qt4/run.lock"
# (run in ../qview: the program looks for ../input and writes ../_output)
(cd $TOP/qview && CMFB_SCRIPT=$OUT/$NAME.script QT_QWS_FONTDIR=$FONTS $LOCK sh ../qt4/run-app.sh timeout ${QVIEW_TIMEOUT:-120} $BIN) > $OUT/$NAME.out 2>&1
code=$?
hashes=$(grep -c '^hash ' $OUT/$NAME.out)
expected=$(grep -c '^hash' $OUT/$NAME.script)
if [ $code = 0 ] && [ $hashes = $expected ]
then printf "  %-12s OK    (%s; pictures %s)\n" qview-$NAME "$(grep '^hash ' $OUT/$NAME.out | cut -d' ' -f2 | tr '\n' ' ')" "$PICT/qview-$NAME*.ppm"
else printf "  %-12s FAIL  exit code %s, %s of %s pictures (%s)\n" qview-$NAME $code $hashes $expected $OUT/$NAME.out; exit 1
fi
