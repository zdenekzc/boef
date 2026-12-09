# common.sh - spolecna cast skriptu tests/NN-*.sh: vznikle soubory pro studenty
# v adresari _output/<generator>/ (vola tests/vystup.sh, make vystup)
#
# Cisleni testu (NN je poradi, v jinem nemaji smysl odkazy typu "tests/02"):
#   01-cmm-pasm.sh       C-- => pasm (seznam instrukci, knihovna pasm)
#   02-cmm-pasm-self.sh  samopreklad cmm generatorem pasm (cmm/cmm-self.sh, pevny bod)
#
#   . "$(dirname "$0")/common.sh"
#   begin <generator>         smaze _output/<generator>, pracovni adresar $T
#   ...                       preklad, run, check, sources, gram_program
#   report <generator> <popis>
#   finish                    smaze pracovni adresar
#
# Kazdy skript lze spustit i samostatne (prekladace musi byt prelozene - make).
#
#   _output/<generator>/examples/   testovaci programy (tests/examples/*.cc,
#                                   cmm/tests-cmm/*.c):
#                                   vygenerovany text (.asm), spustitelny
#                                   soubor (.bin, kde to jde) a jeho vystup (.out),
#                                   porovnani se vzorem (tests/examples/expected,
#                                   quicksort a heapsort - nahodna data - jen posledni
#                                   radek O.K.)
#   _output/<generator>/gram/       (podadresar vznikne, jen kdyz se aspon neco povede;
#   _output/<generator>/cmm/        soubor se ponecha, jen kdyz ho prelozi generator;
#                                   cmm.bin - cmm prelozeny generatorem, cmm_program)
#   _output/<generator>/asm/

TOP=$(cd "$(dirname "$0")/.." && pwd)
cd "$TOP" || exit 1
V=$TOP/_output
EX=tests/examples

PROGRAMS="dama jezdec avl btree veze classes strings defaults chars dtors floats objcopy pointers sequence dictionary dyncast quicksort heapsort"
CMM_TESTS=$(cd cmm/tests-cmm 2> /dev/null && ls *.c | sed 's/\.c$//')   # dalsi testy C-- (conddecl)
X86="dama jezdec quicksort heapsort veze avl btree classes dtors floats objcopy strings defaults chars dyncast sequence dictionary pointers fixes $CMM_TESTS"
# zdroje cmm (cmm.bin bez -I lokalni #include preskoci - jako cmm/cmm-self.sh)
CMM_INC="-I $TOP/cmm -I $TOP/gram"
GFILES=$(sed -n 's/#include "\(.*\.cc\)"/\1/p' gram/gram_all.cc 2> /dev/null)   # gram (cecko) v boef neni - prazdne
SOURCES="$(for f in $GFILES; do echo gram/$f; done) $(ls cmm/*.cc cmm/*.cpp cmm/*.c asm/*.c 2> /dev/null)"

begin ()   # begin <generator> - novy _output/<generator>, pracovni adresar $T, vzory, behova knihovna
{
   T=$TOP/_build/vystup/$1
   rm -rf "$V/$1" "$T"
   mkdir -p "$V/$1" "$T" || exit 1
   TMPDIR=$T; export TMPDIR
   gcc -std=gnu11 -w -c cminirt/cminirt.c -o $T/cminirt.o || exit 1
   # vzorovy vystup: tests/examples/expected/p.txt, cmm/tests-cmm/p.txt;
   # quicksort, heapsort (nahodna data, srand (time (NULL))) - posledni radek O.K.
   mkdir -p $T/exp
   for p in $PROGRAMS; do [ -f $EX/expected/$p.txt ] && cp $EX/expected/$p.txt $T/exp/; done
   cp $EX/expected/cout.txt $T/exp/ 2> /dev/null      # cout.txt - vzor jen pro nektere programy (kap. 86 README.txt)
   for p in $CMM_TESTS; do cp cmm/tests-cmm/$p.txt $T/exp/; done
}

finish ()
{
   rm -rf "$T"
   rmdir "$TOP/_build/vystup" 2> /dev/null
   exit ${FAILED:-0}   # 1 => vystup se lisi od vzoru nebo FAIL (vystup.sh, make test-all)
}

obj_of ()   # obj_of <generator> <vystup bez pripony> - objekt zdroje prekladace (oddeleny preklad)
{
   echo $T/obj-$1-$(basename $(dirname $2))-$(basename $2).o
}

gram_program ()   # gram_program <generator> <prekladac pro linkovani ...>
{                 # gram z objektu generatoru (po souborech) => cmm-<generator>/gram/gram.bin;
                  # vystupy na cmm/cmm.g a pas/pas.g jako gram/gram-gpp.bin (gram/tests/run.sh)
   g=$1; shift
   objs=""
   for f in $GFILES; do o=$T/obj-$g-gram-${f%.cc}.o; [ -f $o ] || return; objs="$objs $o"; done
   "$@" $objs -o $V/cmm-$g/gram/gram.bin -lm 2> /dev/null &&
      GRAM_OUTPUT=$T/gram-$g sh gram/tests/run.sh $V/cmm-$g/gram/gram.bin > /dev/null 2>&1 && echo "gram" >> $T/ok
}

