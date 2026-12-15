#!/bin/sh
# Integracni test C-- / Clang routing v samostatne KDevelop session.

set -eu

TESTS_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
TOP_DIR=$(CDPATH= cd -- "$TESTS_DIR/.." && pwd)
PROJECT_DIR="$TOP_DIR/klanguage/__project"
if pgrep -x kdevelop >/dev/null 2>&1; then
   printf '%s\n' 'FAIL: pred GUI testem ukoncete bezici instanci KDevelop.' >&2
   exit 1
fi

SESSION="cmm-routing-test-$$"
LOG=$(mktemp /tmp/cmm-routing.XXXXXX.log)
TMP_DIR=$(mktemp -d /tmp/cmm-routing-project.XXXXXX)
TEST_PROJECT="$TMP_DIR/project"
cp -R "$PROJECT_DIR" "$TEST_PROJECT"
PID=

cleanup ()
{
   trap - EXIT HUP INT TERM
   if test -n "$PID" && kill -0 "$PID" 2>/dev/null; then
      kill -TERM "$PID" 2>/dev/null || true
      wait "$PID" 2>/dev/null || true
   fi
   kdevelop --remove-session "$SESSION" >/dev/null 2>&1 || true
   if test "${KEEP_ROUTING_LOG:-0}" = 1; then
      printf 'Log: %s\n' "$LOG"
   else
      rm -f "$LOG"
   fi
   rm -rf "$TMP_DIR"
}
trap cleanup EXIT HUP INT TERM

CMM_DEBUG_ROUTING=1 QT_LOGGING_RULES='*.debug=true' \
   KLANGUAGE_PROJECT_DIR="$TEST_PROJECT" \
   "$TESTS_DIR/run-klanguage.sh" \
   "$TEST_PROJECT/cmm-rules/selected.cc" "$TEST_PROJECT/cpp-rules/plain.cc" \
   --new-session "$SESSION" >"$LOG" 2>&1 &
PID=$!

ready=0
for unused in $(seq 1 60); do
   if grep -F 'CMM .cc language order: Cmm, clang' "$LOG" >/dev/null 2>&1 &&
      grep -F 'CMM CONFIG cmm-rules/selected.cc patterns=cmm-rules/ result=1' "$LOG" >/dev/null 2>&1 &&
      grep -F 'CMM CONFIG cpp-rules/plain.cc patterns=cmm-rules/ result=0' "$LOG" >/dev/null 2>&1 &&
      grep -E 'CMM PARSE file://.*/cmm-rules/selected\.cc$' "$LOG" >/dev/null 2>&1 &&
      grep -E 'CMM SKIP file://.*/cpp-rules/plain\.cc$' "$LOG" >/dev/null 2>&1; then
      ready=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then
      break
   fi
   sleep 1
done

if test "$ready" != 1; then
   printf '%s\n' 'FAIL: KDevelop routing nesplnil ocekavane podminky.' >&2
   grep -E 'CMM |Invocation:|Segmentation|Aborted|error|Error' "$LOG" >&2 || true
   exit 1
fi

printf '%s\n' 'OK: .cc s projektovou maskou zpracoval C--, ostatni .cc zustaly na Clangu.'
