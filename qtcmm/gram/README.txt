GRAM - parser generator upraveny pro preklad prekladacem cparser
================================================================

Zdroj:  /abc/gibbon/src/gram (= ../orig/gram) a /abc/gibbon/src/utils
Cil:    rozbehnout parser generator prelozeny prekladacem cparser (instr.cc),
        ne obecny prekladac C++ - zdrojovy text se upravi tam, kde je to
        jednodussi nez rozsirovat prekladac

Overeni kazde upravy:
   make test-cp  preklad prekladacem cparser (gram-cp.bin), stejne testy
   make test-cpm preklad cparserem po souborech (objekty, PUBLIC / EXTRN)
                 a slinkovani (gram-cpm.bin), stejne testy
   make test-p   vypis -p (cparser) prelozeny g++ (gram-p.bin), stejne testy
   make test     preklad g++ (gram.bin), ../cmm/cmm.g a ../pas/pas.g -
                 gramatiky projdou bez chyby
   Vzor testu (2026-11-04): tests/run.sh PROGRAM porovna vystupy PROGRAMu
                 s vystupy gram.bin (GRAM_REF=...) vytvorenymi pri kazdem
                 spusteni - tests/_expected se uz neuklada (gramatiky i gram
                 se meni, vzory by zastaraly; puvodni vzory z /abc/gibbon/src
                 neodpovidaji upravene cmm.g); vystupy v ../_build/gram/tests
                 (tests/cmm, tests/pas a tests/ref/... = gram.bin)

Pokryti kodu pri prekladu cmm.g a pas.g (gcov):
   nepouzite (vynechano):  tohtml, tolout, treecode, visitor, htmlio,
                           memstream, memext, conv.cc, compile_gram
   envio.cc 25 %, textio.cc 44 %, str.cc 34 %, inf.cc 42 %,
   gram_code.cc 71 %, grammar.cc 68 %, parsing.cc 80 %, product.cc 79 %,
   gram_decl.cc 66 %, gram_parser.cc 77 %, gram_data.cc 43 %

