# Návrhy vylepšení klanguage

Návrhy jsou seřazené podle doporučené priority. Vycházejí ze stavu kódu k 16. 12. 2026.

## 1. Odolnost parseru při psaní kódu

- Chyba aktuálně ukončí parsování přes `longjmp` a vytvoří se prázdný AST (`parsing/parser.cc:39-75`). Při nedokončeném řádku tak může zmizet navigace i doplňování.
- Přidat zotavení na `;` nebo `}`, více diagnostik najednou a zachování platných deklarací.
- Opravit sdílené globální `error_jump` a `last_error_*`: při paralelním parsování více souborů mohou kolidovat (`../utils/inf.cc:59-65`).

## 2. Přesnější typy, navigace a reference

- Typy se nyní odvozují hlavně z typové specifikace (`parsing/typebuilder.cc:36-67`). Chybí například plné zpracování deklarátorů, ukazatelů, referencí a odvození `auto`.
- `UseBuilder` vytváří reference jen pro jednoduchá jména a používá první nalezenou deklaraci (`parsing/usebuilder.cc:20-35`, `parsing/usebuilder.cc:49-55`).
- Doplnit překlad `obj.member`, `ptr->member`, `ns::name`, dědičnost a přetížení. To zlepší **Jump to Definition**, **Find Uses**, tooltipy i sémantické zvýraznění.

## 3. Kontextové doplňování místo nabídky všeho

- Nyní se nabízejí všechny dostupné deklarace a prakticky všechna klíčová slova (`completion/context.cc:67-100`).
- Přidat doplňování členů po `.` a `->`, filtraci podle viditelnosti a očekávaného typu, nápovědu parametrů a přetížení.
- Soubor `completion/context.cc` má přes 1100 řádků, ale velká část starého kódu je v `#if 0`. Po náhradě funkční implementací jej výrazně zjednodušit.

## 4. Propojení souborů v rámci projektu

- Parse job vytváří DUChain pro aktuální dokument, ale nezakládá vztahy mezi includovanými soubory (`parsejob.cc:138-176`).
- Doplnit importované kontexty, include závislosti a znovuparsování závislých souborů po změně hlavičky.
- To je podmínka pro spolehlivou navigaci napříč projektem.

## 5. Integrační testy skutečného chování v KDevelopu

- Parserový test ověřuje hlavně, že soubor projde bez chyby (`parsing/test-cmm-parser.cc:38-54`).
- Přidat automatické testy konkrétní deklarace v kurzoru, skoku na definici, seznamu referencí, členského doplňování a diagnostiky neúplného kódu.
- Přidat také test paralelního parsování chybných souborů.
- Jako samostatný krok propojit plugin s `cmm.bin` pro **Build / Run** a zobrazení chyb překladače přímo v editoru.

## 6. Menší technický dluh

- Parser se záměrně po každém parsování neuvolní (`parsing/parser.cc:48-58`). Vlastnictví AST a scope objektů přesunout do parse session nebo společného paměťového úložiště.
- Zapnout a postupně odstraňovat varování místo globálního `-w` (`makefile:69`).
- Vyčistit `#if 0` bloky a sjednotit historické názvy `Easy` a `easy` s `Cmm`.

## Doporučená první etapa

Nejprve opravit vláknovou bezpečnost a zotavování parseru, potom doplnit typy a member-reference. Tyto dvě oblasti odemknou většinu dalších IDE funkcí.

## Ověření aktuálního stavu

- `make test-klanguage` prošel: 51 parserových případů, 24 testů projektových masek a kontrola metadat.
- Celý plugin se úspěšně sestavil přes `make -C klanguage -j4`.
- GUI integrační test `make -C klanguage test-routing` nebyl spuštěn.