cmm_program ()   # cmm_program <generator>
{                 # cmm prelozeny generatorem pasm (cmm-self.sh, po souborech jako g++)
                  # => $V/<generator>/cmm/cmm.bin (+ include -> hlavicky C--); overeni:
                  # tento cmm.bin prelozi tests/examples/dama.cc (--pasm), gcc, beh = vzor
   o=$T/self
   sh cmm/cmm-self.sh $TOP/cmm/cmm.bin $o > $T/self.log 2>&1 || return
   mkdir -p $V/$1/cmm
   cp $o/cmm-self.bin $V/$1/cmm/cmm.bin
   ln -sfn ../../../cmm/include $V/$1/cmm/include    # cmm.bin hleda hlavicky vedle sebe
   $V/$1/cmm/cmm.bin --pasm $T/cmmbin-dama.asm $EX/dama.cc > /dev/null 2>&1 &&
      gcc -no-pie $T/cmmbin-dama.o $T/cminirt.o -o $T/cmmbin-dama -lm 2> /dev/null &&
      (cd $T && timeout 10 ./cmmbin-dama > cmmbin-dama.out 2>&1) &&
      cmp -s $T/cmmbin-dama.out $EX/expected/dama.txt && echo "cmm.bin" >> $T/ok
}

src_of ()   # src_of <program> - tests/examples/p.cc nebo cmm/tests-cmm/p.c
{
   if [ -f $EX/$1.cc ]; then echo $TOP/$EX/$1.cc
   else echo $TOP/cmm/tests-cmm/$1.c; fi
}

check ()   # check <vystup> <program> - souhlasi se vzorem?
{
   if [ -f $T/exp/$2.txt ]
   then cmp -s "$1" $T/exp/$2.txt
   else [ "$(tail -n 1 "$1")" = "O.K." ]
   fi
   if [ $? = 0 ]; then echo "$2" >> $T/ok; else echo "$2" >> $T/bad; fi
}

run ()   # run <adresar> <program> - spusti <adresar>/<program>.bin => .out, porovna se vzorem
{
   [ -x "$1/$2.bin" ] || return
   (cd "$1" && timeout 10 ./$2.bin > $2.out 2>&1)
   check "$1/$2.out" $2
}

report ()   # report <adresar> <popis>
{
   d=$V/$1
   [ -d $d ] || return
   n=$(find $d -type f | wc -l)
   b=$(find $d -name '*.bin' | wc -l)
   ok=$(cat $T/ok 2>/dev/null | wc -l); bad=$(cat $T/bad 2>/dev/null | sort | tr '\n' ' ')
   subs=$(cd $d && ls -d */ 2>/dev/null | tr -d / | tr '\n' ' ')
   printf "  %-17s %3d souboru, %2d spustitelnych, vystup = vzor: %2d  [%s]  %s\n" "$1/" $n $b $ok "$subs" "$2"
   [ -n "$bad" ] && { printf "  %-17s     vystup se lisi od vzoru: %s\n" "" "$bad"; FAILED=1; }
   rm -f $T/ok $T/bad
}

sources ()   # sources <generator> <prikaz> - zdroje prekladacu: <prikaz> <zdroj> <vystup bez pripony>
{            # vraci 0 => soubor se ponecha
   for f in $SOURCES
   do
      dir=$(dirname $f); base=$(basename $f); stem=${base%.*}
      [ "$base" = "$stem.c" ] && [ -f $dir/$stem.cc ] && continue   # x.c vedle x.cc - jen jeden
      mkdir -p $V/$1/$dir
      $2 $f $V/$1/$dir/$stem > /dev/null 2>&1 || rm -f $V/$1/$dir/$stem.*
   done
   for dir in gram cmm asm
   do
      [ -d $V/$1/$dir ] && find $V/$1/$dir -type f ! -name '*.asm' ! -name '*.bin' -delete
      rmdir $V/$1/$dir 2> /dev/null
   done
}

cmini_check ()   # cmini_check <generator> [dalsi volby cmini ...] - zkusi prelozit zdroje
{                # asm, utils, cmm pomoci _import/cmini.bin (-c => objekty, vlastni assembler).
                 # Hlavicky z naseho projektu (cmm/include, C--) - kontrola kompatibility
                 # jazyka C-- a jeho implementaci Cmm (cmm.bin) a CMini (cmini.bin).
                 # Neexistuje-li cmini.bin, jen varovani.  Uspesne soubory jako .o ve
                 # _output/<generator>/<adresar>/, pri chybe log <jmeno>.log a hlaska na vystup.
   CMINI=$TOP/_import/cmini.bin
   if [ ! -x $CMINI ]
   then echo "  varovani: _import/cmini.bin neexistuje - preklad vynechan"; return 0
   fi
   g=$1; shift
   flags="-I $TOP/cmm/include -I $TOP/cmm -I $TOP/utils -I $TOP/cminirt -I $TOP/asm -D PYTHON_GRM -D __CMINI__ $*"
   # bez pasm.c (hlavni program)
   files=$(ls $TOP/asm/*.c | grep -v '/pasm\.c$')
   files="$files $(ls $TOP/utils/*.cc) $(ls $TOP/cmm/*.cc)"
   for f in cmm/cmm_parser.cpp cmm/cmm_product.cpp     # vygenerovane z cmm.g (make parser)
   do if [ -f $TOP/$f ]; then files="$files $TOP/$f"
      else echo "  varovani: chybi $TOP/$f (make parser)"
      fi
   done
   ok=0; all=0
   for f in $files
   do
      all=$((all+1))
      d=$V/$g/${f#$TOP/}; d=${d%/*}
      b=$(basename $f); b=${b%.*}
      mkdir -p $d
      if $CMINI $flags -c $d/$b.o $f > $d/$b.log 2>&1
      then ok=$((ok+1)); rm -f $d/$b.log
      else rm -f $d/$b.o
           echo "  cmini: $f: $(grep -m1 -i error $d/$b.log | cut -c1-160)"
      fi
   done
   if [ $ok = $all ]; then echo "  cmini: prelozeno vse ($all zdroju)"
   else echo "  cmini: prelozeno $ok z $all zdroju (logy chyb ve $V/$g)"
   fi
}
