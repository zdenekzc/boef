#!/bin/sh
# test-lib-headers.sh (make test-lib-headers) - library headers (cmm.bin -isystem DIR, comp.cc
# lib_parse): tests-lib/include/shapes.h is C++ that plain C-- does not accept; function
# bodies are skipped, the one declaration that cannot be read is skipped and the rest stays.
#   - the summary reports exactly one skipped declaration
#   - every "Class member" of tests-lib/shapes.txt is in the declaration dump
#   - without -isystem (plain -I) the same header is an error
# The Qt 5 headers are tested by test-qt-headers.sh.

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
OUT=../_build/test/lib-headers
mkdir -p $OUT
ok=0; fail=0
result ()   # name, text (OK or FAIL ...)
{
   case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-14s %s\n" "$1" "$2"
}

if CMM_LIB_VERBOSE=1 $CMM -isystem tests-lib/include --dump-decl --dump-out $OUT/shapes.dump tests-lib/shapes.c > $OUT/shapes.log 2>&1
then
   line=$(grep '^library headers:' $OUT/shapes.log)
   case "$line" in
      *"read, 1 skipped") result summary "OK    $line" ;;
      *)                  result summary "FAIL  $line ($OUT/shapes.log)" ;;
   esac
   if grep -q 'shapes.h:33:5: skipped declaration' $OUT/shapes.log
   then result place "OK"
   else result place "FAIL  the skipped declaration is not reported at shapes.h:33:5"
   fi
   while read cls member
   do
      [ -n "$cls" ] || continue
      if awk -v cls="$cls" -v member="$member" '
            {
                  ind = match ($0, /[^ ]/) - 1
                  if ($1 == "CmmClass" && $2 == cls && index ($0, "{ }") == 0) { open = 1; level = ind }
                  else if (open && ind == level && $1 == "}") open = 0
                  else if (open && ind == level + 1 && $2 == member) found = 1
               }
            END { exit found ? 0 : 1 }' $OUT/shapes.dump
      then result "$cls" "OK    $member"
      else result "$cls" "FAIL  missing $cls::$member ($OUT/shapes.dump)"
      fi
   done < tests-lib/shapes.txt
else
   result shapes "FAIL  cmm: $(grep -m1 'error' $OUT/shapes.log | cut -c1-120)"
fi

# the same header as an ordinary C-- header is an error
if $CMM -I tests-lib/include --dump-decl --dump-out $OUT/plain.dump tests-lib/shapes.c > $OUT/plain.log 2>&1
then result plain "FAIL  header accepted without -isystem"
else result plain "OK"
fi

echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
