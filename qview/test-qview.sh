#!/bin/sh
# test-qview.sh (make test-qview) - IDE without a screen (QT_QPA_PLATFORM=offscreen).
# Compile and run C-- with pasm, interpret it with basic, generate and run Qt Python,
# report a compiler error, parse a source in the IDE, and open the main window.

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

# BASIC interprets the program tree directly and returns the result of main.
if timeout 60 $QVIEW --run-basic ../input/dama.c > $OUT/basic.txt 2> $OUT/basic.log &&
   grep -q '^basic: main returned 0' $OUT/basic.txt
then result basic OK
else result basic "FAIL  ($OUT/basic.txt, $OUT/basic.log)"
fi

# Basic with Qt in the process of the IDE: a window made by the program, no #include of Qt
# (needs ../_build/qt5/libcm-qt-factory.so: make -C ../cmm qt-factory)
if [ -f ../_build/qt5/libcm-qt-factory.so ]
then
   if timeout 60 $QVIEW --run-basic ../input/qt-window.cc > $OUT/basic-qt.txt 2> $OUT/basic-qt.log &&
      grep -q '^6$' $OUT/basic-qt.txt && grep -q '^basic: main returned 3' $OUT/basic-qt.txt
   then result basic-qt OK
   else result basic-qt "FAIL  ($OUT/basic-qt.txt, $OUT/basic-qt.log)"
   fi
   # a program with its own QApplication in the process of the IDE: the application object and
   # exec () are masked by the factory, exec () lasts until the window of the program closes
   if timeout 60 $QVIEW --run-basic ../input/qt-app.cc > $OUT/basic-app.txt 2> $OUT/basic-app.log &&
      grep -q '^exec 0$' $OUT/basic-app.txt && grep -q '^basic: main returned 5' $OUT/basic-app.txt
   then result basic-app OK
   else result basic-app "FAIL  ($OUT/basic-app.txt, $OUT/basic-app.log)"
   fi
   # Basic in a process of its own (cmm.bin --basic): a program with its own QApplication
   if timeout 90 $QVIEW --run-basic-process ../cmm/tests-foreign/qt-auto.cc > $OUT/basic-proc.txt 2> $OUT/basic-proc.log &&
      grep -q '^Run$' $OUT/basic-proc.txt && grep -q '^basic (process): exit code 0' $OUT/basic-proc.txt
   then result basic-proc OK
   else result basic-proc "FAIL  ($OUT/basic-proc.txt, $OUT/basic-proc.log)"
   fi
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

# Qt owner blocks => Python: check the generated syntax, then run signal handlers.
rm -f ../_output/_output.py
if timeout 60 $QVIEW --run-py ../input/component.t > $OUT/qtpy.txt 2> $OUT/qtpy.log &&
   [ "$(grep -c '\.connect (self\.method' ../_output/_output.py)" = 3 ] &&
   python3 -I -m py_compile ../_output/_output.py 2>> $OUT/qtpy.log
then result qt-py OK
else result qt-py "FAIL  ($OUT/qtpy.txt, $OUT/qtpy.log)"
fi

rm -f ../_output/_output.py
if timeout 60 $QVIEW --run-py ../input/converter.t > $OUT/convpy.txt 2> $OUT/convpy.log &&
   timeout 10 python3 -I ../_output/_output.py test > $OUT/convpy.out 2>> $OUT/convpy.log &&
   cmp -s $OUT/convpy.out ../input/converter.txt
then result conv-py OK
else result conv-py "FAIL  ($OUT/convpy.out, $OUT/convpy.log)"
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
