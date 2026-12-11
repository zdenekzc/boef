#!/bin/sh
# test-qt-vtable.sh (make test-qt-vtable) - virtual tables of the Qt classes computed by cmm from
# the headers (cpp-lib.cc; CMM_LIB_VTABLES=1 cmm.bin --lib-classes, lines V) against the tables
# of g++ (g++ -fdump-lang-class): the primary table of every polymorphic class of <QtWidgets>
# must have the same number of slots and the same method in every slot (a pure virtual method
# and the destructor of an abstract class have no name in the dump of g++); the group of tables
# of a class (primary and secondary tables) must have the symbol and the size of g++.
# Results in ../_build/test/qt-vtable.  Needs awk only.

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
. ./qt-env.sh
[ $qt_env_ok = 1 ] || exit 0
mkdir -p ../_build/test/qt-vtable
OUT=$(cd ../_build/test/qt-vtable && pwd)

echo '#include <QtWidgets>' > $OUT/widgets.cc
if ! CMM_LIB_VTABLES=1 $CMM $QT_ISYSTEM --lib-classes $OUT/classes.txt $OUT/widgets.cc > $OUT/widgets.log 2>&1
then echo "  vtables      FAIL  cmm: $(grep -m1 'error: \|Signal' $OUT/widgets.log | cut -c1-110)"; exit 1
fi
if ! g++ -std=gnu++17 -fPIC -w -fsyntax-only -fdump-lang-class=$OUT/gcc.class $(pkg-config --cflags Qt5Widgets) $OUT/widgets.cc 2> $OUT/gcc.err
then echo "  vtables      FAIL  g++: $(grep -m1 'error' $OUT/gcc.err | cut -c1-110)"; exit 1
fi

# reference: class <tab> index <tab> method (last component of the name; ? = no name)
awk '
   /^Vtable for / { name = substr ($0, 12); getline; k = 0; inside = 1; next }
   inside && NF == 0 { inside = 0; next }
   inside {
      text = $0; sub (/^[0-9]+ +/, "", text); sub (/\(int \(\*\)\(\.\.\.\)\)/, "", text)
      if (k >= 2) {
         if (text ~ /^-?[0-9]+$/) {
            # offset to top of the next table of the group, or the destructor of an abstract class
            getline nxt
            if (nxt ~ /\(& _ZTI/) { inside = 0; next }
            print name "\t" (k - 2) "\t?"
            k ++
            text = nxt; sub (/^[0-9]+ +/, "", text); sub (/\(int \(\*\)\(\.\.\.\)\)/, "", text)
            if (text == "") { inside = 0; next }
         }
         m = text
         if (m ~ /^__cxa_/ || m ~ /^-?[0-9]+$/) m = "?"
         else { n = split (m, p, "::"); m = p [n]; if (m ~ /^~/) m = "~"; if (m ~ /^operator/) m = "operator" }
         print name "\t" (k - 2) "\t" m
      }
      k ++
   }' $OUT/gcc.class > $OUT/reference.txt

awk -F '\t' '$1 == "V" && $3 != "?" {
      n = split ($4, p, "::"); m = p [n]; if (m ~ /^~/) m = "~"; if (m == "") m = "operator"
      print $2 "\t" $3 "\t" m }' $OUT/classes.txt > $OUT/computed.txt
unknown=$(awk -F '\t' '$1 == "V" && $3 == "?"' $OUT/classes.txt | grep -c '')

rm -f $OUT/different.txt
set -- $(awk -F '\t' -v diff=$OUT/different.txt '
   NR == FNR { ref [$1, $2] = $3; if ($2 + 1 > rn [$1]) rn [$1] = $2 + 1; next }
   { mine [$1, $2] = $3; if ($2 + 1 > mn [$1]) mn [$1] = $2 + 1 }
   END {
      for (c in mn) {
         if (! (c in rn)) continue
         bad = ""
         if (mn [c] != rn [c]) bad = "slots " mn [c] ", g++ " rn [c]
         else for (k = 0; k < mn [c]; k ++)
            if (ref [c, k] != "?" && ref [c, k] != mine [c, k]) { bad = "slot " k ": " mine [c, k] ", g++ " ref [c, k]; break }
         if (bad == "") equal ++; else { different ++; print c "\t" bad > diff }
      }
      print equal + 0, different + 0 }' $OUT/reference.txt $OUT/computed.txt)
text="$1 virtual tables equal to g++, $2 different, $unknown not known"
fail=0
if [ $2 = 0 ] && [ $1 -gt 0 ]
then echo "  vtables      OK    $text"
else echo "  vtables      FAIL  $text ($OUT/different.txt)"; fail=$((fail+1))
fi

# groups of tables (lines G: class, symbol _ZTV..., number of entries) against "SYMBOL: N entries"
set -- $(awk -F '\t' '
   NR == FNR { if ($0 ~ /: [0-9]+ entries$/) { split ($0, a, ": "); n = split (a [1], b, "::"); ref [b [n]] = a [2] + 0 } next }
   $1 == "G" { total ++; if (ref [$3] == $4) equal ++ }
   END { print total + 0, equal + 0 }' $OUT/gcc.class $OUT/classes.txt)
if [ $1 -gt 0 ] && [ $1 = $2 ]
then echo "  groups       OK    $2 groups of tables with the symbol and size of g++"
else echo "  groups       FAIL  $2 of $1 groups equal to g++"; fail=$((fail+1))
fi
echo "  $((2 - fail)) OK, $fail FAIL"
[ $fail = 0 ]
