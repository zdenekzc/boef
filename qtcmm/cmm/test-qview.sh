#!/bin/sh
# test-qview.sh (make test-qview) - the Qt application in ../qview (C++ with Qt 5 Widgets):
#   1. gcc: every source is checked by g++ -fsyntax-only with the real Qt headers
#   2. cmm: every source is read by cmm.bin with our import of the Qt headers (-isystem,
#      comp.cc lib_parse) in the tolerant mode --uses: a declaration or statement that cannot
#      be read is skipped, the declarations of the Qt headers used by the source are written
# Results for the user in ../_output/qview:
#      summary.txt        table of the sources (gcc, cmm, numbers)
#      uses.txt           declarations of the Qt headers used by the whole application
#                         (name, kind, number of uses, header:line, sources)
#      unknown.txt        names for which cmm found no declaration
#      skipped.txt        declarations and statements of the sources that cmm skipped
#      X.uses.txt, X.log  the same for one source, messages of cmm
# The test fails when cmm cannot read a source to the end, or skips more than MAX_SKIPPED
# declarations and statements of the sources; a source rejected by g++ is only reported.
# Needs ../qview and the Qt 5 development files (pkg-config); otherwise the test is skipped.

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
case $CMM in /*) ;; *) CMM=$(pwd)/$CMM ;; esac
MAX_SKIPPED=${MAX_SKIPPED:-30}
MODULES="Qt5Core Qt5Gui Qt5Widgets Qt5DBus Qt5UiTools x11"
DEFINES="USE_QT5 USE_CMM USE_DBUS USE_XLIB USE_AREA USE_FILES USE_GREP USE_QT_IMPORT"
SOURCES="${*:-view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import qt-import area files grep ui-dbus}"

if [ ! -d ../qview ]
then
   echo "  !!! directory ../qview not found - test skipped"
   exit 0
fi
for m in $MODULES
do
   if ! pkg-config --exists $m 2> /dev/null
   then
      echo "  !!! development files of $m not found (pkg-config) - test skipped"
      echo "  !!! install: dnf install qt5-qtbase-devel qt5-qttools-static libX11-devel"
      exit 0
   fi
done
[ -f cmm_parser.hpp ] || { echo "  !!! missing cmm_parser.hpp (make -C cmm parser)"; exit 2; }

mkdir -p ../_output/qview
OUT=$(cd ../_output/qview && pwd)
rm -f $OUT/*.txt $OUT/*.log

GCC_FLAGS="-w -fPIC -I . -I ../utils -I ../gram -I ../cmm $(pkg-config --cflags $MODULES)"
CMM_FLAGS="-I . -I ../utils -I ../gram -I ../cmm"
for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g')
do CMM_FLAGS="-isystem $d $CMM_FLAGS"
done
for d in $DEFINES
do
   GCC_FLAGS="$GCC_FLAGS -D$d"
   CMM_FLAGS="$CMM_FLAGS -D $d"
done

cd ../qview || exit 2
fail=0; total_skipped=0
printf "%-13s %-5s %-5s %9s %8s %6s %8s  %s\n" source gcc cmm read skipped uses unknown note > $OUT/summary.txt
for f in $SOURCES
do
   note=""
   # 1. gcc
   if g++ -fsyntax-only $GCC_FLAGS $f.cc > $OUT/$f.gcc.log 2>&1
   then gcc=OK; rm -f $OUT/$f.gcc.log
   else gcc=FAIL; note="gcc: $(grep -m1 'error' $OUT/$f.gcc.log | cut -c1-70)"
   fi
   # 2. cmm with the imported Qt headers
   if $CMM $CMM_FLAGS --uses $OUT/$f.uses.txt $f.cc > $OUT/$f.log 2>&1 && grep -q '^sources:' $OUT/$f.log
   then
      cmm=OK
      line=$(grep '^sources:' $OUT/$f.log)
      set -- $(echo "$line" | sed 's/[^0-9 ]//g')
      nread=$1; nskipped=$2; nuses=$3; nunknown=$4
      total_skipped=$((total_skipped + nskipped))
      grep ': skipped \(declaration\|statement\): ' $OUT/$f.log | grep -v '^/' >> $OUT/skipped.txt
   else
      cmm=FAIL; nread=-; nskipped=-; nuses=-; nunknown=-
      note="cmm: $(grep -m1 ' error: \|Signal\|abort' $OUT/$f.log | cut -c1-70)"
      fail=$((fail + 1))
   fi
   printf "%-13s %-5s %-5s %9s %8s %6s %8s  %s\n" $f $gcc $cmm $nread $nskipped $nuses $nunknown "$note" >> $OUT/summary.txt
done
touch $OUT/skipped.txt

# declarations used by the whole application: counts added, list of the sources
for f in $SOURCES
do
   [ -f $OUT/$f.uses.txt ] || continue
   awk -F '\t' -v src=$f '/^# names/ { exit } /^#/ { next } { print $0 "\t" src }' $OUT/$f.uses.txt
done | awk -F '\t' '
   { key = $1 "\t" $2 "\t" $4; count [key] += $3; srcs [key] = srcs [key] (srcs [key] == "" ? "" : " ") $5 }
   END { for (k in count) { split (k, p, "\t"); print p [1] "\t" p [2] "\t" count [k] "\t" p [3] "\t" srcs [k] } }' |
   sort > $OUT/uses.body
{ echo "# declarations of the Qt headers used by qview: name, kind, number of uses, header:line, sources"
  cat $OUT/uses.body; } > $OUT/uses.txt
for f in $SOURCES
do
   [ -f $OUT/$f.uses.txt ] || continue
   awk -F '\t' -v src=$f 'found && ! /^#/ { print $0 "\t" src } /^# names/ { found = 1 }' $OUT/$f.uses.txt
done | awk -F '\t' '
   { count [$1] += $2; if (place [$1] == "") place [$1] = $3; srcs [$1] = srcs [$1] (srcs [$1] == "" ? "" : " ") $4 }
   END { for (k in count) print k "\t" count [k] "\t" place [k] "\t" srcs [k] }' | sort > $OUT/unknown.body
{ echo "# names without a declaration: name, number of uses, first place, sources"
  cat $OUT/unknown.body; } > $OUT/unknown.txt
nuses=$(grep -c '' $OUT/uses.body); nunknown=$(grep -c '' $OUT/unknown.body)
nclasses=$(awk -F '\t' '$2 == "class"' $OUT/uses.body | grep -c '')
rm -f $OUT/uses.body $OUT/unknown.body

{ echo
  echo "whole application: $nuses declarations of the Qt headers used ($nclasses classes), $nunknown names without a declaration,"
  echo "$total_skipped declarations and statements of the sources skipped by cmm (limit $MAX_SKIPPED)"; } >> $OUT/summary.txt
sed 's/^/  /' $OUT/summary.txt
echo "  results: $OUT"
[ $total_skipped -le $MAX_SKIPPED ] || fail=$((fail + 1))
[ $fail = 0 ]
