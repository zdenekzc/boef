# Jazyk C--

C-- je podmnožina C++ (s několika rozšířeními), kterou překládá `cmm/cmm.bin`.
Program v C-- je zároveň platný program v C++: stejný zdroják lze přeložit `g++`
a výstupy porovnat (tak fungují testy v `tests/examples/`).

Gramatika je v `cmm/cmm.g`, parser z ní generuje `grm/` (Python) do
`cmm/cmm_parser.cpp`. Sémantika a úpravy programu jsou v `cmm/comp.cc` a
`cmm/cmm-classes.cc`, generátor kódu x86-64 v `cmm/instr-pasm.cc` (seznam
instrukcí pro assembler `asm/`). Běhová knihovna je `cminirt/cminirt.c`.

Vše níže je ověřené překladem `cmm.bin --pasm` a spuštěním (Linux x86-64).

## Překlad a spuštění

```sh
make                                          # asm, utils, cmm => cmm/cmm.bin
sh cmm/run-cmm.sh pasm tests/examples/btree.cc
```

`run-cmm.sh` udělá totéž co ruční postup:

```sh
cmm/cmm.bin --pasm _output/examples/btree.asm tests/examples/btree.cc   # => .asm, .o, .lst
gcc -no-pie _output/examples/btree.o cminirt/cminirt.c -o btree.bin -lm
./btree.bin
```

V IDE (`view/view.py`) je to **Project / Run with C--** (F9).

Program může mít více souborů: každý se přeloží `cmm.bin --pasm` zvlášť a objekty
se slinkují `gcc` (deklarace `extern`, prototypy funkcí). `main (int argc, char * argv [])`
i návratový kód fungují jako v C.

Důležité volby `cmm.bin`:

| volba | význam |
|---|---|
| `--pasm SOUBOR.asm` | překlad do x86-64 (`.asm`, objekt `.o`, výpis `.lst`) |
| `-I ADRESÁŘ`, `-D JMÉNO[=HODNOTA]` | adresář pro `#include`, makro preprocesoru |
| `--wide-int` | mezivýsledky `int` 64bitově (jinak přetečení jako v C) |
| `--dump-decl`, `--dump-ast`, `--dump-out SOUBOR` | výpis deklarací a AST (záložky Classes a Tree v IDE) |
| `--c2py SOUBOR.py` | převod do Pythonu (experiment) |

## Preprocesor a hlavičky

- `#include`, `#define` (i makra s parametry), `#ifdef`, `#ifndef`, `#if`, `#else`, `#endif`.
- Systémové hlavičky se hledají v `cmm/include/` (vedle `cmm.bin`): `stdio.h`, `stdlib.h`,
  `string.h`, `math.h`, `ctype.h`, `limits.h`, `stdint.h`, `setjmp.h`, `time.h`, `unistd.h`,
  `string`, varianty `cstdio`, `cstring`, ... Jsou to jen deklarace; funkce jsou v libc
  a v `cminirt.c`.
- Nenalezená systémová hlavička (např. `<iostream>`) se tiše ignoruje, takže zdroják může
  mít stejné `#include` jako pro `g++`. `using namespace std;` je povoleno.
- `cmm/include/cmm.h` se vkládá před každý vstup (vestavěné typy `Sequence`, `Dictionary`).

## Typy

- Celá čísla: `char`, `short`, `int`, `long`, `long long`, `unsigned` (i samotné),
  `signed`, `bool`; literály `0x...`, přípony `u`, `L`, `LL`, `ULL`. `int` je 32bitový,
  `long` a ukazatele 64bitové, přetečení jako v C.
- Plovoucí čárka: `float`, `double` (SSE2), literály `2.5`, `1.5f`.
- `void`, `const`, `constexpr` (jako `const`; i velikost pole `int a [N * 2]`).
- `typedef`, `enum` (i s hodnotami, čárka za poslední položkou), `enum class` /
  `enum struct` s podkladovým typem (`enum class Mode : unsigned char { Off, On };`,
  položky jen kvalifikovaně `Mode::On`).
- Ukazatele, reference (`int & r = x;`, parametry `T &`, `const T &`, funkce vracející
  referenci), pole (i vícerozměrná), ukazatele na funkce (`int (* f) (int)`).
- `struct`, `class`, `union`, bitová pole (`int a : 3;`).
- `nullptr`, `NULL`, `sizeof`.
- `auto` s inicializací: typ výrazu (`auto d = 2.5;`, `auto & r = x;`, `auto * p = &x;`,
  `const auto k = ...;`, `for (auto i = 0; ...)`).

