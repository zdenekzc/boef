#!/bin/sh
# test-cmm.sh - sources of Qt 4.4.3 compiled by cmm (list in cmm-sources.txt):
#   - every source is compiled by cmm-compile.sh; the defined functions (text symbols) of the
#     object are compared with the object of g++ from the reference build
#   - tests/tsize.cpp, tctor.cpp and tlist.cpp (compiled by g++) are linked with the objects of cmm
#     placed before libQtGui.a and libQtCore.a, so they replace the objects of g++; the output
#     is compared with tests/tsize.txt ... (the output of the build where
#     everything is from g++)
# Inline functions of the headers that cmm calls by their symbols come from an object made
# by g++ -fkeep-inline-functions (qt4-inline2.o).
# Template instances used by the sources come from the fallback objects (sh build-weak.sh).
# Needs the reference build (sh build-ref.sh).

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
OUT=$TOP/_build/qt4/cmm
WEAK=$TOP/_build/qt4/weak
[ -f $REF/lib/libQtCore.a ] || { echo "  !!! missing $REF/lib/libQtCore.a (sh qt4/build-ref.sh) - test skipped"; exit 0; }
mkdir -p $OUT

INC="-I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui"
CXX="g++ -std=gnu++98 -fpermissive -w -O1 -DQT_NO_QWS_MULTIPROCESS"
ok=0; fail=0
objs=""

