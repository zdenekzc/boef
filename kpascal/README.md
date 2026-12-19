# kpascal — jazyková podpora Pascalu pro KDevelop

`kpascal` je KDevelop plugin pro KF6/Qt6 podobný `klanguage`. Parser se generuje z `parsing/pas.g` - gramatiky Pascalu (Delphi / Object Pascal) `/abc/grm/lang/pas.g` s volbami pluginu (dříve zjednodušená podmnožina `minipas.g`, 2026-12-19 nahrazena). Strom má třídy a položky `pas.g` (`TUnitModule`, `TTypeDecl`, `TClassType`, `TProcDecl`, `TIdentExpr` ...), stejné jako parser a sémantika `/abc/grm/lang/pascal/view` (`passem.pas`) a starý převodník `/abc/gibbon/conv/pro`.

## Aktuální rozsah

- Celá gramatika `pas.g`: moduly `program`, `unit`, `library`, `uses ... in 'soubor.pas'`; `label`, `const` (i typované a konstanty záznamů), `type`, `var`.
- Typy: aliasy, výčty, intervaly `1..10`, `string[n]`, `array`, `set of`, `file of`, ukazatele `^T`, `record` (i `packed`), `class` (předek, rozhraní, sekce viditelnosti, pole, metody `virtual` / `dynamic` / `override` / `abstract`, `class procedure`, `constructor` / `destructor`, vlastnosti `property ... read ... write ... default`), `interface`, `class of T`, procedurální typy `procedure ... of object`.
- Procedury a funkce: parametry `var` / `const` / `out` s výchozí hodnotou, `forward`, `external`, `inline`, lokální deklarace, kvalifikovaná jména `TFoo.Bar`.
- Příkazy: `begin`–`end`, přiřazení, volání, `if`, `case ... else`, `while`, `repeat`, `for ... to / downto`, `with`, `goto` a návěští, `raise`, `try ... except on E: T do ... / finally`.
- Výrazy: všechny operátory Pascalu (`div`, `mod`, `shl`, `shr`, `xor`, `in`, `is`, `as`, `@`, `^`), množiny `[1, 3..5]`, `inherited`, `nil`, `^M`.
- Lexer (`../utils`, `pascal...` volby EnvInput): komentáře `//`, `{ }`, `(* *)`, `$FF`, `1..5`, řetězce `'it''s'#13#10`, podmíněný překlad `{$IFDEF} {$IFNDEF} {$ELSE} {$ENDIF} {$DEFINE} {$UNDEF}` (`FPC` je definováno), klíčová slova bez ohledu na velikost písmen.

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
- Záznamy, rozhraní a vlastnosti jsou v DUChain (kontext, členy), použití členů (`a.b`, `with`) se zatím nenavazují - typová analýza (`passem.pas` z grm, `exprevl` převodníku) chybí.
- Omezení gramatiky `pas.g`: slova direktiv (`read`, `write`, `default`, `pascal`, `cdecl` ...) nejsou identifikátory (`F.Read (...)`, proměnná `pascal`), direktiva `inline` u metody třídy, tečkovaná jména jednotek (`Generics.Collections`). Zdroje `/abc/gibbon/conv/pro` (převodník, 15 000 řádků) a `/abc/grm/lang/pascal/view/tests` projdou celé.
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

- `parsing/pas.g` — gramatika (z `/abc/grm/lang/pas.g`) a volby generátoru grm.
- `parsing/pas_lexer_impl.cc` — překlad tokenů EnvInput na symboly gramatiky (case-insensitive klíčová slova se zachováním identifikátorů).
- `parsing/astutils.h` — jména uzlů a typů (`TFoo.Bar`, `array of T` ...).
- `parsing/parser.cc` — izolace chyb parseru a diagnostika.
- `parsing/visitor.cc` — průchod AST.
- `parsing/contextbuilder.cc` — kontexty modulů, tříd, rozhraní, záznamů, výčtů a funkcí.
- `parsing/declarationbuilder.cc` — deklarace a typy (pole, vlastnosti, parametry, metody s viditelností).
- `parsing/usebuilder.cc` — reference v příkazech a výrazech (`TIdentExpr` přes generované `subitems`).
- `languagesupport.cc`, `parsejob.cc` — napojení na KDevelop.
