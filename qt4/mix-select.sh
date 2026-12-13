#!/bin/sh
# mix-select.sh - choose the sources of Qt for the mixed build (cmm-mix.txt):
#   every source that cmm compiles (cmm-census.sh, at least one function) is tried alone in
#   test-mix.sh - the program must link and run with the same output. The sources that pass
#   are written to cmm-mix.txt, the others with the reason to ../_output/qt4/mix-select.txt
#   (undefined symbol: a call cmm resolved to a function that does not exist; wrong run: wrong code).
# APP=qview sh mix-select.sh: the second pass with ../qview as the test program (it uses much more
#   of Qt than hello4): the sources of cmm-mix.txt are tried alone in qview; those that fail are
#   removed from cmm-mix.txt and listed in ../_output/qt4/mix-select-qview.txt - each of them is
#   wrong code that hello4 does not reach.
# Needs sh build-ref.sh, sh build-weak.sh; runs cmm-census.sh first. Takes minutes.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
OUT=$TOP/_build/qt4/select
RES=$TOP/_output/qt4/mix-select.txt
JOBS=${JOBS:-6}
APP=${APP:-hello4}; export APP
if [ $APP = qview ]
then
   OUT=$TOP/_build/qt4/select-qview
   RES=$TOP/_output/qt4/mix-select-qview.txt
   rm -rf $OUT; mkdir -p $OUT
   grep -v '^#' cmm-mix.txt > $OUT/candidates.txt
   # (the reference run with the fallback objects only, before the parallel runs)
   : > $OUT/none.txt
   MIX=$OUT/none.txt MIX_OUT=$OUT/none sh test-mix.sh > /dev/null || { echo "  !!! qview does not run with the fallback objects"; exit 1; }
   rm -rf $OUT/none $OUT/none.txt
else
[ -n "$NO_CENSUS" ] || sh cmm-census.sh > /dev/null
rm -rf $OUT; mkdir -p $OUT
grep '^OK' $TOP/_output/qt4/cmm-census.txt | awk '$9 > 0 { print $2 }' > $OUT/candidates.txt
fi
xargs -P $JOBS -I{} sh -c '
   name=$(basename {} .cpp)
   mkdir -p '$OUT'/$name
   echo {} > '$OUT'/$name/list.txt
   if MIX='$OUT'/$name/list.txt MIX_OUT='$OUT'/$name sh test-mix.sh > '$OUT'/$name/result.txt 2>&1
   then echo "OK    {}"
   else echo "FAIL  {}  $(grep -m1 "undefined reference\|multiple definition" '$OUT'/$name/link.log | sed "s/.*: //" | cut -c1-110)$(grep -q "exit code" '$OUT'/$name/result.txt && echo "wrong run")"
   fi' < $OUT/candidates.txt | sort -k2 > $RES.part
# (the result appears when it is complete - an empty file while the script runs looked like a failure)
mv $RES.part $RES
{
   echo "# Sources of Qt 4.4.3 whose objects of cmm are linked into the mixed build (test-mix.sh);"
   echo "# the other functions of these sources and all other sources come from g++ (build-weak.sh)."
   echo "# Written by mix-select.sh: each source was tried alone, the program ran with the same output"
   echo "# (hello4, then APP=qview: the sources that run in hello4 tried in qview)."
   grep '^OK' $RES | awk '{ print $2 }'
} > cmm-mix.txt
echo "  $(grep -c '^OK' $RES) of $(wc -l < $OUT/candidates.txt) compiled sources pass alone (list in cmm-mix.txt, the others in $RES)"
grep '^FAIL' $RES | cut -c1-150
