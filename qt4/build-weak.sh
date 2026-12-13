#!/bin/sh
# build-weak.sh - fallback objects for the mixed build (cmm + g++), in ../_build/qt4/weak:
#   every object of libQtCore.a and libQtGui.a once more; the sources of Qt (.cpp of
#   src/corelib and src/gui) are compiled by g++ without optimization, so that every inline
#   function and template instance they use is in the object, and all their symbols are made
#   weak (objcopy --weaken). An object of cmm linked together with them then replaces the
#   functions it defines; everything else (inline functions, template instances, functions cmm
#   did not compile) comes from the fallback object of the same source.
#   Other objects (moc output, 3rdparty C) are copied from the reference build.
# Needs the reference build (sh build-ref.sh). Takes minutes.

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
REF=$TOP/_build/qt4/ref
OUT=$TOP/_build/qt4/weak
JOBS=${JOBS:-$(nproc 2> /dev/null || echo 2)}
[ -f $REF/lib/libQtGui.a ] || { echo "!!! missing the reference build (sh qt4/build-ref.sh)"; exit 2; }
mkdir -p $OUT/corelib $OUT/gui
PATH=$TOP/_build/qt4/bin:$PATH   # the wrappers of the reference build (g++ -std=gnu++98 -fpermissive)
export PATH

for mod in corelib gui
do
   case $mod in corelib) lib=QtCore ;; *) lib=QtGui ;; esac
   ar t $REF/lib/lib$lib.a | sort -u > $OUT/$mod.objects
   # the last command of the reference build for each object of the library
   cat $REF/make*.log | grep -E '^(g\+\+|gcc) -c ' | grep -E "DQT_BUILD_$(echo $lib | sed 's/Qt//' | tr a-z A-Z)_LIB" |
      awk '{ for (i = 1; i <= NF; i ++) if ($i == "-o") { n = $(i+1); sub (".*/", "", n); cmd [n] = $0 } }
           END { for (n in cmd) print n "\t" cmd [n] }' > $OUT/$mod.commands
   : > $OUT/$mod.sh
   while read obj
   do
      cmd=$(grep -P "^\Q$obj\E\t" $OUT/$mod.commands | cut -f2-)
      src=$(echo "$cmd" | awk '{ print $NF }')
      case $src in
         */src/3rdparty/*|*/.moc/*|*/.rcc/*|.moc/*|.rcc/*|"")
            echo "cp $REF/src/$mod/.obj/release-static-emb-x86_64/$obj $OUT/$mod/$obj" >> $OUT/$mod.sh ;;
         *.cpp)
            # -fno-elide-constructors: g++ omits copies that cmm makes (T x = f (); return local;),
            # the copy constructors of template instances would be missing in the object
            new=$(echo "$cmd" | sed "s| -O2 | -O0 -w -fno-elide-constructors |; s| -Wall -W | |; s| -o [^ ]* | -o $OUT/$mod/$obj |")
            echo "cd $REF/src/$mod && $new && objcopy --weaken $OUT/$mod/$obj" >> $OUT/$mod.sh ;;
         *)
            echo "cp $REF/src/$mod/.obj/release-static-emb-x86_64/$obj $OUT/$mod/$obj" >> $OUT/$mod.sh ;;
      esac
   done < $OUT/$mod.objects
   tr '\n' '\0' < $OUT/$mod.sh | xargs -0 -P $JOBS -I{} sh -c '{}' > $OUT/$mod.log 2>&1
   echo "  $mod: $(ls $OUT/$mod/*.o 2> /dev/null | wc -l) of $(wc -l < $OUT/$mod.objects) objects, $(grep -c 'objcopy' $OUT/$mod.sh) weak ($(grep -c 'error' $OUT/$mod.log) errors in $OUT/$mod.log)"
done
