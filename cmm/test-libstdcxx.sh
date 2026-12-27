#!/bin/sh
# test-libstdcxx.sh (make test-libstdcxx) - cmm.bin reads the real C++ standard library of the
# host compiler (libstdc++ and the C headers of glibc) as library headers (-isystem, comp.cc
# lib_parse), instead of ignoring the standard headers:
#   - the include directories are the search list of g++ (g++ -E -v),
#   - the predefined macros come from g++ (g++ -std=c++11 -dM -E => -imacros),
#   1. standard headers one by one: read to the end, at most MAX_PERCENT % of the declarations
#      skipped, the listed classes and members are in the declaration dump
#   2. <QtWidgets> on top of the real libstdc++ (needs the Qt 5 development files)
#   3. the application ../qview with --uses (names of std are found now)
#   4. - 6. programs compiled by cmm with the real library, linked and run (see below)
# Results in ../_build/test/libstdcxx; CMM_FLAGS=-v prints every skipped declaration there.
# Without g++ the test is skipped.

cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
case $CMM in /*) ;; *) CMM=$(pwd)/$CMM ;; esac
CMM="$CMM ${CMM_FLAGS:-}"   # CMM_FLAGS: options added to every call of cmm
MAX_PERCENT=${MAX_PERCENT:-8}       # skipped declarations of one standard header
MAX_QT_SKIPPED=${MAX_QT_SKIPPED:-300}
mkdir -p ../_build/test/libstdcxx
OUT=$(cd ../_build/test/libstdcxx && pwd)

if ! command -v g++ > /dev/null
then
   echo "  !!! g++ not found - test skipped (the standard library of g++ is read)"
   exit 0
fi

# search list and predefined macros of the host compiler
STD=""
for d in $(echo | g++ -std=c++11 -E -x c++ -v - 2>&1 |
           sed -n '/#include <...> search starts here:/,/End of search list./p' | grep '^ ')
do [ -d "$d" ] && STD="$STD -isystem $(cd $d && pwd)"
done
[ -n "$STD" ] || { echo "  !!! no include directories from g++ -E -v"; exit 2; }
# __cplusplus is set by cmm; __has_include is a feature test of the preprocessor
g++ -std=c++11 -dM -E -x c++ /dev/null | grep -v ' __cplusplus \| __STDC__ \|__has_include' > $OUT/predef.h

ok=0; fail=0
result ()   # name, text (OK or FAIL ...)
{
   case $2 in OK*) ok=$((ok+1)) ;; *) fail=$((fail+1)) ;; esac
   printf "  %-14s %s\n" "$1" "$2"
}
numbers ()  # log => nread nskipped
{
   grep '^library headers:' $1 | sed 's/[^0-9 ]//g' | awk '{ print $1, $2 }'
}
member ()   # dump, class, member
{
   awk -v cls="$2" -v member="$3" '
      {
         ind = match ($0, /[^ ]/) - 1
         if ($1 == "CmmClass" && $2 == cls && index ($0, "{ }") == 0) { open = 1; level = ind }
         else if (open && ind == level && $1 == "}") open = 0
         else if (open && ind == level + 1 && $2 == member) found = 1
      }
      END { exit found ? 0 : 1 }' $1
}

# 1. standard headers
while read header checks
do
   [ -n "$header" ] || continue
   echo "#include <$header>" > $OUT/$header.cc
   if $CMM -imacros $OUT/predef.h $STD --dump-decl --dump-out $OUT/$header.txt $OUT/$header.cc > $OUT/$header.log 2>&1
   then
      set -- $(numbers $OUT/$header.log)
      nread=$1; nskipped=$2
      r="OK    $nread read, $nskipped skipped"
      [ $((nskipped * 100)) -le $((nread * MAX_PERCENT)) ] || r="FAIL  $nread read, $nskipped skipped (limit $MAX_PERCENT %)"
      for c in $checks
      do
         member $OUT/$header.txt ${c%%.*} ${c#*.} || r="FAIL  missing ${c%%.*}::${c#*.} ($OUT/$header.txt)"
      done
   else
      r="FAIL  cmm: $(grep -m1 ' error: \|Signal' $OUT/$header.log | cut -c1-110)"
   fi
   result "<$header>" "$r"
done <<LIST
cstddef
cstdlib
cstring
cstdio
type_traits integral_constant.value
utility pair.first
initializer_list initializer_list.size
limits
new
iterator reverse_iterator.base
memory __shared_ptr.use_count unique_ptr.get
functional reference_wrapper.get
algorithm
string basic_string.size basic_string.c_str
vector vector.push_back vector.size
list list.push_back
map map.find
set
atomic
chrono
iostream basic_ostream.flush
sstream
fstream
LIST

# 2. Qt Widgets on top of the real libstdc++
if pkg-config --exists Qt5Widgets 2> /dev/null
then
   QT=""
   for d in $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I//g')
   do QT="$QT -isystem $d"
   done
   echo '#include <QtWidgets>' > $OUT/widgets.cc
   if $CMM -imacros $OUT/predef.h $QT $STD --dump-decl --dump-out $OUT/widgets.txt $OUT/widgets.cc > $OUT/widgets.log 2>&1
   then
      set -- $(numbers $OUT/widgets.log)
      r="OK    $1 read, $2 skipped"
      [ $2 -le $MAX_QT_SKIPPED ] || r="FAIL  $1 read, $2 skipped (limit $MAX_QT_SKIPPED)"
      for c in QWidget.show QPushButton.setFlat QString.length QApplication.exec vector.push_back
      do member $OUT/widgets.txt ${c%%.*} ${c#*.} || r="FAIL  missing ${c%%.*}::${c#*.}"
      done
   else
      r="FAIL  cmm: $(grep -m1 ' error: \|Signal' $OUT/widgets.log | cut -c1-110)"
   fi
   result "<QtWidgets>" "$r"
else
   echo "  !!! Qt 5 development files not found (pkg-config Qt5Widgets) - <QtWidgets> skipped"
fi

# 3. the application qview (as test-qview.sh, but with the real standard library)
MODULES="Qt5Core Qt5Gui Qt5Widgets Qt5DBus Qt5UiTools x11"
if [ -d ../qview ] && pkg-config --exists $MODULES 2> /dev/null
then
   FLAGS="-I . -I ../utils -I ../gram -I ../cmm"
   for d in $(pkg-config --cflags-only-I $MODULES | sed 's/-I//g')
   do FLAGS="-isystem $d $FLAGS"
   done
   for d in USE_QT5 USE_CMM USE_XLIB USE_AREA USE_FILES USE_GREP
   do FLAGS="$FLAGS -D $d"
   done
   bad=""; total=0; unknown=0
   for f in view-main view edit tree prop info opt colorbutton toolbutton code-utils code-tree code-comp code-import area files grep
   do
      if (cd ../qview && $CMM -imacros $OUT/predef.h $FLAGS $STD --uses $OUT/qview-$f.uses.txt $f.cc > $OUT/qview-$f.log 2>&1) &&
         grep -q '^sources:' $OUT/qview-$f.log
      then
         set -- $(grep '^sources:' $OUT/qview-$f.log | sed 's/[^0-9 ]//g')
         total=$((total + $2)); unknown=$((unknown + $4))
      else bad="$bad $f"
      fi
   done
   if [ -n "$bad" ]
   then result qview "FAIL  not read:$bad"
   else result qview "OK    16 sources, $total declarations and statements skipped, $unknown names without a declaration"
   fi
fi

# 4. programs with the containers of the real libstdc++ compiled by cmm (--lib-headers --pasm):
#    ../tests/std-real/*.cc. The layout of the instances and the symbols of their methods come
#    from the real headers (only ext/alloc_traits.h is replaced: ../cminirt/include/cxx-std);
#    the code of the methods is made by g++ from the line "// cmm-support: ..." of the program.
#    The output is compared with the same program compiled by g++.
if true
then
   gcc -c -w ../cminirt/cminirt.c -I ../cminirt -o $OUT/cminirt.o
   OVERRIDE="-isystem $(cd ../cminirt/include/cxx-std && pwd)"
   for src in ../tests/std-real/*.cc
   do
      p=$(basename $src .cc)
      # (a program that needs the classes of the source as classes of C++ - several bases - is
      #  not run the old way, CMM_FLAGS=-fno-one-class of make test-no-one-class)
      case "${CMM_FLAGS:-}" in *-fno-one-class*) grep -q '^// cmm-needs: one-class' $src && continue ;; esac
      rm -f $OUT/real-$p.o $OUT/real-$p.bin
      grep '^// cmm-support:' $src | sed 's/^\/\/ cmm-support://' > $OUT/real-$p-body.inc
      { grep '^#include <' $src; cat $OUT/real-$p-body.inc; } > $OUT/real-$p-support.cc
      if ! g++ -std=c++11 -w $src -o $OUT/real-$p.ref.bin 2> $OUT/real-$p.gcc
      then r="FAIL  g++: $(grep -m1 error $OUT/real-$p.gcc | cut -c1-100)"
      elif ! $CMM --lib-headers -imacros $OUT/predef.h $OVERRIDE $STD --pasm $OUT/real-$p.asm $src > $OUT/real-$p.log 2>&1 || [ ! -f $OUT/real-$p.o ]
      then r="FAIL  cmm: $(grep -a -m1 ' error: \|^error: \|Signal' $OUT/real-$p.log | cut -c1-110)"
      elif ! g++ -std=c++11 -w -fkeep-inline-functions -c $OUT/real-$p-support.cc -o $OUT/real-$p-support.o 2> $OUT/real-$p.sup
      then r="FAIL  g++ support: $(grep -m1 error $OUT/real-$p.sup | cut -c1-100)"
      elif ! g++ -no-pie $OUT/real-$p.o $OUT/real-$p-support.o $OUT/cminirt.o -o $OUT/real-$p.bin -lm 2> $OUT/real-$p.link
      then r="FAIL  link: $(grep -m1 'undefined\|error' $OUT/real-$p.link | cut -c1-110)"
      else
         $OUT/real-$p.ref.bin > $OUT/real-$p.ref 2>&1; want=$?
         $OUT/real-$p.bin > $OUT/real-$p.out 2>&1; got=$?
         if [ $got != $want ] || ! cmp -s $OUT/real-$p.out $OUT/real-$p.ref
         then r="FAIL  output or exit code (diff $OUT/real-$p.out $OUT/real-$p.ref)"
         else r="OK    compiled by cmm, linked and run"
         fi
      fi
      result "real $p" "$r"
   done
fi

# 5. the sources of ../utils and ../tests/std-real-utils/main.cc compiled by cmm with the real
#    library (string is std::string), one file of support code from g++ (lib-support.py), linked
#    and run; the output of the same sources compiled by g++
U=$OUT/utils
mkdir -p $U
UFLAGS="-I ../utils -I ../cmm -I ../cminirt -I ../tests/std-real-utils"
USRC="str conv inf textio envio"
r=""
for f in $USRC main
do
   src=../utils/$f.cc; [ $f = main ] && src=../tests/std-real-utils/main.cc
   rm -f $U/$f.o $U/$f.uses
   $CMM --lib-headers -imacros $OUT/predef.h $OVERRIDE $STD $UFLAGS --lib-uses $U/$f.uses --pasm $U/$f.asm $src > $U/$f.log 2>&1
   [ -f $U/$f.o ] || { r="FAIL  cmm $f: $(grep -a -m1 ' error: \|^error: \|Signal' $U/$f.log | cut -c1-100)"; break; }
done
if [ -z "$r" ]
then
   UOBJ=""; UUSES=""; GSRC=""
   for f in $USRC main; do UOBJ="$UOBJ $U/$f.o"; UUSES="$UUSES $U/$f.uses"; done
   for f in $USRC; do GSRC="$GSRC ../utils/$f.cc"; done
   if ! python3 lib-support.py -o $U/support.cc $UUSES > $U/support.log 2>&1
   then r="FAIL  lib-support.py"
   elif ! g++ -std=c++11 -w -fkeep-inline-functions -fno-access-control $UFLAGS -c $U/support.cc -o $U/support.o 2> $U/support.err
   then r="FAIL  g++ support.cc: $(grep -m1 error $U/support.err | cut -c1-100)"
   elif ! g++ -no-pie $UOBJ $U/support.o $OUT/cminirt.o -o $U/utils.bin -lm 2> $U/link.err
   then r="FAIL  link: $(grep -m1 'undefined\|error' $U/link.err | cut -c1-110)"
   elif ! g++ -std=c++11 -w $UFLAGS ../tests/std-real-utils/main.cc $GSRC -o $U/ref.bin 2> $U/ref.err
   then r="FAIL  g++: $(grep -m1 error $U/ref.err | cut -c1-100)"
   else
      $U/ref.bin > $U/ref.txt 2>&1; want=$?
      $U/utils.bin > $U/out.txt 2>&1; got=$?
      if [ $got != $want ] || ! cmp -s $U/out.txt $U/ref.txt
      then r="FAIL  output or exit code (diff $U/out.txt $U/ref.txt)"
      else r="OK    5 sources of utils compiled by cmm, $(grep -c . $U/support.cc) lines of support code, linked and run"
      fi
   fi
fi
result "real utils" "$r"

# 6. programs with a header of their own (../tests/std-real-values/*.cc, no support code of g++):
#    main.cc - values of members written in a class of a header (T * p = nullptr; int n = -1;),
#       stored by the constructors compiled by cmm, the declared and the implicit ones
#    levels.cc - classes of the source over a class of a header, one and more levels
#    table.cc, inline.cc, spec.cc, seq.cc - see the first lines of each
V=$OUT/values
mkdir -p $V
for src in ../tests/std-real-values/*.cc
do
   p=$(basename $src .cc)
   rm -f $V/$p.o $V/$p.bin
   if ! g++ -std=c++11 -w -I ../utils $src -o $V/$p.ref.bin 2> $V/$p.ref.err
   then r="FAIL  g++: $(grep -m1 error $V/$p.ref.err | cut -c1-100)"
   elif ! $CMM --lib-headers --lib-inline -imacros $OUT/predef.h $OVERRIDE $STD -I ../utils --pasm $V/$p.asm $src > $V/$p.log 2>&1 || [ ! -f $V/$p.o ]
   then r="FAIL  cmm: $(grep -a -m1 ' error: \|^error: \|Signal' $V/$p.log | cut -c1-110)"
   elif ! g++ -no-pie $V/$p.o $OUT/cminirt.o -o $V/$p.bin -lm 2> $V/$p.link.err
   then r="FAIL  link: $(grep -m1 'undefined\|error' $V/$p.link.err | cut -c1-110)"
   else
      $V/$p.ref.bin > $V/$p.ref.txt 2>&1; want=$?
      $V/$p.bin > $V/$p.out.txt 2>&1; got=$?
      if [ $got != $want ] || ! cmp -s $V/$p.out.txt $V/$p.ref.txt
      then r="FAIL  output or exit code (diff $V/$p.out.txt $V/$p.ref.txt)"
      else r="OK    compiled by cmm, linked and run"
      fi
   fi
   result "values $p" "$r"
done

echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
