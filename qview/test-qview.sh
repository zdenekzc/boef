#!/bin/sh
# test-qview.sh (make test-qview) - IDE without a screen (QT_QPA_PLATFORM=offscreen).
# Only the pasm backend is present: compile and run C--, report a compiler error,
# parse a source in the IDE, and open the main window.

cd "$(dirname "$0")" || exit 2
QT_QPA_PLATFORM=offscreen; export QT_QPA_PLATFORM
QVIEW=${QVIEW:-./qview.bin}   # QVIEW=./qview-cmm.bin: qview with its sources compiled by cmm
OUT=../_build/test/qview
mkdir -p $OUT
ok=0; fail=0
result () { case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac; printf "  %-11s %s\n" "$1" "$2"; }

# C-- => pasm => object => program; compare its output with the expected text.
rm -f ../_output/_output.asm ../_output/_output.o
if timeout 60 $QVIEW --run-nasm ../input/example.c > $OUT/pasm.txt 2> $OUT/pasm.log &&
   test -s ../_output/_output.asm &&
   gcc -no-pie ../_output/_output.o ../cminirt/cminirt.c -I ../cminirt -o $OUT/example -lm &&
   $OUT/example | cmp -s - ../tests/examples/expected/classes.txt
then result pasm OK
else result pasm "FAIL  ($OUT/pasm.txt, $OUT/pasm.log)"
fi

# A compiler error is shown with its position and does not terminate the IDE action.
if timeout 60 $QVIEW --run-nasm ../input/error.c > $OUT/error.txt 2> $OUT/error.log &&
   grep -q 'input/error.c:5:[0-9]*: error:' $OUT/error.txt
then result error OK
else result error "FAIL  ($OUT/error.txt, $OUT/error.log)"
fi

# Parsing and the declaration / AST panels without a code generator.
if timeout 60 $QVIEW --run-cmm ../input/example.c > $OUT/parse.txt 2> $OUT/parse.log
then result parse OK
else result parse "FAIL  ($OUT/parse.txt, $OUT/parse.log)"
fi

# Ordinary startup: the window runs until timeout stops it (124), without a crash.
timeout 5 $QVIEW > $OUT/window.txt 2> $OUT/window.log
rc=$?
if [ $rc -eq 124 ]
then result window OK
else result window "FAIL  navratovy kod $rc ($OUT/window.log)"
fi

echo "qview: $ok OK, $fail FAIL"
[ $fail -eq 0 ]