## Výrazy a příkazy

- Všechny operátory C: aritmetika, `%`, bitové operace, posuny, logické `&& || !`,
  porovnání, přiřazení včetně složených (`+=`, `<<=`, ...), `++` a `--` (prefix i postfix),
  `?:`, ukazatelová aritmetika (`p + 1`, `p - a`), `&x`, `*p`, `p->x`, `a [i]`.
- Přetypování: `(int) d`, funkční zápis `int (d)`, `double (i)`, `static_cast <T> (x)`,
  `reinterpret_cast <T> (x)`, `dynamic_cast <T *> (p)` (viz Třídy).
- `if`, `else`, `while`, `do ... while`, `for`, `switch` / `case` / `default`, `break`,
  `continue`, `return`, `goto` a návěští.
- Deklarace v podmínce: `if (int z = f (3)) ...` (i v `while`, `switch`).
- Inicializace: `int a [4] = { 1, 2, 3, 4 };`, `P p = { 1, 2 };`, `P a [2] = { { 1, 2 }, { 3, 4 } };`.
- `static` lokální proměnné, globální proměnné s inicializací (i voláním funkce,
  objekty `P g = P (1, 2);`, `P g = mk ();`).
- `new T`, `new T [n]`, `delete p`, `delete [] p`; také `malloc` / `free`.

## Funkce

- Prototypy, implicitní hodnoty parametrů (`int f (int a, int b = 5)`).
- Přetížené funkce a metody (výběr podle počtu a typu argumentů).
- `extern "C"` (i blok `extern "C" { ... }`), `inline`, `static`.
- Volání funkcí libc s proměnným počtem argumentů (`printf`, `fprintf`, `snprintf`, ...).
- Prostory jmen: `namespace Geo { ... }`, vnořené, `Geo::area (2, 3)`, `using namespace`.

## Třídy

```cpp
class Shape {
public:
   string name;
   static int count;
   Shape (string n) : name (n) { count ++; }
   virtual ~Shape () { }
   virtual double area () { return 0; }
protected:
   int hidden = 1;               // inicializace položky ve třídě
};

class Rect : public Shape {
   double w, h;
public:
   Rect (double a, double b) : Shape ("rect"), w (a), h (b) { }
   double area () override { return w * h; }
};
```

- `public`, `protected`, `private`, `friend`, `this`, statické položky a metody,
  `const` metody, `typedef` ve třídě, vnořené třídy (`O::I`).
- Konstruktory s inicializačním seznamem, přetížené konstruktory, kopírovací
  konstruktor `T (const T &)`, `operator =`, destruktory (volají se na konci bloku,
  při `delete` a při výjimce), dočasné objekty `T (args)`.
- Struktura bez konstruktoru s argumenty: `P p (1, 2);`, `P (1, 2)`, `P { 1, 2 }`
  (položky v pořadí, jako `P p = { 1, 2 };`).
- Jednoduchá dědičnost (další báze jen prázdné, jinak chyba překladu), volání metody báze `Base::f ()`, virtuální metody, `override`,
  abstraktní metody `= 0`, virtuální destruktor.
- `dynamic_cast <T *> (p)` (neúspěch => `nullptr`).
- Přetížené operátory: `+ - * / % == != < > <= >= & | ^ << >> += -= *= /= %=`, unární
  `- + ! ~`, `++` a `--`, `[]`, `=`; jako metoda i jako funkce mimo třídu; `()` jen
  jako metoda (`f (a, b)` pro objekt `f`).
- Konverzní operátory `operator int ()`.
- Objekty hodnotou: lokální proměnné, položky, parametry a návratové hodnoty
  (`P mk (int a)`, `double g (P p)`).

## Šablony

Šablony tříd a funkcí se před překladem rozvinou v textu programu (`Box <int>` =>
`Box_int`), vznikají jen použité metody.

```cpp
template <class T> class Box { public: T v; Box (T x) : v (x) { } T get () { return v; } };
template <class T> T maxi (T a, T b) { return a > b ? a : b; }
template <class T, int N> class Arr { public: T a [N]; int size () { return N; } };
template <class T> void St <T>::push (T x) { ... }     // metoda mimo třídu

Box <int> b (7);   Box <string> s ("hi");   maxi (3, 9);   maxi <double> (1, 2.5);
```

Typy argumentů funkční šablony se odvodí z volání. Parametry mohou být typové
(`class` / `typename`) i hodnotové (`int N`).

## Vestavěné typy

### std::string

