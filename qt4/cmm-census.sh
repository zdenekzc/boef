#!/bin/sh
# cmm-census.sh - try to compile every .cpp of QtCore and QtGui of the reference build by cmm
#   (cmm-compile.sh); result in ../_output/qt4/cmm-census.txt: one line for a source (OK with
#   the number of functions - text symbols - of g++, of cmm and common to both, or the first
#   error) and the most frequent errors at the end. Takes minutes (runs in parallel).
cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
OUT=$TOP/_build/qt4/cmm-census
RES=$TOP/_output/qt4/cmm-census.txt
mkdir -p $OUT $TOP/_output/qt4
# (the list is kept: a later incremental build of the reference compiles only a part of the sources)
[ -f $OUT/list.txt ] && cp $OUT/list.txt $OUT/list.old || : > $OUT/list.old
cat $REF/make*.log | grep -E '^(g\+\+|gcc) -c ' | grep -oE '[^ ]+\.cpp$' | sort -u |
   grep -E '/src/(corelib|gui)/' | grep -v '/\.\(moc\|rcc\|uic\)/' | sed 's|.*/src/||' | sort -u - $OUT/list.old > $OUT/list.new
mv $OUT/list.new $OUT/list.txt
xargs -P ${JOBS:-8} -I{} sh -c '
   name=$(basename {} .cpp)
   if CMM_TIMEOUT=120 sh cmm-compile.sh {} '$OUT'
   then
      mod=$(echo {} | sed "s|/.*||")
      ref=$(nm '$REF'/src/$mod/.obj/release-static-emb-x86_64/$name.o 2> /dev/null | awk "\$2 == \"T\" { print \$3 }" | sort -u)
      own=$(nm '$OUT'/$name.o | awk "\$2 == \"T\" { print \$3 }" | sort -u)
      both=$(printf "%s\n%s\n" "$ref" "$own" | sort | uniq -d | grep -c .)
      echo "OK    {}  functions of g++ $(echo "$ref" | grep -c .), of cmm $(echo "$own" | grep -c .), common $both"
   else echo "FAIL  {}  $(grep -E "rror|Assert" '$OUT'/$name.log | grep -v findIncl | head -1 | sed "s|/[^ ]*/src/||g" | cut -c1-160)"
   fi' < $OUT/list.txt | sort -k2 > $RES
{
   echo
   echo "$(wc -l < $OUT/list.txt) sources, $(grep -c '^OK' $RES) compiled by cmm"
   awk '/^OK/ { g += $6; c += $9; b += $11 } END { print "in them: functions of g++ " g ", of cmm " c ", common " b }' $RES
   echo "most frequent first errors:"
   grep '^FAIL' $RES | sed 's/^FAIL  [^ ]*  //; s/^[^ ]*:[0-9]*:[0-9]*: //; s/[A-Za-z_0-9:]* \[cmm\]$//; s/ of [A-Za-z_0-9]*:.*//' | cut -c1-70 | sort | uniq -c | sort -rn | head -25
} >> $RES
tail -28 $RES
