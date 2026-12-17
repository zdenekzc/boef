# kpascal — jazyková podpora MiniPas pro KDevelop

`kpascal` je KDevelop plugin pro KF6/Qt6 podobný `klanguage`. Parser se generuje z `parsing/minipas.g`, zjednodušené podmnožiny `/abc/grm/lang/pas.g` a `/abc/gibbon/src/pas/pas.g`.

## Aktuální rozsah

- Moduly `program`, `unit` a `library`; `uses` včetně `in 'soubor.pas'`.
- Deklarace `const`, `type`, `var`, aliasy typů, výčty a jejich hodnoty.
- Třídy, pole, metody, dědičnost a sekce `private`/`protected`/`public`/`published`.
- Funkce a procedury, parametry včetně `var`/`const`/`out`, lokální deklarace a kvalifikovaná jména metod.
- Výrazy s identifikátory, čísly, řetězci, `nil`, `true`/`false`, voláním, indexem, polem, unárními a binárními operacemi.
- Příkazy `begin`–`end`, přiřazení, volání, `if`–`then`–`else`, `while` a `for` (`to`/`downto`).
- Pascal komentáře `//`, `{ ... }`, `(* ... *)`, řetězce a čísla včetně `$FF`.

KDevelop integrace:

- syntaktická diagnostika v panelu Problems,
- DUChain kontexty a deklarace, navigace a tooltipy,
- reference identifikátorů s case-insensitive hledáním,
- sémantické i Kate zvýraznění,
- doplňování viditelných deklarací a klíčových slov,
- přípony `.pas`, `.pp`, `.p` a `.lpr`.

### Grafická záložka Pascal Classes

Záložka v dolním panelu používá grafická primitiva přenesená z `/abc/gibbon/src/kview` (`QGraphicsScene`, `Area`, `Source`, `Target` a `Connection`).

- Zobrazuje třídy z aktivního dokumentu, jejich pole a metody s parametry a návratovými typy.
- Dědičnost vykresluje jako spoj mezi třídami, spoje se obnovují při posouvání boxů.
- Po dokončení ParseJob se automaticky obnoví.
- Dvojklik na třídu, pole nebo metodu otevře odpovídající deklaraci ve zdroji.

Implementace je v `graph/classview.cc`; původní grafická primitiva jsou v `graph/area.*`.

## Záměrná omezení první verze

- `uses` se zatím nepropojuje s DUChain kontexty ostatních unit.
- Deklarace v `interface` a odpovídající implementace nejsou sloučeny do jednoho symbolu.
- Členy ve složených výrazech se navazují pouze při jednoznačném řešení; chybí úplná typová analýza.
- Gramatika zatím neobsahuje records, interfaces, arrays, properties, direktivy metod a další části plného `pas.g`.
- Parser hlásí první syntaktickou chybu, nikoli kompletní zotavení a více chyb najednou.

## Sestavení a spuštění

```sh
make -C kpascal -j4 install
kpascal/start kpascal/tests/program.pas --new-session kpascal-demo
```

Instalace vytvoří lokální `kpascal/_library` s KDevelop pluginem, MIME definicí a Kate syntaxí.

## Testy

```sh
make -C kpascal test-parser  # syntaktické testy bez KDevelop
tests/run-kpascal.sh         # kompletní offscreen integrační test
make test-kpascal            # zapojení parserových testů do hlavního Makefile
```

Integrační test ověřuje moduly, deklarace, výčet, třídu, metody, proměnné, parametry i diagnostiku nevalidního souboru. Před GUI/offscreen testem ukončete ostatní instance KDevelopu. Pro zachování logu použijte `KEEP_KPASCAL_LOG=1`.

## Ladění

- `KPASCAL_DEBUG=1` — vypíše deklarace vytvořené v DUChainu a obnovy grafu tříd.
- `KPASCAL_TOKENS=1` — vypíše tokeny a krátký prefix vstupu parseru.

## Hlavní soubory

- `parsing/minipas.g` — gramatika a AST definice.
- `parsing/minipas_ide_parser.h` — case-insensitive klíčová slova se zachováním identifikátorů.
- `parsing/parser.cc` — izolace chyb parseru a diagnostika.
- `parsing/visitor.cc` — průchod AST.
- `parsing/contextbuilder.cc` — kontexty modulů, tříd, výčtů a funkcí.
- `parsing/declarationbuilder.cc` — deklarace a typy.
- `parsing/usebuilder.cc` — reference v příkazech a výrazech.
- `languagesupport.cc`, `parsejob.cc` — napojení na KDevelop.
