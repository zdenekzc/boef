#!/bin/sh
# test-basic-qt.sh - c2cpp examples interpreted as C-- with Qt metaobjects.
# Generates application/button/component/window (.t => .cpp/.py), drives their
# signals to completion, and checks the same interactions through c2py/PyQt.

set -u
cd "$(dirname "$0")" || exit 2
ROOT=$(cd .. && pwd)
. ./qt-env.sh
. ./basic-qt-env.sh
[ "${qt_env_ok:-0}" = 1 ] || exit 1

GRM_ROOT=${GRM_ROOT:-/abc/grm}
CMM_RUN=$GRM_ROOT/cmm/cmm_run.py   # (the directory was cmm-example for a time)
[ -f "$CMM_RUN" ] || CMM_RUN=$GRM_ROOT/cmm-example/cmm_run.py
OUT=$ROOT/_build/test/basic-qt
GEN=$OUT/generated
DRIVERS=$OUT/drivers
mkdir -p "$GEN/tests/t-examples" "$DRIVERS"

ok=0
fail=0
result () { case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac; printf "  %-18s %s\n" "$1" "$2"; }

for name in application button component window
do
   if (cd "$ROOT" && python3 "$CMM_RUN" -o "$GEN" "tests/t-examples/$name.t") > "$OUT/$name-generate.log" 2>&1
   then result "$name-c2cpp" OK
   else result "$name-c2cpp" "FAIL ($OUT/$name-generate.log)"; exit 1
   fi
done
cp "$ROOT/grm/precompiled.h" "$GEN/tests/t-examples/precompiled.h"
cp "$ROOT/grm/precompiled.h" "$DRIVERS/precompiled.h"
GEN_SRC=$GEN/tests/t-examples

make_driver ()
{
   python3 -I - "$1" "$GEN_SRC/$1_output.cpp" "$DRIVERS/$1.cpp" <<'PY'
import sys
name, source, target = sys.argv[1:]
text = open(source).read()
old = "   appl->exec ();"
new = {
"application": """   printf (\"application startup: OK\\n\");
   appl->quit ();
   return 0;""",
"button": """   window->button->click ();
   bool changed = window->button->text () == \"Click\";
   printf (\"button signal changed text: %d\\n\", changed);
   appl->quit ();
   return changed ? 0 : 3;""",
"component": """   window->button->click ();
   window->check_box->setChecked (false);
   bool button_ok = window->button->text () == \"Click\";
   bool toggle_ok = window->check_box->text () == \"Off\";
   printf (\"component signals: button %d toggled %d\\n\", button_ok, toggle_ok);
   appl->quit ();
   return button_ok && toggle_ok ? 0 : 3;""",
"window": """   win->dialog_button->click ();
   printf (\"window dialog signal: OK\\n\");
   appl->quit ();
   return 0;""",
}[name]
if text.count(old) != 1:
    raise SystemExit("expected main event loop not found in " + source)
open(target, "w").write(text.replace(old, new))
PY
}

for name in application button component window
do
   make_driver "$name" || exit 1
   if QT_QPA_PLATFORM=offscreen timeout 90 sh ./run-t-basic.sh "$DRIVERS/$name.cpp" > "$OUT/$name.out" 2> "$OUT/$name.log"
   then result "$name-basic" "OK  $(cat "$OUT/$name.out")"
   else result "$name-basic" "FAIL ($OUT/$name.out, $OUT/$name.log)"
   fi
done

if python3 -I -m py_compile "$GEN_SRC/application_output.py" "$GEN_SRC/button_output.py" \
                             "$GEN_SRC/component_output.py" "$GEN_SRC/window_output.py" > "$OUT/pycompile.log" 2>&1 &&
   python3 -I ./test-basic-qt-py.py "$GEN_SRC" > "$OUT/pyqt.out" 2> "$OUT/pyqt.log"
then result c2py-pyqt "OK  $(tr '\n' ' ' < "$OUT/pyqt.out")"
else result c2py-pyqt "FAIL ($OUT/pyqt.out, $OUT/pyqt.log)"
fi

echo "  $ok OK, $fail FAIL"
[ "$fail" = 0 ]
