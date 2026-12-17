#!/bin/sh
# Integracni test KConnect: D-Bus navigace a vytvareni Qt slotu v KDevelopu.

set -eu

TESTS_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
TOP_DIR=$(CDPATH= cd -- "$TESTS_DIR/.." && pwd)
KCONNECT_DIR="$TOP_DIR/kconnect"
FIXTURE_DIR="$KCONNECT_DIR/tests"
JOBS=${JOBS:-4}

if pgrep -x kdevelop >/dev/null 2>&1; then
   printf '%s\n' 'FAIL: pred testem ukoncete bezici instanci KDevelop.' >&2
   exit 1
fi

if command -v qdbus >/dev/null 2>&1; then
   QDBUS=qdbus
elif command -v qdbus6 >/dev/null 2>&1; then
   QDBUS=qdbus6
else
   printf '%s\n' 'FAIL: chybi qdbus nebo qdbus6.' >&2
   exit 1
fi

if ! command -v wmctrl >/dev/null 2>&1; then
   printf '%s\n' 'FAIL: chybi wmctrl pro kontrolu aktivniho dokumentu.' >&2
   exit 1
fi

if "$QDBUS" org.example.receiver /org/example/ReceiverObject >/dev/null 2>&1; then
   printf '%s\n' 'FAIL: sluzba org.example.receiver je jiz registrovana.' >&2
   exit 1
fi

make -C "$KCONNECT_DIR" -j"$JOBS" install

SESSION="kconnect-test-$$"
LOG=$(mktemp /tmp/kconnect.XXXXXX.log)
TMP_DIR=$(mktemp -d /tmp/kconnect-test.XXXXXX)
cp "$FIXTURE_DIR/dialog.h" "$FIXTURE_DIR/dialog.cpp" "$FIXTURE_DIR/example.ui" "$TMP_DIR/"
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
   if test "$status" -ne 0 || test "${KEEP_KCONNECT_LOG:-0}" = 1; then
      printf 'Log: %s\n' "$LOG" >&2
   else
      rm -f "$LOG"
   fi
   rm -rf "$TMP_DIR"
   return "$status"
}
trap cleanup EXIT HUP INT TERM

"$KCONNECT_DIR/start" \
   "$TMP_DIR/dialog.cpp" "$TMP_DIR/dialog.h" "$TMP_DIR/example.ui" \
   --new-session "$SESSION" >"$LOG" 2>&1 &
PID=$!

exit 0

call_slot ()
{
   "$QDBUS" org.example.receiver /org/example/ReceiverObject \
      org.example.ReceiverInterface.navigateToSlot "$1" "$2" "$3" >/dev/null
}

fail ()
{
   printf 'FAIL: %s\n' "$1" >&2
   grep -E 'KCONNECT|Segmentation|Aborted|Cannot|Error|error' "$LOG" >&2 || true
   exit 1
}

ready=0
for unused in $(seq 1 45); do
   if "$QDBUS" org.example.receiver /org/example/ReceiverObject >/dev/null 2>&1; then
      ready=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$ready" -ne 1; then
   fail 'D-Bus receiver se nespustil.'
fi

# Opakovane vyhledani existujici metody zaroven ceka na naparsovani tridy.
found=0
for unused in $(seq 1 60); do
   call_slot firstButton 'clicked()' '' || true
   if wmctrl -l | grep -F "$SESSION" | grep -F "$TMP_DIR/dialog.cpp" >/dev/null 2>&1; then
      found=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$found" -ne 1; then
   fail 'existujici on_firstButton_clicked nebyl nalezen a otevren.'
fi
printf '%s\n' 'OK: existujici slot byl nalezen a otevren v dialog.cpp.'

call_slot upButton 'clicked()' ''
created=0
for unused in $(seq 1 30); do
   if grep -F 'void Dialog::on_upButton_clicked()' "$TMP_DIR/dialog.cpp" >/dev/null 2>&1 &&
      grep -F 'void on_upButton_clicked();' "$TMP_DIR/dialog.h" >/dev/null 2>&1; then
      created=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$created" -ne 1; then
   fail 'on_upButton_clicked nebyl vytvoren v hlavicce a implementaci.'
fi
printf '%s\n' 'OK: novy slot byl vytvoren v hlavicce i implementaci.'

# Druha stejna udalost nesmi pridat dalsi deklaraci ani definici.
call_slot upButton 'clicked()' ''
sleep 1
if test "$(grep -Fc 'on_upButton_clicked' "$TMP_DIR/dialog.cpp")" -ne 1 ||
   test "$(grep -Fc 'on_upButton_clicked' "$TMP_DIR/dialog.h")" -ne 1; then
   fail 'opakovana udalost vytvorila duplicitni on_upButton_clicked.'
fi
printf '%s\n' 'OK: opakovana udalost nevytvorila duplicitni metodu.'

call_slot upButton 'toggled(bool)' checked
parameterized=0
for unused in $(seq 1 30); do
   if grep -F 'void Dialog::on_upButton_toggled(bool checked)' "$TMP_DIR/dialog.cpp" >/dev/null 2>&1 &&
      grep -F 'void on_upButton_toggled(bool checked);' "$TMP_DIR/dialog.h" >/dev/null 2>&1; then
      parameterized=1
      break
   fi
   if ! kill -0 "$PID" 2>/dev/null; then break; fi
   sleep 1
done
if test "$parameterized" -ne 1; then
   fail 'on_upButton_toggled(bool checked) nebyl vytvoren spravne.'
fi
printf '%s\n' 'OK: nazev a typ parametru byly preneseny do nove metody.'
printf '%s\n' 'OK: vsechny KConnect integracni testy prosly.'
