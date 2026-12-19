#!/bin/sh
# check.sh - a step of the work on cmm: the quick tests of cmm, the kernel of ToaruOS built
# again and booted in QEMU without a window (tests/build-toaru-cmm.sh with CHECK=1), then
# booted with the graphical session (check-gfx.sh).
#   sh toaru-compile/check.sh          prints the counts and CHECK: O.K. / FAIL
cd "$(dirname "$0")/.." || exit 2
make -C cmm quick 2>&1 | grep -E "OK, |FAIL" | tr '\n' ' '
echo
START=headless TOARU_GUI=0 CHECK=1 sh tests/build-toaru-cmm.sh 2>&1 | grep -E "kernel \.c:|CHECK|error|missing"
bash toaru-compile/check-gfx.sh
grep "^tcc" _build/toaru-kernel/assignment.txt | cut -c1-170