```cpp
#include <string>
using namespace std;
string s = "abc";   s += 'd';   s = s + "ef";
s.c_str ()  s.length ()  s.size ()  s.empty ()  s [i]  s.substr (1, 3)  s.find ("ll")
s == "abc"  s < t   to_string (42)
```

Operandem může být `string`, řetězcová konstanta, `char *` i znak. Parametry `string`,
`const string &`, `string &`, návratový typ, položky, globální proměnné. Řetězce mají
počítání referencí (`cminirt.c`).

### Sequence <T> a Dictionary <K, V>

Kontejnery zabudované do jazyka (deklarace v `cmm/include/cmm.h`, implementace v
`cminirt.c`). Pro `g++` je třeba vlastní šablona se stejnými metodami.

```cpp
Sequence <int> q;   q.add (3);   q [0] = 5;   q.get (i);   q.size ();
for (int x : q) ...          for (int & x : q) x = 0;

Dictionary <string, int> d;  d.store ("a", 1);   d ["b"] = 2;   d.get ("a");   d.contains ("c");
```

- `Sequence`: `add`, `push`, `insertFirst`, `get`, `change`, `contains`, `last`, `top`, `pop`,
  `clear`, `size`, `empty`, `s [i]`. Index mimo rozsah => „Assertion failed in function
  Sequence (index out of range)“ a `abort`.
- `Dictionary`: `store`, `get` (chybějící klíč => nulová hodnota, nic se nevloží),
  `contains`, `clear`, `size`, `empty`, `d [k]` (chybějící klíč se vloží jako u `std::map`).
  Klíč: celé číslo, `char`, `bool`, výčet, ukazatel, `string`.
- Prvky: čísla, ukazatele, výčty, `bool`, `string`, struktury hodnotou.
- `for (T x : s)` funguje jen nad `Sequence` (ne nad polem).

### cout, cerr, endl

`cout << "x = " << x << endl;` a `cerr << ...` se přeloží na `printf` / `dprintf`.
Vstup `cin >> x` není (použijte `scanf`, `fgets`).

## Výjimky

```cpp
struct Err { int code; };
try { Err e; e.code = 5; throw e; }
catch (Err & e) { printf ("%d\n", e.code); }
try { throw Err { 7 }; }                // i docasny objekt
catch (Err e) { printf ("%d\n", e.code); }
catch (...) { }
throw;                                  // v obsluze: znovu vyhodit
```

`throw` hodnoty libovolného typu, `catch` podle typu i báze třídy, `catch (...)`.
Destruktory lokálních objektů mezi `throw` a `catch` se zavolají. Neobsloužená výjimka
skončí jako u `g++`: „terminate called after throwing an instance of 'int'“ a `abort`.
Výjimky se přepíší na `setjmp` / `longjmp` (`cminirt.c`).

## Co C-- neumí

Ověřeno na současném `cmm.bin`. Nepodporované konstrukce ohlásí chybu překladu.

| konstrukce | chování |
|---|---|
| lambda `[] (int x) { ... }` | chyba překladu |
| `std::vector`, `std::map` a další šablony knihovny | chyba překladu (místo nich `Sequence`, `Dictionary`) |
| `cin >> x` | chyba překladu „Unknown variable cin“ |
| vlastní funkce s `...` (`va_start`, `va_arg`) | nepřeloží se nebo nejde slinkovat |
| `for (int x : pole)` | jen nad `Sequence` |
| inicializace složenými závorkami `T x { 9 };` | chyba překladu (`T x = { 9 };` funguje) |
| vícenásobná dědičnost (druhá báze s položkami nebo virtuálními metodami) | chyba překladu „Multiple inheritance is not supported“ |
| `new P (1, 2)` pro strukturu bez konstruktoru | chyba překladu (`P * p = new P; ...`) |
| `static P s = mk ();` (statický objekt z výrazu) | chyba překladu (`static P s = P (1, 2);` funguje) |
| volání objektu třídy bez `operator ()` | chyba překladu „Call of object without operator ()“ |
| `--plain-containers` | chybí `cmm/lib/cmm-containers.h` |

## Příklady

`tests/examples/*.cc` jsou programy v C-- s očekávanými výstupy v `tests/examples/expected`.
Přehled konstrukcí ze zdrojů překladače je v `tests/examples/cmmfeat.cc`. Testy:

```sh
make test-cmm     # příklady přes pasm a samopřeklad cmm (pevný bod)
```

Překladač C-- přeloží sám sebe (`cmm/cmm-self.sh`): zdroje `cmm/` jsou tedy také
napsané v C--.