for src in $(grep -v '^#' cmm-sources.txt)
do
   name=$(basename $src .cpp)
   mod=${src%%/*}
   if ! sh cmm-compile.sh $src $OUT
   then
      printf "  %-12s FAIL  %s\n" $name "$(grep -v 'findIncl\|^   \|library headers' $OUT/$name.log | head -1 | cut -c1-100)"
      fail=$((fail+1)); continue
   fi
   # functions defined by g++ (without inline functions of headers: weak symbols) and by cmm
   nm $REF/src/$mod/.obj/release-static-emb-x86_64/$name.o | awk '$2 == "T" { print $3 }' | sort > $OUT/$name.ref.sym
   nm $OUT/$name.o | awk '$2 == "T" { print $3 }' | sort > $OUT/$name.cmm.sym
   if cmp -s $OUT/$name.ref.sym $OUT/$name.cmm.sym
   then printf "  %-12s OK    %s functions, the same symbols as g++\n" $name $(wc -l < $OUT/$name.cmm.sym); ok=$((ok+1))
   else printf "  %-12s FAIL  symbols differ (diff %s %s)\n" $name $OUT/$name.ref.sym $OUT/$name.cmm.sym; fail=$((fail+1))
   fi
   objs="$objs $OUT/$name.o"
   # instances of templates that the source uses (QList <QObject *>::append): from the fallback
   # object of g++ (build-weak.sh: no optimization, all symbols weak)
   [ -f $WEAK/$mod/$name.o ] && objs="$objs $WEAK/$mod/$name.o"
done

if [ ! -f $OUT/qt4-inline2.o ]
then
   printf '#include <QtCore/QtCore>\n#include <QtGui/QtGui>\n' > $OUT/qt4-inline2.cpp
   $CXX -fkeep-inline-functions $INC -c $OUT/qt4-inline2.cpp -o $OUT/qt4-inline2.o > $OUT/qt4-inline2.log 2>&1
fi

LIBS="-L $REF/lib -lQtGui -lQtCore -lpthread -lrt -ldl -lm"
for t in tsize tctor tlist
do
   if $CXX $INC -c tests/$t.cpp -o $OUT/$t.o > $OUT/$t.log 2>&1 &&
      g++ -no-pie -Wl,--gc-sections $OUT/$t.o $objs $OUT/qt4-inline2.o $LIBS -o $OUT/$t.bin >> $OUT/$t.log 2>&1 &&
      timeout 30 $OUT/$t.bin > $OUT/$t.out 2>&1 && cmp -s $OUT/$t.out tests/$t.txt
   then printf "  %-12s OK    (objects of cmm in place of g++)\n" $t; ok=$((ok+1))
   else printf "  %-12s FAIL  (%s, diff %s tests/%s.txt)\n" $t $OUT/$t.log $OUT/$t.out $t; fail=$((fail+1))
   fi
done
# bit fields: tests/tbits-cmm.cpp by cmm (tbits.h as a library header), tests/tbits.cpp by g++
if CMM_MOD=corelib sh cmm-compile.sh $TOP/qt4/tests/tbits-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -c tests/tbits.cpp -o $OUT/tbits.o > $OUT/tbits.log 2>&1 &&
   g++ -no-pie $OUT/tbits.o $OUT/tbits-cmm.o -o $OUT/tbits.bin >> $OUT/tbits.log 2>&1 &&
   timeout 30 $OUT/tbits.bin > $OUT/tbits.out 2>&1 && cmp -s $OUT/tbits.out tests/tbits.txt
then printf "  %-12s OK    (bit fields: methods of cmm, program of g++)\n" tbits; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tbits.txt)\n" tbits $OUT/tbits-cmm.log $OUT/tbits.out; fail=$((fail+1))
fi
# order of members declared together: tfields-cmm.cpp by cmm, tfields.cpp by g++
if sh cmm-compile.sh $TOP/qt4/tests/tfields-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -c tests/tfields.cpp -o $OUT/tfields.o > $OUT/tfields.log 2>&1 &&
   g++ -no-pie $OUT/tfields.o $OUT/tfields-cmm.o -o $OUT/tfields.bin >> $OUT/tfields.log 2>&1 &&
   timeout 30 $OUT/tfields.bin > $OUT/tfields.out 2>&1 && cmp -s $OUT/tfields.out tests/tfields.txt
then printf "  %-12s OK    (members declared together, array member)\n" tfields; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tfields.txt)\n" tfields $OUT/tfields.log $OUT/tfields.out; fail=$((fail+1))
fi
# objects by value: methods (tvalue-cmm.cpp) and their caller (tvalue-call.cpp) by cmm or by g++
sh cmm-compile.sh $TOP/qt4/tests/tvalue-cmm.cpp $OUT > /dev/null 2>&1
sh cmm-compile.sh $TOP/qt4/tests/tvalue-call.cpp $OUT > /dev/null 2>&1
$CXX -c tests/tvalue.cpp -o $OUT/tvalue.o > $OUT/tvalue.log 2>&1
$CXX -c tests/tvalue-cmm.cpp -o $OUT/tvalue-cmm.ref.o >> $OUT/tvalue.log 2>&1
$CXX -c tests/tvalue-call.cpp -o $OUT/tvalue-call.ref.o >> $OUT/tvalue.log 2>&1
for v in "tvalue-cmm.o tvalue-call.o" "tvalue-cmm.o tvalue-call.ref.o" "tvalue-cmm.ref.o tvalue-call.o"
do
   set -- $v
   if g++ -no-pie $OUT/tvalue.o $OUT/$1 $OUT/$2 -o $OUT/tvalue.bin >> $OUT/tvalue.log 2>&1 &&
      timeout 30 $OUT/tvalue.bin > $OUT/tvalue.out 2>&1 && cmp -s $OUT/tvalue.out tests/tvalue.txt
   then printf "  %-12s OK    (objects by value: %s)\n" tvalue "$v"; ok=$((ok+1))
   else printf "  %-12s FAIL  (objects by value: %s; %s, diff %s tests/tvalue.txt)\n" tvalue "$v" $OUT/tvalue.log $OUT/tvalue.out; fail=$((fail+1))
   fi
done
# Q_GLOBAL_STATIC, objects as conditions: tglobal-cmm.cpp by cmm; the instances of templates
# it uses from the same source compiled by g++ (all symbols weak)
if sh cmm-compile.sh $TOP/qt4/tests/tglobal-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tglobal-cmm.cpp -o $OUT/tglobal-ref.o > $OUT/tglobal.log 2>&1 &&
   objcopy --weaken $OUT/tglobal-ref.o $OUT/tglobal-weak.o &&
   $CXX $INC -c tests/tglobal.cpp -o $OUT/tglobal.o >> $OUT/tglobal.log 2>&1 &&
   g++ -no-pie $OUT/tglobal.o $OUT/tglobal-cmm.o $OUT/tglobal-weak.o $LIBS -o $OUT/tglobal.bin >> $OUT/tglobal.log 2>&1 &&
   timeout 30 $OUT/tglobal.bin > $OUT/tglobal.out 2>&1 && cmp -s $OUT/tglobal.out tests/tglobal.txt
then printf "  %-12s OK    (Q_GLOBAL_STATIC, objects as conditions)\n" tglobal; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tglobal.txt)\n" tglobal $OUT/tglobal.log $OUT/tglobal.out; fail=$((fail+1))
fi
# foreach, for with more variables, namespace { }, extern in a function: tforeach-cmm.cpp by cmm
if sh cmm-compile.sh $TOP/qt4/tests/tforeach-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tforeach-cmm.cpp -o $OUT/tforeach-ref.o > $OUT/tforeach.log 2>&1 &&
   objcopy --weaken $OUT/tforeach-ref.o $OUT/tforeach-weak.o &&
   $CXX $INC -c tests/tforeach.cpp -o $OUT/tforeach.o >> $OUT/tforeach.log 2>&1 &&
   g++ -no-pie $OUT/tforeach.o $OUT/tforeach-cmm.o $OUT/tforeach-weak.o $LIBS -o $OUT/tforeach.bin >> $OUT/tforeach.log 2>&1 &&
   timeout 30 $OUT/tforeach.bin > $OUT/tforeach.out 2>&1 && cmp -s $OUT/tforeach.out tests/tforeach.txt
then printf "  %-12s OK    (foreach, for with more variables, namespace { }, local extern)\n" tforeach; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tforeach.txt)\n" tforeach $OUT/tforeach.log $OUT/tforeach.out; fail=$((fail+1))
fi
# QPointer <T> and iterators (operators ->, *, ++): titer-cmm.cpp by cmm (QtGui)
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/titer-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/titer-cmm.cpp -o $OUT/titer-ref.o > $OUT/titer.log 2>&1 &&
   objcopy --weaken $OUT/titer-ref.o $OUT/titer-weak.o &&
   $CXX $INC -c tests/titer.cpp -o $OUT/titer.o >> $OUT/titer.log 2>&1 &&
   g++ -no-pie $OUT/titer.o $OUT/titer-cmm.o $OUT/titer-weak.o $LIBS -o $OUT/titer.bin >> $OUT/titer.log 2>&1 &&
   timeout 30 $OUT/titer.bin > $OUT/titer.out 2>&1 && cmp -s $OUT/titer.out tests/titer.txt
then printf "  %-12s OK    (QPointer, iterators: operators ->, *, ++)\n" titer; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/titer.txt)\n" titer $OUT/titer.log $OUT/titer.out; fail=$((fail+1))
fi
# operators of classes and objects in conditional expressions: tregion-cmm.cpp by cmm (QtGui)
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/tregion-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tregion-cmm.cpp -o $OUT/tregion-ref.o > $OUT/tregion.log 2>&1 &&
   objcopy --weaken $OUT/tregion-ref.o $OUT/tregion-weak.o &&
   $CXX $INC -c tests/tregion.cpp -o $OUT/tregion.o >> $OUT/tregion.log 2>&1 &&
   g++ -no-pie $OUT/tregion.o $OUT/tregion-cmm.o $OUT/tregion-weak.o $LIBS -o $OUT/tregion.bin >> $OUT/tregion.log 2>&1 &&
   timeout 30 $OUT/tregion.bin > $OUT/tregion.out 2>&1 && cmp -s $OUT/tregion.out tests/tregion.txt
then printf "  %-12s OK    (operators of classes, objects in ? :)\n" tregion; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tregion.txt)\n" tregion $OUT/tregion.log $OUT/tregion.out; fail=$((fail+1))
fi
# operators << and >> of QDataStream for containers (function templates of a header): tstream-cmm.cpp
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/tstream-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tstream-cmm.cpp -o $OUT/tstream-ref.o > $OUT/tstream.log 2>&1 &&
   objcopy --weaken $OUT/tstream-ref.o $OUT/tstream-weak.o &&
   $CXX $INC -c tests/tstream.cpp -o $OUT/tstream.o >> $OUT/tstream.log 2>&1 &&
   g++ -no-pie -Wl,--gc-sections $OUT/tstream.o $OUT/tstream-cmm.o $OUT/tstream-weak.o $OUT/qt4-inline2.o $LIBS -o $OUT/tstream.bin >> $OUT/tstream.log 2>&1 &&
   timeout 30 $OUT/tstream.bin > $OUT/tstream.out 2>&1 && cmp -s $OUT/tstream.out tests/tstream.txt
then printf "  %-12s OK    (QDataStream << and >> with containers)\n" tstream; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tstream.txt)\n" tstream $OUT/tstream.log $OUT/tstream.out; fail=$((fail+1))
fi
# qSort, qLowerBound (templates with function objects and pointers to functions), functions with
# objects by value: tsort-cmm.cpp
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/tsort-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tsort-cmm.cpp -o $OUT/tsort-ref.o > $OUT/tsort.log 2>&1 &&
   objcopy --weaken $OUT/tsort-ref.o $OUT/tsort-weak.o &&
   $CXX $INC -c tests/tsort.cpp -o $OUT/tsort.o >> $OUT/tsort.log 2>&1 &&
   g++ -no-pie -Wl,--gc-sections $OUT/tsort.o $OUT/tsort-cmm.o $OUT/tsort-weak.o $OUT/qt4-inline2.o $LIBS -o $OUT/tsort.bin >> $OUT/tsort.log 2>&1 &&
   timeout 30 $OUT/tsort.bin > $OUT/tsort.out 2>&1 && cmp -s $OUT/tsort.out tests/tsort.txt
then printf "  %-12s OK    (qSort, qLowerBound, objects by value in functions)\n" tsort; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tsort.txt)\n" tsort $OUT/tsort.log $OUT/tsort.out; fail=$((fail+1))
fi
# calls through pointers to functions with object results, ::f (x) in a method: tptr-cmm.cpp
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/tptr-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 $INC -c tests/tptr-cmm.cpp -o $OUT/tptr-ref.o > $OUT/tptr.log 2>&1 &&
   objcopy --weaken $OUT/tptr-ref.o $OUT/tptr-weak.o &&
   $CXX $INC -c tests/tptr.cpp -o $OUT/tptr.o >> $OUT/tptr.log 2>&1 &&
   g++ -no-pie -Wl,--gc-sections $OUT/tptr.o $OUT/tptr-cmm.o $OUT/tptr-weak.o $OUT/qt4-inline2.o $LIBS -o $OUT/tptr.bin >> $OUT/tptr.log 2>&1 &&
   timeout 30 $OUT/tptr.bin > $OUT/tptr.out 2>&1 && cmp -s $OUT/tptr.out tests/tptr.txt
then printf "  %-12s OK    (pointers to functions with object results, ::f)\n" tptr; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tptr.txt)\n" tptr $OUT/tptr.log $OUT/tptr.out; fail=$((fail+1))
fi
# static const struct { ... } table [] = { ... }, T (x) in a for header, qobject_cast: ttable-cmm.cpp
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/ttable-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 -fno-elide-constructors $INC -c tests/ttable-cmm.cpp -o $OUT/ttable-ref.o > $OUT/ttable.log 2>&1 &&
   objcopy --weaken $OUT/ttable-ref.o $OUT/ttable-weak.o &&
   $CXX $INC -c tests/ttable.cpp -o $OUT/ttable.o >> $OUT/ttable.log 2>&1 &&
   g++ -no-pie -Wl,--gc-sections $OUT/ttable.o $OUT/ttable-cmm.o $OUT/ttable-weak.o $OUT/qt4-inline2.o $LIBS -o $OUT/ttable.bin >> $OUT/ttable.log 2>&1 &&
   timeout 30 $OUT/ttable.bin > $OUT/ttable.out 2>&1 && cmp -s $OUT/ttable.out tests/ttable.txt
then printf "  %-12s OK    (tables with their structure, casts in for, qobject_cast)\n" ttable; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/ttable.txt)\n" ttable $OUT/ttable.log $OUT/ttable.out; fail=$((fail+1))
fi
# global objects and arrays of objects of a unit without main (init array): tinit-cmm.cpp
if CMM_MOD=gui sh cmm-compile.sh $TOP/qt4/tests/tinit-cmm.cpp $OUT > /dev/null 2>&1 &&
   $CXX -O0 -fno-elide-constructors $INC -c tests/tinit-cmm.cpp -o $OUT/tinit-ref.o > $OUT/tinit.log 2>&1 &&
   objcopy --weaken $OUT/tinit-ref.o $OUT/tinit-weak.o &&
   $CXX $INC -c tests/tinit.cpp -o $OUT/tinit.o >> $OUT/tinit.log 2>&1 &&
   g++ -no-pie -Wl,--gc-sections $OUT/tinit.o $OUT/tinit-cmm.o $OUT/tinit-weak.o $OUT/qt4-inline2.o $LIBS -o $OUT/tinit.bin >> $OUT/tinit.log 2>&1 &&
   timeout 30 $OUT/tinit.bin > $OUT/tinit.out 2>&1 && cmp -s $OUT/tinit.out tests/tinit.txt
then printf "  %-12s OK    (global objects constructed at the start)\n" tinit; ok=$((ok+1))
else printf "  %-12s FAIL  (%s, diff %s tests/tinit.txt)\n" tinit $OUT/tinit.log $OUT/tinit.out; fail=$((fail+1))
fi
# more tests of the same form (X-cmm.cpp by cmm, its inline functions and templates from the
# weak object of g++, X.cpp by g++):
#   taggr  a local structure of a header with a list of values (Sender s = { sender, signal, 1 };)
#   tconn  an atomic pointer indexed, compared and set (queued connections of qobject.cpp)
#   tfwd   an instance of a template that is only declared when first named; try / catch
#   tlate  default values that name later members of the class, friend functions with
#          overloads, qobject_cast of a QPointer
#   tflags QFlags <E> & of a function that changes the flags
#   tqbool a QBool for a bool
#   tapp   ::name, extern in a block, int (x) among constructor arguments, templates that name
#          each other, a method of a class of the source through a QPointer, static objects
#   tbyval objects with constructors passed by value (caller copies, callee can change them)
#   tgrad  numbers for const double & (QtGui: QGradientStop)
#   ttree  qStableSort with a variable of a typedef of a pointer to a function, testFlag, a
#          structure of the source in a list (copies, references), local arrays of objects
#   tcmp   an object compared in a condition (QPointer == pointer), a pointer to a second base
#          for a function of the source (QtGui)
for t in taggr tconn tfwd tlate tflags tqbool tapp tbyval tgrad ttree tcmp
do
   mod=corelib; [ $t = tgrad ] || [ $t = tcmp ] && mod=gui
   # (-fno-elide-constructors: g++ omits copies that cmm makes - their constructors must be in the weak object)
   if CMM_MOD=$mod sh cmm-compile.sh $TOP/qt4/tests/$t-cmm.cpp $OUT > /dev/null 2>&1 &&
      $CXX -O0 -fno-elide-constructors $INC -c tests/$t-cmm.cpp -o $OUT/$t-ref.o > $OUT/$t.log 2>&1 &&
      objcopy --weaken $OUT/$t-ref.o $OUT/$t-weak.o &&
      $CXX $INC -c tests/$t.cpp -o $OUT/$t.o >> $OUT/$t.log 2>&1 &&
      g++ -no-pie $OUT/$t.o $OUT/$t-cmm.o $OUT/$t-weak.o $LIBS -o $OUT/$t.bin >> $OUT/$t.log 2>&1 &&
      timeout 30 $OUT/$t.bin > $OUT/$t.out 2>&1 && cmp -s $OUT/$t.out tests/$t.txt
   then printf "  %-12s OK\n" $t; ok=$((ok+1))
   else printf "  %-12s FAIL  (%s, diff %s tests/%s.txt)\n" $t $OUT/$t.log $OUT/$t.out $t; fail=$((fail+1))
   fi
done
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
