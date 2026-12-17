#!/bin/sh
# Integracni test kpascal: parser, KDevelop plugin, DUChain a diagnostika.

set -eu

TESTS_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
TOP_DIR=$(CDPATH= cd -- "$TESTS_DIR/.." && pwd)
KPASCAL_DIR="$TOP_DIR/kpascal"
JOBS=${JOBS:-4}

if pgrep -x kdevelop >/dev/null 2>&1; then
   printf '%s\n' 'FAIL: pred testem ukoncete bezici instanci KDevelop.' >&2
   exit 1
fi

make -C "$KPASCAL_DIR" test-parser
make -C "$KPASCAL_DIR" -j"$JOBS" install

SESSION="kpascal-test-$$"
LOG=$(mktemp /tmp/kpascal.XXXXXX.log)
PID=

cleanup ()
{
   status=$?
   trap - EXIT HUP INT TERM
   if test -n "$PID" && kill -0 "$PID" 2>/dev/null; then
      kill -TERM "$PID" 2>/dev/null || true
      wait "$PID" 2>/dev/null || true
   fi
   kdevelop --remove-session "$SESSION" >/dev/null 2>&1 || true
   if test "$status" -ne 0 || test "${KEEP_KPASCAL_LOG:-0}" = 1; then
      printf 'Log: %s\n' "$LOG" >&2
   else
      rm -f "$LOG"
   fi
   return "$status"
}
trap cleanup EXIT HUP INT TERM

KPASCAL_DEBUG=1 QT_QPA_PLATFORM=offscreen QT_LOGGING_RULES='*.debug=false' \
   "$KPASCAL_DIR/start" \
   "$KPASCAL_DIR/tests/program.pas" \
   "$KPASCAL_DIR/tests/unit.pas" \
   "$KPASCAL_DIR/tests/library.pas" \
   "$KPASCAL_DIR/tests/invalid.pas" \
   --new-session "$SESSION" >"$LOG" 2>&1 &
PID=$!

expect ()
{
   if ! grep -F "$1" "$LOG" >/dev/null 2>&1; then
      printf 'FAIL: chybi ocekavany vystup: %s\n' "$1" >&2
      grep -E 'KPascal|error:|Segmentation|Aborted|assert' "$LOG" >&2 || true
      exit 1
   fi
}

ready=0
for unused in $(seq 1 90); do
   if grep -F 'KPascal declaration MiniDemo::TColor::Red' "$LOG" >/dev/null 2>&1 &&
      grep -F 'KPascal declaration MathOps::TMode::ModeA' "$LOG" >/dev/null 2>&1 &&
      grep -F 'KPascal declaration MiniLibrary::ExportedValue' "$LOG" >/dev/null 2>&1 &&
      grep -F 'invalid.pas:7:8: error: Unexpected token' "$LOG" >/dev/null 2>&1; then
      ready=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$ready" -ne 1; then
   printf '%s\n' 'FAIL: KDevelop nevytvoril vsechny deklarace a diagnostiku.' >&2
   grep -E 'KPascal|error:|Segmentation|Aborted|assert' "$LOG" >&2 || true
   exit 1
fi

expect 'KPascal declaration MiniDemo'
expect 'KPascal declaration MiniDemo::Answer'
expect 'KPascal declaration MiniDemo::TColor::Green'
expect 'KPascal declaration MiniDemo::TColor::Blue'
expect 'KPascal declaration MiniDemo::TCounter::FValue'
expect 'KPascal declaration MiniDemo::TCounter::SetValue::AValue'
expect 'KPascal declaration MiniDemo::Add::ResultValue'
expect 'KPascal declaration MathOps::Add'
expect 'KPascal declaration MiniLibrary::ExportedValue'

printf '%s\n' 'OK: program, unit a library vytvorily DUChain moduly.'
printf '%s\n' 'OK: konstanty, typy, vycet, trida, promenne, funkce a parametry.'
printf '%s\n' 'OK: nevalidni Pascal zobrazil ocekavanou syntaktickou diagnostiku.'

# Samostatna session pro graf: pri rychlem otevirani vice dokumentu by se
# aktivni dokument zmenil pred dokoncenim prvniho ParseJob.
kill -TERM "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
PID=
kdevelop --remove-session "$SESSION" >/dev/null 2>&1 || true
SESSION="${SESSION}-graph"
: >"$LOG"

KPASCAL_DEBUG=1 QT_QPA_PLATFORM=offscreen QT_LOGGING_RULES='*.debug=false' \
   "$KPASCAL_DIR/start" "$KPASCAL_DIR/tests/program.pas" \
   --new-session "$SESSION" >>"$LOG" 2>&1 &
PID=$!

graph_ready=0
for unused in $(seq 1 60); do
   if grep -F 'KPascal graph class TCounter' "$LOG" >/dev/null 2>&1 &&
      grep -F 'KPascal graph class TDerivedCounter' "$LOG" >/dev/null 2>&1 &&
      grep -F 'KPascal graph member +GetDouble() : int' "$LOG" >/dev/null 2>&1; then
      graph_ready=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$graph_ready" -ne 1; then
   printf '%s\n' 'FAIL: graf neobsahuje obe tridy a metodu GetDouble.' >&2
   grep -E 'KPascal graph|error:|Segmentation|Aborted|assert' "$LOG" >&2 || true
   exit 1
fi
printf '%s\n' 'OK: graf zobrazuje TCounter, TDerivedCounter a jejich metody.'
printf '%s\n' 'OK: vsechny kpascal integracni testy prosly.'