Upravy zatim:
   - grammar.cc: bez treecode, visitor, tohtml, tolout
     (tree_code, visitor_name => chyba "not supported (cparser)")
   - product.cc: bez memstream.h
   - krok 1 (sablony) - hotovo:
       sequence.h, dictionary.h, collection.h: makra, ktera vytvori
       konkretni tridu (preprocesor lexer.c umi makra s parametry a ##)
         DECLARE_SEQUENCE (Jmeno, Data)              pole, new Data [n]
         DECLARE_DICTIONARY (Jmeno, Klic, Data, Prazdna_hodnota)
                                                     binarni strom, new Uzel
         DECLARE_COLLECTION (Jmeno, Klic)            slovnik Klic => bool
       tridy: StringSequence, StringCollection, StringDictionary (hlavicky
       utils), ostatni u typu prvku - grammar.h (GramGroupSeq, GrmRuleDict,
       GramSymbolDict, ...), gram_code.h (TypeKindDict, ClassCollection),
       product.h (ListCollection, ListSeq), gram_lexer.h (GramTokenDict),
       textio.cc (FileNameDictionary, FileNumberDictionary)
       queue.h vypusten (Queue jen v nepouzitych typedef RuleList,
       AlternativeList)
       conv.h + conv.cc: misto NumToStr / StrToNum / NumToHex konkretni
       funkce LongToStr, ULongToStr, DoubleToStr, StrToLong, StrToULong,
       StrToUInt, StrToDouble (cela cisla bez istringstream - stejne
       chovani: znamenko, 0x, preteceni, bez mezer; overeno proti
       puvodnim sablonam), IntToStr a StrToInt zustaly
       od prekladace bude potreba: new T [n], delete [] (muze nic nedelat),
       indexovani retezce txt[i], snprintf a strtod z glibc

   - opravy chyb puvodniho kodu (nalezeno pod ASan / valgrind):
       grammar.h GramConfig::setup: chybelo notes = false (seznam
       inicializaci v konstruktoru je v #if 0 - polozka zustavala
       neinicializovana, vystupy byly spravne jen diky vynulovane halde)
       parsing.cc GramSet::~GramSet: delete table => delete [] table
     pod ASan i valgrind (--malloc-fill) nyni bez chyb a se stejnymi vystupy

   - krok 2 (pretezovani funkci) - hotovo:
       pretizeni nalezena z AST (clang++ -Xclang -ast-dump), volani
       podle skutecne zvolene varianty (u gram_error docasne pretizeni
       = delete, aby kazde volani s GrmNonterminal * hlasilo chybu)
         str.h   hasPrefix, removePrefix, hasWordPrefix, removeWordPrefix,
                 hasSuffix, removeSuffix (s, char) => ...Char (s, char)
         conv.h  StrToInt, StrToBool, StrToEnum, StrToBits vracejici bool
                 => StrToIntOk, StrToBoolOk, StrToEnumOk, StrToBitsOk
                 (verze s parametrem ok zustaly)
         grammar.h  gram_error (msg)  zustalo,
                    gram_error (msg, GrmBasic *)       => gram_error_item,
                    gram_error (msg, GrmTerminal *)    => gram_error_terminal
                                                          (nepouzito),
                    gram_error (msg, GrmNonterminal *) => gram_error_nonterminal
         textio.h   TextInput::isIdent (), isName (), isSeparator ()
                    => isIdentToken (), isNameToken (), isSeparatorToken ()
                    (verze s parametrem zustaly), RewindInput::stop ()
                    => stopUnexpected ()
       str.cc: trim, trimLeft, trimRight, trimLines - parametr const string
       jako v str.h (nebylo pretizeni, jen sjednoceni)
       retezce generovaneho kodu (parsing.cc, ...) se nemenily
       implicitni hodnoty parametru (asi 40 deklaraci, napr. gram_decl.h:
       bool no_params = false) - doplneno do cparser (README.txt, kap. 17:
       prototypy funkci, prevzeti implicitnich hodnot z deklarace do
       definice, vyctove konstanty v instr.cc); skryvani jmen metod
       v odvozene tride (C++) - LookupMember hleda nejdriv ve tride,
       potom v bazi, coz odpovida

   - krok 3 (iostream, fstream) - hotovo, pouze stdio:
       textio.h/.cc CharInput: misto istream * - FILE * inpFile (open,
         fopen "rb", fread) nebo retezec inpText (openString, memcpy);
         closeInput () zavre soubor (i pri opakovanem open, puvodne zustal
         otevreny); openStream (istream &) vypusteno (nepouzito)
       TextStorage::write: fopen "wb", fwrite, fclose (chyba zapisu i pri
         fclose); TextStorage::compare: bez seekg / tellg - cte soubor po
         blocich a nakonec overi, ze za textem nic neni (stejny vysledek
         jako puvodni porovnani delky a obsahu)
       envio.cc FileExists: fopen / fclose
       inf.h/.cc: err_put (txt), err_putln (txt) - fputs na stderr misto
         cerr (show_position, nepovinne trasovani USE_TRACE, USE_BFD,
         USE_STACKTRACE)
       gram_main.cc usage: err_putln
       ioexception.h int_to_str: IntToStr misto ostringstream
         (+ oprava location (): stredník navic zahodil cislo sloupce;
         location () se nepouziva)
       vypusteno #include <iostream>, <fstream>, <sstream> (grammar.cc,
         gram_code.cc, product.cc - cout jen v komentarich)
       v binarce zadne symboly cerr, cout, ifstream, ostringstream, ...
       overeno i: chybejici vstupni soubor, chyba v gramatice,
         nezapisovatelny vystupni adresar, opakovany beh (compare =>
         nezmenene soubory se neprepisuji)
       od prekladace / behove knihovny bude potreba: typ FILE (staci
         nedefinovana struktura), fopen, fclose, fread, fwrite, fputs,
         memcpy, memcmp a globalni promenna stderr z glibc (extern)
       pozn.: chybova zprava se vypisovala dvakrat (message () ji vypise
         a vyhodi vyjimku, main ji v catch vypise znovu) - opraveno
         v kroku 4

   - krok 4 (vyjimky) - hotovo, setjmp / longjmp:
       vyjimky zachytaval jen main (try / catch v parsing.cc je text
       generovaneho kodu nebo #if 0), kazda vyjimka tedy koncila program
       inf.h/.cc: jmp_buf error_jump, bool error_jump_ready,
         last_error_msg, last_error_file_name, last_error_line,
         last_error_column, last_error_shown;
         raise_error (msg, file, line, column, shown) - ulozi udaje a skoci
         longjmp do main (bez bodu navratu: vypis a exit (1))
       volani raise_error misto throw: throw_message (error, abort),
         MixedInput::message pri noMessages > 0 (zapina jen generovany
         parser - saveTrace; gram sam ne), signalove handlery (USE_TRACE)
       gram_main.cc: setjmp misto try / catch
       ioexception.h vypusten (IOException, IOErrorException, ...)
       chybova zprava se uz vypisuje jen jednou (shown == true =>
         main ji nevypisuje znovu); chyby std::string / new (out_of_range,
         bad_alloc) uz nejsou zachyceny v main - program skonci pres abort
       overeno: preklad g++ -fno-exceptions + make test, chybove stavy
         (bez argumentu, chybejici soubor, chyba v gramatice,
         nezapisovatelny adresar) - zprava jednou, navratovy kod 1
       od prekladace / behove knihovny bude potreba: jmp_buf (pole -
         staci napr. long [25], glibc 200 bajtu), setjmp (v glibc makro
         => _setjmp), longjmp, exit

   - kroky 5 a 6 - hotovo: gram se preklada prekladacem cparser
       (make test-cp, vystupy shodne se vzory; podrobne README.txt v cparser,
       kapitola 18 - co bylo doplneno do prekladace)
       gram_all.cc - vsechny *.cc jako jeden celek (cparser preklada jeden
       soubor; g++ ho nepouziva)
       upravy zdroju (vetsinou #ifndef __CPARSER__, chovani pro g++ stejne):
         inf.h/.cc     abort (msg, ...) => abort_msg (pretizeni abort () z C),
                       volani message_hook (ukazatel na funkci, gram ho
                       nenastavuje) jen pro g++
         str.h/.cc     charToStr, charsToStr bez string (1, c) a string (c),
                       bufToStr (buf, len) misto string (buf, len) / append
         conv.cc       DoubleToStr, StrToDouble jen pro g++ (floating point)
         textio.h/.cc  readFloat, readDouble, putFloat, putDouble jen pro g++;
                       result.append (buf, len) => result += bufToStr (...),
                       reserve jen pro g++
         gram_code.cc  dynamic_cast (jen kontrola v assert) jen pro g++,
                       'or' => ||
         product.cc    preklep  entry_item + + "->"  (unarni plus) => +
       vse ostatni (sablony, pretezovani, iostream, vyjimky, ...) viz kroky
       1 - 4; jmenne prostory: OPEN_NAMESPACE je prazdne (USE_NAMESPACE neni),
       using namespace std a <string> preprocesor / prekladac ignoruje

   - vypis -p celeho gram je platne C++ (make test-p: gram-p.cpp =>
       g++ => gram-p.bin, stejne vystupy); popis v README.txt v cparser,
       kapitola 18

   - destruktory: cparser je vola (README.txt v cparser, kapitola 19),
       vystupy beze zmeny

   - floating point: cparser ho uz umi (README.txt v cparser, kapitola 20),
       podminky #ifndef __CPARSER__ u DoubleToStr, StrToDouble, readFloat,
       readDouble, putFloat, putDouble odstraneny

   - Sequence a Dictionary jsou vestavene typy cparseru (README.txt
       v cparser, kapitola 22): makra DECLARE_SEQUENCE, DECLARE_DICTIONARY,
       DECLARE_COLLECTION nahrazena zapisem  Sequence <T>,  Dictionary <K, V>
       (jako puvodni sablony z utils); Collection <K> = Dictionary <K, bool>
       (add (k) => store (k, true)); sequence.h, dictionary.h, collection.h
       jen typedef StringSequence, StringDictionary, StringCollection
       a pro g++ ../cmini/ownheaders/containers.h

   - dynamic_cast a ukazatele na funkce: cparser je umi (README.txt
       v cparser, kapitoly 21 a 23) - podminky #ifndef __CPARSER__
       u dynamic_cast <TextItem *> (gram_code.cc) a message_hook (inf.cc)
       odstraneny; take reserve (textio.cc) a bufToStr (str.cc) - cparser
       umi string (p, n) a reserve: zdrojovy text gram uz nema zadnou
       podminku __CPARSER__

Plan (postupne, po kazdem kroku make test):
   1. sablony z utils (str.h, conv.h, dictionary.h, sequence.h,
      collection.h) prepsat na konkretni tridy - hotovo
   2. pretezovani funkci - prejmenovani ve zdrojovem textu - hotovo
   3. vstupy a vystupy (iostream, fstream) - C rutiny (stdio);
      v behove knihovne instr.cc pak fopen, fgetc, fputs, ... - hotovo
   4. vyjimky - jedine throw (funkce error) => setjmp / longjmp - hotovo
   5. jmenne prostory, static_cast, friend, ... - upravit zdroj - hotovo
   6. preklad prekladacem cparser (lexer.c kvuli #include, instr.cc),
      doplnit do prekladace jen to, co je opravdu potreba - hotovo
      (make test-cp)

Samopreklad cmm (2026-11-05): str.cc, textio.cc - char (n) => (char) n (cmm nezna
funkcni pretypovani vestavenych typu); utils (conv, str, inf, textio, envio) prelozi
take cmm.bin --c (cmm/cmm-self.sh).  make test-all beze zmeny.

textio (2026-11-05, tridy C++ v cmm/c2c-cpp.cc): TextOutput::textLength, insertText
(vlozeni textu na drivejsi pozici - deklarace docasnych objektu pred vypsany prikaz),
cutText; TextStorage::cut_from.  Oprava: TextStorage::put_chars nepricital byte_count
(length () neodpovidala textu - nepouzivalo se).  make test-all beze zmeny.

product.cc (2026-11-15, ../README.txt kapitola 96): podminka vypisu volitelne skupiny.
Povinna vnorena skupina ( a <set x = true> | b <set y = true> ), jejiz kazda alternativa
ma podminku, nove prispiva do podminky obklopujici alternativy (x || y) - review_alt_item.
Driv ( '=' ( pure_value:number <set a_pure = true> | "delete" <set a_delete = true> |
"default" <set a_default = true> ) )? vypisoval '=' vzdy (send ("=") mimo if).
Ve vystupu cmm_product.cpp se zmenil jen tento vypis (constructor_declaration).


#line N "soubor" (2026-11-16, ../README.txt kap. 107): envio.cc lineDirective - dalsi radek je
radek N souboru (cmm.bin predzpracuje prekladovou jednotku se sablonami z hlavicek do jednoho
textu a puvodni pozice zachova pres #line).
