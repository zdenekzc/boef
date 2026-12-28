# PLAN: rozšíření C-- pro GPU (CUDA, OpenCL) a slabé formulace (MFEM)

> Poznámky a plán, 2026-12-28. Vzor: tutoriál násobení matic
> https://cnugteren.github.io/tutorial/pages/page1.html (stránka 10 = kernel 8),
> zdrojáky v `/abc/gibbon/mix/cuda-matrix` (`cuGEMM.cu`, `kernels.cl`, `settings.h`,
> `cl_to_cuda.h`). Druhý vzor: Jacobiho iterace pro rovnici vedení tepla,
> `/abc/gibbon/mix/cuda-owl/Heat_Equation_2D_Jacobi.cu`. Zatím jen návrh, nic není
> naprogramováno.

## TL;DR

- Cíl: příklady jako `myGEMM1` až `myGEMM3` z tutoriálu napsat v C-- bez `cudaMalloc`,
  `cudaMemcpy`, `cudaFree`, bez ručního `k*M + m` a bez předávání rozměrů.
- **Pole:** `float A [K][M]` s dynamickými mezemi na CPU, `gpu float gA [K][M]` na GPU,
  přiřazení `gA = A` a `C = gC` místo alokace a kopírování.
- **Kernel:** funkce označená `__global__` se vypíše do `.cu` a přeloží `nvcc`.
- **Klíčová slova:** kde to jde, stejná jako v CUDA (`__global__`, `__device__`,
  `__shared__`, `__syncthreads ()`, `threadIdx`); vlastní jen `gpu`, `each` a spuštění
  `f [bloky] [vlákna] (...)` místo `<<< >>>`.
- **Dlaždice:** rozdělení na bloky a vlákna píše programátor sám; jazyk dává jen
  vícerozměrné indexování, pole `__shared__` s více rozměry a `globalIdx`.
- **Kernel „pro každý bod“:** `each (j : 1 .. NY-2, i : 1 .. NX-2)` místo ručního dělení
  tam, kde každé vlákno počítá jeden prvek. Vzorec je v programu jednou a stejný kernel
  jde zavolat i na CPU.
- **Stavba:** `cmm` tu slouží jen jako převodník zdrojáku. Načte program do AST, přepíše
  nové konstrukce a vypíše C++ pro `g++` nebo `clang++` a `.cu` pro `nvcc`. Vlastní výstupy
  (`--pasm`, `--basic`, `--c2py`) se pro GPU nepoužívají.
- Na vývojovém stroji není `nvcc` ani OpenCL: tady se ověří vygenerovaný text a hostitelská
  část přeložená `g++` s náhradní knihovnou, skutečný běh kernelu až na stroji s kartou.

---

## Tři cílové příklady

Určeno 2026-12-28. Tyto tři příklady vymezují, co má být hotové; vše ostatní v plánu
jim slouží.

| | příklad | vzor | co z plánu potřebuje |
|---|---|---|---|
| 1 | **Dlaždice:** násobení matic na CUDA a OpenCL | `/abc/gibbon/mix/cuda-matrix` | pole (2.2, 2.3), `__global__`, `__shared__`, `__syncthreads`, spuštění `f [...] [...] (...)` (2.4, 2.5); výstup pro OpenCL |
| 2 | **Parciální diferenciální rovnice** ve 2D (3D) na CPU a GPU | `/abc/gibbon/mix/cuda-owl/Heat_Equation_2D_Jacobi.cu` | kernel `each` (2.6); pro 3D třetí index; podle potřeby okraje z 2.7 |
| 3 | **Rovnice vedení tepla pomocí MFEM**, nejspíše na „rouře s přírubami“ | zápis `problem` z FreeFEM | zápis `problem` a převod na volání MFEM (oddíl 2.8); síť z gmsh |

Společný základ všech tří je etapa 1 (úplný program vypsaný jako C++ včetně `#include`).
Dál jsou příklady na sobě nezávislé:

- příklad 2 jde na CPU celý ověřit na vývojovém stroji, proto je první na řadě,
- příklad 1 a část příkladu 2 pro GPU potřebují stroj s kartou,
- příklad 3 nepoužívá `__global__` ani `each`; GPU v něm zapíná MFEM sám (`Device`).

Stav nástrojů na vývojovém stroji (2026-12-28): `gmsh` 4.7.1, `FreeFem++` a `paraview`
jsou nainstalované; MFEM, `nvcc` a OpenCL (ani `pocl` pro CPU) nejsou.

---

## 1. Záměr

Rozhodnuto v rozhovoru (2026-12-28):

- zjednodušit předávání polí do a z GPU: jedna deklarace pro CPU, jedna s jiným klíčovým
  slovem pro GPU, přiřazení místo alokace a kopírování,
- kernel je funkce označená klíčovým slovem, zkopírovaná do `.cu` a přeložená např. `nvcc`,
- dlaždice: syntaktické zápisy pro pohodlnější práci s poli,
- rozdělení na bloky a vlákna zůstává na programátorovi, jen s pohodlnějšími jmény,
- klíčová slova: kde to bude možné, stejná jako v CUDA,
- cesta 1 (převod ve stromu a běhová knihovna),
- upřesnění: pro GPU se používá `g++` (nebo `clang++`), `nvcc` a další standardní nástroje
  Linuxu; vlastní asm, LLVM IR, c2c a basic se v této situaci nepoužívají. Zdrojáky se
  načtou do AST, transformují a vypíšou jako C++.
- úlohy jako Jacobiho iterace zjednodušit tak, aby byl lépe vidět matematický postup:
  kernel `each` (2.6) jako druhá podoba vedle ručního dělení na bloky a vlákna.

Vše ostatní níže jsou moje návrhy; kde jde o volbu, je označená **(návrh)**.

### Cíle

- `myGEMM1`, `myGEMM2`, `myGEMM3` a pomocný `transpose` z `kernels.cl` zapsané v C--,
  s výsledkem shodným s násobením na CPU.
- Jacobiho iterace z `Heat_Equation_2D_Jacobi.cu` (základní kernel a výpočet na CPU)
  se vzorcem napsaným jednou, s výsledkem shodným na CPU i GPU.
- Hostitelský kód bez jediného volání CUDA API.
- Stejný zdroják kernelu pro CUDA i OpenCL (příklad 1 běží na obou).
- Rovnice vedení tepla na síti z gmsh zapsaná jako `problem` a spočítaná přes MFEM.
- Výstup je čitelné C++, které se dá otevřít, krokovat a upravit běžnými nástroji.

### Mimo rozsah první verze

- Vektorové typy `float2/4/8` (kernely 4, 7 až 10), `__ldg`, `__shfl` (stránka 10).
- Automatické odvození mřížky nebo dlaždic (rozhodnuto: píše programátor).
- Běh kernelu s `__shared__` a `__syncthreads` na CPU bez karty (kernel `each` na CPU běží, viz 2.6).
- Zvláštní zápis pro sousedy ve stencilu a automatická sdílená paměť: verze v1 až v3
  z `Heat_Equation_2D_Jacobi.cu` zůstávají na úrovni `__shared__` a `__syncthreads`.
- Překlad hostitelské části vlastními výstupy `cmm` (`--pasm`, `--basic`, `--c2py`).
- Překlad nepřevedeného zdrojáku přímo `g++` (viz 6.3).

### Čemu se vyhnout

- Nová klíčová slova nesmí rozbít dosavadní zdrojáky. Jména převzatá z CUDA začínají
  `__` a s běžnými identifikátory se nesrazí; `gpu`, `each`, `threadIdx`, `dim3` a slova
  kolem `problem` ale ano. Rozšíření se proto zapíná jen volbou `--gpu` (`--fem`)
  a regrese Qt 4.4.3 (588 OK, 0 FAIL) musí zůstat beze změny.
- Žádné tiché chyby v mezích: neshoda rozměrů při přiřazení polí nebo při spuštění kernelu
  končí hlášením a `abort`, stejně jako index mimo rozsah u `Sequence`.

---

## 2. Jazyk

### 2.1 Příklad: kernel 2 z tutoriálu

```cpp
const int TS = 32;

__global__ void gemm2 (gpu float A [K][M], gpu float B [N][K], gpu float C [N][M])
{
   __shared__ float Asub [TS][TS], Bsub [TS][TS];
   int row = threadIdx.x, col = threadIdx.y;
   int gRow = globalIdx.x, gCol = globalIdx.y;

   float acc = 0;
   for (int t = 0; t < K / TS; t++) {
      Asub [col][row] = A [TS*t + col][gRow];
      Bsub [col][row] = B [gCol][TS*t + row];
      __syncthreads ();
      for (int k = 0; k < TS; k++)
         acc += Asub [k][row] * Bsub [col][k];
      __syncthreads ();
   }
   C [gCol][gRow] = acc;
}

int main ()
{
   int K = 1024, M = 1024, N = 1024;
   float A [K][M], B [N][K], C [N][M];
   gpu float gA [K][M], gB [N][K], gC [N][M];

   // ... naplnění A, B ...
   gA = A;
   gB = B;
   gemm2 [M / TS, N / TS] [TS, TS] (gA, gB, gC);
   C = gC;
}
```

### 2.2 Pole na CPU s dynamickými mezemi

- Lokální proměnná `T a [e1][e2]...`, kde meze nejsou konstanty. Meze se vyhodnotí jednou
  v místě deklarace.
- Paměť je na haldě (matice 1024×1024 se na zásobník nevejdou), uvolní se na konci bloku
  **(návrh)**. Ve výstupu je to šablona `HostArray` (oddíl 4).
- Uložení po řádcích jako v C: `a [i][j]` je prvek `i*e2 + j`. Zápis `A [k][m]` s `A [K][M]`
  tak dává přesně `A[k*M + m]` z tutoriálu.
- Pole s konstantními mezemi se nemění.
- Jako parametr funkce platí stejné pravidlo vázaných mezí jako u kernelu (2.4).

### 2.3 Pole na GPU

- `gpu T g [e1][e2]...;` alokuje paměť zařízení, na konci bloku ji uvolní.
- Na hostiteli se prvky číst ani zapisovat nedají (`g [i][j]` mimo kernel je chyba překladu);
  dovolené jsou jen operace s celým polem:

| zápis | význam | dnes v `cuGEMM.cu` |
|---|---|---|
| `g = a;` | kopie CPU → GPU | `cudaMemcpy (..., cudaMemcpyHostToDevice)` |
| `a = g;` | kopie GPU → CPU (počká na dokončení kernelů) | `cudaDeviceSynchronize`, `cudaMemcpy` |
| `g2 = g1;` | kopie na zařízení | `cudaMemcpy (..., cudaMemcpyDeviceToDevice)` |
| `g = 0;` | vyplnění hodnotou **(návrh)** | `cudaMemset` |
| `a2 = a1;` | kopie na CPU **(návrh, pro souměrnost)** | `memcpy` |

- Obě strany musí mít stejný typ prvku a stejné meze; meze se kontrolují za běhu.
- Typy prvků v první verzi: `float`, `double`, `int`.

### 2.4 Kernel

Klíčová slova jsou stejná jako v CUDA; nové je jen to, co CUDA nemá.

| zápis | původ | význam |
|---|---|---|
| `__global__ void f (...)` | CUDA | kernel; do hostitelského programu se nepřeloží, vypíše se do `.cu` |
| `__device__` | CUDA | pomocná funkce volatelná z kernelu, také jde do `.cu` |
| `__shared__ T s [C1][C2];` | CUDA | sdílená paměť bloku, meze konstantní |
| `__syncthreads ();` | CUDA | synchronizace vláken bloku |
| `threadIdx.x`, `.y`, `.z` | CUDA | index vlákna v bloku |
| `blockIdx.x`, `.y`, `.z` | CUDA | index bloku |
| `blockDim.x`, `.y`, `.z` | CUDA | vláken v bloku |
| `gridDim.x`, `.y`, `.z` | CUDA | počet bloků |
| `globalIdx.x`, `.y`, `.z` | **naše (návrh)** | `blockIdx * blockDim + threadIdx` |
| `gpu T p [X][Y]` | **naše** | pole na zařízení s mezemi (parametr i proměnná) |
| `each (...)` | **naše** | kernel „pro každý bod“ (2.6) |

Pro OpenCL se tatáž jména vypíšou obráceně než v `cl_to_cuda.h`: `__global__` →
`__kernel`, `__shared__` → `__local`, `__syncthreads ()` → `barrier (CLK_LOCAL_MEM_FENCE)`,
`threadIdx.x` → `get_local_id (0)`, `blockIdx.x` → `get_group_id (0)`,
`blockDim.x` → `get_local_size (0)`, `gridDim.x` → `get_num_groups (0)`,
`globalIdx.x` → `get_global_id (0)`.

- Parametry: skaláry hodnotou a pole `gpu T p [X][Y]`.
- **Vázané meze (návrh):** jméno v mezích parametru, které není jinak deklarované, se tím
  zavádí jako `const int` s rozměrem předaného pole (`K`, `M`, `N` v příkladu). Opakované
  jméno znamená, že rozměry musí být stejné; kontroluje se při spuštění. Proto odpadají
  parametry `M, N, K` z tutoriálu.
- Kernel smí použít: své parametry a lokální proměnné, globální `const` s konstantní
  hodnotou (`TS`), funkce `__device__`, matematické funkce. Makra řeší preprocesor ještě
  před převodem. Cokoli jiného (globální proměnné, třídy, `new`, volání obyčejné funkce)
  je chyba překladu.

### 2.5 Spuštění

Rozhodnuto 2026-12-28: místo `<<< >>>` hranaté závorky (na výběr byly i `< >`).

```cpp
f [bx, by] [tx, ty] (argumenty);        // první závorka bloky, druhá vlákna v bloku

dim3 blocks (M / TS, N / TS), threads (TS, TS);
f [blocks] [threads] (argumenty);       // nebo přes proměnné typu dim3
```

- V každé závorce jedna až tři hodnoty, nebo jedna hodnota typu `dim3`.
- Proč `[ ]` a ne `< >`: `f [a, b] [c, d] (x)` je už dnes platný tvar výrazu (index, index,
  volání), takže gramatika se nemění a převod jen pozná, že `f` je kernel. U `< >` by se
  zápis pletl s porovnáním a se šablonami a výraz obsahující `>` nebo `>>` by nešel napsat
  bez závorek.
- `dim3` je na hostiteli vestavěný typ se složkami `x`, `y`, `z` (výchozí 1).
- Volání se vrací hned; počká až `a = g` nebo `cudaDeviceSynchronize ()`.
- Argumenty jsou pole `gpu` a skaláry; rozměry polí se nepředávají (vázané meze).

Co zůstává jinak než v CUDA, a proč: `cudaMalloc`, `cudaMemcpy`, `cudaFree` a ukazatele
na paměť zařízení nahrazují pole `gpu` a přiřazení (to je smysl rozšíření); spuštění
má hranaté závorky místo `<<< >>>`.

### 2.6 Kernel „pro každý bod“ (`each`)

Pro úlohy, kde každé vlákno spočítá jeden prvek a nepotřebuje sdílenou paměť. V souboru
`Heat_Equation_2D_Jacobi.cu` (696 řádků) je matematika jediný řádek,
`T_new[P] = 0.25 * (E + W + N + S)` pro vnitřní body, a je tam napsaná sedmkrát.

```cpp
__global__ void jacobi (gpu float T [NY][NX], gpu float Tnew [NY][NX])
   each (j : 1 .. NY-2, i : 1 .. NX-2)
{
   Tnew [j][i] = 0.25f * (T [j][i+1] + T [j][i-1] + T [j+1][i] + T [j-1][i]);
}

int main ()
{
   const int NX = 32*256, NY = 256, MAX_ITER = 100;
   float T [NY][NX], Told [NY][NX], R [NY][NX];
   for (int j = 0; j < NY; j++) T [j][0] = 1;          // levá stěna
   Told = T;

   gpu float gT [NY][NX], gTold [NY][NX];
   gT = T;  gTold = T;

   for (int k = 0; k < MAX_ITER; k += 2) {             // na GPU
      jacobi [16, 16] (gT, gTold);
      jacobi [16, 16] (gTold, gT);
   }
   R = gT;

   for (int k = 0; k < MAX_ITER; k += 2) {             // tentýž vzorec na CPU
      jacobi (T, Told);
      jacobi (Told, T);
   }
   // ... porovnání R a T ...
}
```

Pravidla **(vše návrh, zápis je pracovní)**:

- Záhlaví `each (index : od .. do, ...)` stojí mezi parametry a tělem; jeden až tři indexy,
  meze včetně. Meze jsou výrazy z parametrů a vázaných mezí.
- Indexy jsou v těle `const int`. Poslední index se mění nejrychleji (osa `x` vláken,
  vnitřní smyčka na CPU), aby sousední vlákna četla sousední paměť.
- Výpočty pro jednotlivé body jsou nezávislé a nemají pořadí. Zápis do téhož prvku ze dvou
  bodů je chyba programu (překladač ji nepozná).
- V kernelu `each` nejsou dovolené `__shared__`, `__syncthreads` ani `threadIdx`, `blockIdx`, ...:
  jen díky tomu jde přeložit i pro CPU.
- **Na GPU:** `f [tx, ty] (gpu pole...);` s jedinou závorkou, vlákny v bloku.
  Počet bloků se dopočítá z rozsahu (`iDivUp` odpadá). Volání `f (gpu pole...)` bez
  závorky bere výchozí 256, 16×16, 8×8×8.
- **Na CPU:** obyčejné volání `f (pole...)` s poli na CPU. Vygenerují se vnořené smyčky.
  Míchat pole na CPU a na GPU v jednom volání je chyba překladu.

Co z původního souboru odpadá: `if (i>0 && i<NX-1 && ...)` (je vidět jako rozsah),
přepočet z `blockIdx`, indexy `P`, `N`, `S`, `E`, `W`, funkce `Jacobi_Iterator_CPU`
a `iDivUp`. Časovače nejsou věc jazyka; do `gpurt.h` patří malý `GpuTimer`.

### 2.7 Kam `each` dál (směry, nerozhodnuto)

Z rozhovoru 2026-12-28: `each` se osvědčil, podobnou formu lze použít i u dlaždic a je
dobré počítat s 3D. Jednotlivé varianty se budou řešit, až na ně narazí konkrétní příklad.
Náčrty níže jsou moje a žádný není schválený zápis.

Společné pravidlo, které by mělo zůstat: každá varianta se převede na „rozsah indexů
a tělo“, tedy na to, co umí etapy 4 a 5. Pak jde vždy přeložit pro GPU i pro CPU.

**Co je za hranicí pole.** Klasická otázka u 2D polí; tři obvyklé odpovědi se dají
napsat u parametru:

```cpp
__global__ void blur (gpu float A [NY][NX] outside 0, ...)        // nula nebo jiná konstanta
__global__ void blur (gpu float A [NY][NX] outside mirror, ...)   // zrcadlení vnitřních hodnot
__global__ void blur (gpu float A [NY][NX] outside edge, ...)     // nejbližší krajní hodnota
```

Čtení `A [j-1][i]` se pak vypíše přes malou funkci, která index upraví nebo vrátí
konstantu. Stojí to podmínku při každém čtení; rozsah `each` může být celé pole.

**Automatické zmenšení rozsahu.** Místo mezí se napíše jen pole a překladač z indexů
v těle (`i+1`, `j-1`, tedy index plus konstanta) spočítá, o kolik rozsah zmenšit, aby
žádný příkaz nešel mimo pole:

```cpp
__global__ void jacobi (gpu float T [NY][NX], gpu float Tnew [NY][NX])
   each (j, i : inside T)          // zde vyjde 1 .. NY-2, 1 .. NX-2
```

Jde to jen pro indexy tvaru „index ± konstanta“; u jiných výrazů chyba překladu
s výzvou napsat meze ručně.

**Sekce pro okraje.** Vedle těla pro vnitřek zvláštní těla pro stěny, hrany a rohy
(2D: 4 hrany a 4 rohy; 3D: 6 stěn, 12 hran, 8 rohů). Každá sekce je vlastní rozsah
o rozměr nižší, takže se převede na další malé kernely nebo smyčky:

```cpp
   each (j, i : inside T) { Tnew [j][i] = 0.25f * (...); }
   border left            { Tnew [j][i] = 1; }          // okrajová podmínka
   border                 { Tnew [j][i] = T [j][i]; }   // ostatní okraje
```

Sem patří i dnešní `Initialize` (levá stěna = 1).

**3D kvádry.** `each` už tři indexy má; `inside`, `outside` i sekce se přenášejí beze
změny pravidel.

**Jehlany (čtyřstěny).** Upřesněno 2026-12-28: nejde o rozsahy indexů, ale o sítě
z jehlanů, nejspíše čtyřstěnů, kde se ze čtyřstěnu přechází na sousední přes stěnu,
hranu nebo vrchol. Návrh postupu ve dvou fázích:

1. *Čtyřstěny z pravidelné sítě hranolů.* Každý kvádr se rozdělí na 6 čtyřstěnů kolem
   tělesové úhlopříčky (Kuhnovo dělení): čtyřstěn odpovídá pořadí os, ve kterém se jde
   z rohu `(0,0,0)` do `(1,1,1)`. Všechny kvádry se dělí stejně a úhlopříčky na společných
   stěnách si samy odpovídají. Dělení na 5 čtyřstěnů by vyžadovalo střídat orientaci
   kvádrů a čtyřstěny by nebyly stejné.
   Čtyřstěn má adresu `(k, j, i, t)`, `t = 0 .. 5`, a data jsou obyčejné pole
   `gpu float U [NZ][NY][NX][6]`. Soused přes stěnu se nemusí ukládat: dva sousedé jsou
   ve stejném kvádru, dva v sousedním, a dá je pevná tabulka 6 × 4 položek (posun kvádru,
   číslo čtyřstěnu). Přes hranu sousedí 4 nebo 6 čtyřstěnů, kolem vrcholu 24; i to jsou
   pevné tabulky. Pro jazyk to znamená `each` se čtvrtým indexem a konstantní tabulky
   dostupné v kernelu; okraje řeší `outside` nebo sekce jako u kvádrů.
   Pro obecné hranoly (i trojboké, 3 čtyřstěny) platí pravidlo: úhlopříčku čtyřúhelníkové
   stěny vést z vrcholu s nejmenším číslem, pak si sousední hranoly odpovídají.
2. *Obecná síť čtyřstěnů.* `each (e : 0 .. NT-1)` přes prvky a sousedé v polích:
   `gpu int stena [NT][4]` (−1 na okraji), sousedé přes hranu a vrchol mají proměnný
   počet, tedy pole začátků a seznam. Čtení `U [stena [e][f]]` umí už základní plán.
   Kernel smí zapisovat jen do svého prvku; zápis do sousedů by znamenal souběh a
   vyžadoval by obarvení sítě.

Před fází 1 ujasnit, kde leží hodnoty (ve čtyřstěnech, nebo ve vrcholech) a které
sousedství úloha potřebuje.

**Dlaždice ve formě `each`.** Blok je dlaždice, vlákno je bod v dlaždici. Záhlaví by
dalo globální index i index uvnitř dlaždice a pole `__shared__` by patřilo dlaždici:

```cpp
__global__ void gemm2 (gpu float A [K][M], gpu float B [N][K], gpu float C [N][M])
   each (n : 0 .. N-1, m : 0 .. M-1) tile (TS, TS) as (col, row)
```

Otevřené je, co s `__syncthreads`: buď zůstane ruční, nebo se tělo rozdělí na fáze a mezi
fázemi je synchronizace sama. Největší kus návrhu z tohoto oddílu; řešit až nad
příkladem (gemm2, Jacobi v2).

Odhad pracnosti od nejmenší: zmenšení rozsahu, sekce pro okraje, `outside`, jehlany,
dlaždice.

### 2.8 Slabá formulace: `problem` (příklad 3)

Zápis převzatý z FreeFEM:

```cpp
problem heat (T, v)
    = int3d (Th) ( rho*c*T*v )
    + int3d (Th) ( dt*kappa*( dx(T)*dx(v) + dy(T)*dy(v) + dz(T)*dz(v) ) )
    - int3d (Th) ( rho*c*Told*v )
    + on (4, T = Thot)      // Physical Surface ("Inner")
    + on (5, T = Tcold);    // Physical Surface ("Outer")
```

- Syntakticky je to skoro obyčejný výraz C++ (`int3d (Th) (...)` je volání výsledku
  volání, `on (4, T = Thot)` volání s přiřazením). Do gramatiky přibude `problem`,
  zbytek se načte jako strom výrazu.
- Převod rozdělí členy: s `T` i `v` do matice, jen s `v` na pravou stranu, `on` jako
  Dirichletova podmínka na atributu sítě.
- **Cíl převodu je MFEM (návrh):** členy se přiřazují k hotovým integrátorům
  (`T*v` → `MassIntegrator`, součet součinů derivací → `DiffusionIntegrator`,
  `Told*v` → pravá strana z hmotnostní matice), `on` → okrajové atributy, řešení `PCG`.
  Člen, který žádnému vzoru neodpovídá, je chyba překladu.
- MFEM dodá síť z gmsh, prvky, sestavení, řešič, výstup pro ParaView a GPU přes `Device`.

Celý příklad 3 **(návrh; držím se FreeFEM, kde to jde, aby byl zápis povědomý)**:

```cpp
double rho = 7800, c = 500, kappa = 45, dt = 10;
double Thot = 400, Tcold = 300;

mesh3 Th ("pipe.msh");               // čtyřstěny z gmsh
fespace Vh (Th, P1);                 // Vh se dál chová jako typ
Vh T, Told, v;

problem heat (T, v)
    = int3d (Th) ( rho*c*T*v )
    + int3d (Th) ( dt*kappa*( dx(T)*dx(v) + dy(T)*dy(v) + dz(T)*dz(v) ) )
    - int3d (Th) ( rho*c*Told*v )
    + on (4, T = Thot)
    + on (5, T = Tcold);

int main ()
{
   T = Tcold;
   for (int step = 1; step <= 100; step++) {
      Told = T;
      solve heat;
      if (step % 10 == 0) save (T, "heat", step);      // ParaView
   }
}
```

- `fespace Vh (...)` zavádí jméno, které se dál píše na místě typu (`Vh T, Told, v;`).
- `solve heat;` sestaví a vyřeší soustavu s okamžitými hodnotami `dt`, `Told`, ...
  (FreeFEM píše jen `heat;`). První verze sestavuje matici při každém `solve`; poznat,
  že se matice mezi kroky nemění, je pozdější zrychlení.
- `T = Tcold;` a `Told = T;` jsou přiřazení celého pole, stejně jako u polí v 2.3.
- Geometrie „roury s přírubami“: skript `.geo` pro gmsh s plochami `Inner` (4) a `Outer` (5).
- Kontrola výsledku: stejná úloha ve FreeFEM (je nainstalovaný).

Vlastní cesta bez MFEM (prvky P1, sestavení a sdružené gradienty jako kernely `each`,
viz 2.7 fáze 2) by ukázala, jak se z integrálu stane matice; zatím jen jako možný
čtvrtý příklad.

### 2.9 Společná pravidla zápisu

Tři příklady mají tři nové deklarace: `__global__` s ručním dělením, `__global__ ... each`
a `problem`. Aby držely pohromadě **(návrh)**:

- Nová konstrukce začíná klíčovým slovem a je to deklarace nebo příkaz; uvnitř jsou
  obyčejné výrazy C++. Gramatika se tak rozšiřuje málo a všechno ostatní v programu
  zůstává C++.
- Každá konstrukce se přepíše ve stromu na C++, které by se dalo napsat ručně, a výstup
  je určen i ke čtení: je na něm vidět, co zápis znamená.
- Do výstupu se píšou direktivy `#line`, aby chyby z `g++` a `nvcc` i krokování v debuggeru
  ukazovaly do původního zdrojáku, ne do vygenerovaného.
- Přiřazení celého pole (`gA = A`, `Told = T`) a čtení prvku (`A [j][i]`) vypadají ve
  všech třech příkladech stejně.
- Klíčová slova platí jen s přepínačem (`--gpu`); zápis `problem` může mít vlastní
  (`--fem`), aby `mesh3`, `solve`, `on` nepřekážely jinde.

---

## 3. Převod: AST → C++

`cmm` zdroják načte do AST, přepíše v něm nové konstrukce a strom vypíše jako C++
(`c2cpp.cc`, dnešní volba `--cpp`). Vzniknou dva soubory:

- `prog-host.cpp`: hostitelská část, překládá `g++` nebo `clang++`,
- `prog-gpu.cu`: kernely, funkce `__device__` a spouštěcí funkce, překládá `nvcc`.

Protože cílem je C++, většinu práce s poli převezme knihovna šablon (oddíl 4) a převod
ve stromu je malý:

| ve zdrojáku | ve výstupu |
|---|---|
| `float A [K][M];` (meze nejsou konstanty) | `HostArray <float, 2> A (K, M);` |
| `gpu float gA [K][M];` | `GpuArray <float, 2> gA (K, M);` |
| `A [i][j]` na hostiteli | beze změny (`operator []` šablony) |
| `gA = A;`, `C = gC;`, `g = 0;` | beze změny (`operator =` šablony, kontrola mezí uvnitř) |
| uvolnění na konci bloku | nic (destruktor šablony) |
| `__global__ void f (...) {...}` | v `prog-host.cpp` jen prototyp `void f_launch (...)`, tělo jde do `.cu` |
| `f [bloky] [vlákna] (a, b, c);` | `f_launch (blocks, threads, a, b, c);` |
| `g [i][j]` na hostiteli | chyba překladu (`GpuArray` nemá `operator []`) |
| `__global__ void f (...) each (...) {...}` | do `.cu` kernel a spouštěcí funkce, do `prog-host.cpp` navíc `void f (HostArray ...)` se smyčkami |
| `f [vlákna] (a, b);` u kernelu `each` | `f_launch (threads, a, b);` počet bloků dopočítá spouštěcí funkce |
| `f (A, B);` s poli na CPU | beze změny (volání vygenerované funkce se smyčkami) |

Převod tedy potřebuje vědět jen to, co je vidět v deklaracích: které jméno je pole s
dynamickými mezemi, které je `gpu` a co jsou parametry kernelu. Plná sémantika typů není
nutná a hostitelská část může obsahovat cokoli, co `cmm` umí načíst a vypsat.

### Výpis kernelu do `.cu`

Z příkladu 2.1 vznikne zhruba:

```cpp
#include "gpurt.h"
static const int TS = 32;

__global__ void gemm2 (float * A, float * B, float * C, int K, int M, int N)
{
   __shared__ float Asub [TS][TS], Bsub [TS][TS];
   int row = threadIdx.x, col = threadIdx.y;
   int gRow = blockIdx.x * blockDim.x + threadIdx.x;
   ...
      Asub [col][row] = A [(TS*t + col) * M + gRow];
      __syncthreads ();
   ...
}

void gemm2_launch (dim3 blocks, dim3 threads,
                   GpuArray <float, 2> & A, GpuArray <float, 2> & B, GpuArray <float, 2> & C)
{
   int K = A.size (0), M = A.size (1), N = B.size (0);
   gpu_bounds (B.size (1), K, "gemm2: B [N][K]");      // vázané meze
   gpu_bounds (C.size (0), N, "gemm2: C [N][M]");
   gpu_bounds (C.size (1), M, "gemm2: C [N][M]");
   gemm2 <<< blocks, threads >>>
      (A.data (), B.data (), C.data (), K, M, N);
   gpu_check ("gemm2");
}
```

Uvnitř kernelu zůstávají holé ukazatele a ruční výpočet indexu, aby text odpovídal tomu,
co by se psalo ručně, a nezávisel na tom, co `nvcc` dovolí v šablonách na zařízení.

### Výpis kernelu `each`

Z příkladu 2.6 vznikne v `prog-gpu.cu`:

```cpp
__global__ void jacobi (float * T, float * Tnew, int NY, int NX)
{
   const int j = 1 + blockIdx.y * blockDim.y + threadIdx.y;
   const int i = 1 + blockIdx.x * blockDim.x + threadIdx.x;
   if (j > NY-2 || i > NX-2) return;
   Tnew [j * NX + i] = 0.25f * (T [j * NX + i+1] + ...);
}
```

a v `prog-host.cpp`:

```cpp
void jacobi (HostArray <float, 2> & T, HostArray <float, 2> & Tnew)
{
   int NY = T.size (0), NX = T.size (1);
   /* kontrola vázaných mezí jako ve spouštěcí funkci */
   for (int j = 1; j <= NY-2; j++)
      for (int i = 1; i <= NX-2; i++)
         Tnew [j][i] = 0.25f * (T [j][i+1] + ...);
}
```

Tělo se vypisuje dvakrát ze stejného podstromu, liší se jen indexování polí.

### Co dnes `--cpp` umí a co chybí

Vyzkoušeno 2026-12-28 s `/abc/compiler/cmm/cmm.bin` (v `/abc/boef` nebyl `cmm.bin` přeložený):

- malý zdroják bez `#include` (konstanta, `struct`, funkce, pole, inicializace) se vypíše
  a `g++` ho přeloží,
- zdroják s `#include` skončí chybou „Unknown token“ na prvním řádku: tento režim direktivy
  nečte („the source stands alone“).

**Hlavní otevřená věc stavby:** direktivy `#include` se musí do výstupu dostat beze změny,
aby `g++` viděl skutečné hlavičky (`<stdio.h>`, `<iostream>`), a `cmm` je přitom nemusí
číst. Makra `#define` mohou buď projít také beze změny, nebo se rozvinout; rozhodnout při
plánování podle toho, co lexer v tomto režimu umožní.

---

## 4. Běhová knihovna

`cminirt/gpurt.h`, hlavička pro `g++` i `nvcc`:

```cpp
#ifndef __CUDACC__          /* nvcc má dim3 vlastní; pro g++ stejně vypadající náhrada */
struct dim3 { unsigned x, y, z; dim3 (unsigned x = 1, unsigned y = 1, unsigned z = 1); };
#endif

template <class T, int N> class HostArray {     // pole na CPU, paměť na haldě
public:
   HostArray (int n0, ...);    ~HostArray ();
   int size (int dim) const;   T * data ();
   /* operator [] : pro N == 1 prvek, jinak řádek (ukazatel nebo pomocný objekt) */
   HostArray & operator = (const HostArray & a);          // kopie, kontrola mezí
   HostArray & operator = (const GpuArray <T, N> & g);    // GPU -> CPU, počká na kernely
};

template <class T, int N> class GpuArray {      // pole na zařízení
public:
   GpuArray (int n0, ...);     ~GpuArray ();
   int size (int dim) const;   T * data ();
   GpuArray & operator = (const HostArray <T, N> & a);    // CPU -> GPU
   GpuArray & operator = (const GpuArray & g);            // kopie na zařízení
   GpuArray & operator = (T value);                       // vyplnění
};
```

Šablony stojí na několika funkcích v C, které mají dvě implementace:

```c
void * gpu_alloc (long bytes);
void   gpu_free (void * p);
void   gpu_upload (void * dst, const void * src, long bytes);
void   gpu_download (void * dst, const void * src, long bytes);
void   gpu_copy (void * dst, const void * src, long bytes);
void   gpu_fill (void * dst, const void * value, long size, long count);
void   gpu_sync (void);                     /* ve zdrojáku cudaDeviceSynchronize () */
void   gpu_check (const char * where);                   /* chyba zařízení => hlášení a abort */
void   gpu_bounds (long a, long b, const char * what);   /* neshoda => hlášení a abort */
```

- `cminirt/gpurt-cuda.cu`: přes `cudaMalloc`, `cudaMemcpy`, ..., překládá `nvcc`.
- `cminirt/gpurt-stub.cpp`: paměť zařízení je obyčejný `malloc`, kopie `memcpy`. Slouží
  testům hostitelské části bez karty; kernely s ní spustit nejdou.
- Později `gpurt-opencl.cpp`.

Kopírování a přiřazování samotných objektů `HostArray` a `GpuArray` (předání hodnotou) se
zakáže; do funkcí se předávají odkazem.

---

## 5. Překlad a spuštění

```sh
cmm/cmm.bin --gpu _output/gpu/prog prog.cc     # => prog-host.cpp, prog-gpu.cu
g++  -c prog-host.cpp -I cminirt
nvcc -c prog-gpu.cu   -I cminirt
nvcc -c cminirt/gpurt-cuda.cu
g++  prog-host.o prog-gpu.o gpurt-cuda.o -L $CUDA_DIR/lib64 -lcudart -o prog.bin
```

- Volba `--gpu ZÁKLAD` zapíná klíčová slova a určuje jména obou výstupů.
- `cmm/run-gpu.sh prog.cc` udělá všechny kroky; překladač (`g++`, `clang++`) a `CUDA_DIR`
  se zadávají skriptu. Místo `g++` lze na všechno použít `nvcc`.
- Bez karty: `g++ prog-host.cpp cminirt/gpurt-stub.cpp` přeloží a spustí program, který
  žádný kernel nespouští.

---

## 6. Postup a ověřování

### 6.1 Etapy

Každá etapa je samostatně ověřitelná; 1 až 4 nepotřebují kartu.

1. **Výstup C++ pro úplný program.** `#include` (a případně `#define`) beze změny do
   výstupu, aby převedený zdroják bez nových konstrukcí přeložil `g++` a dával stejný
   výstup jako originál. Ověření: příklady z `tests/examples/` přes `--gpu` a `g++`
   proti `tests/examples/expected/`.
2. **Gramatika.** `__global__`, `__device__`, `__shared__`, `gpu`,
   `each` v `cmm/cmm.g`; vestavěné `dim3`, `threadIdx`, `blockIdx`, `blockDim`, `gridDim`,
   `globalIdx`, `__syncthreads`, platná jen s `--gpu`.
   Ověření: `make -C cmm quick`, `test-self`, regrese Qt beze změny.
3. **Pole a běhová knihovna.** `gpurt.h`, `gpurt-stub.cpp`, převod deklarací podle tabulky
   v 3. Ověření s `g++` a náhradní knihovnou: násobení matic na CPU s `float A [K][M]`,
   pole poslané na „GPU“ a zpět, hlášení při neshodě mezí.
4. **Kernel `each` na CPU.** Záhlaví `each`, výpis funkce se smyčkami, kontroly toho, co
   kernel `each` smí použít. Ověření s `g++` a náhradní knihovnou: `tests/gpu/jacobi.cc`
   počítaný jen na CPU, výsledek proti očekávanému výstupu.
5. **Kernel a spuštění.** Výpis kernelu `each` pro GPU s dopočtem bloků. Vyjmutí funkce, výpis `.cu`, spouštěcí funkce s vázanými mezemi,
   kontroly toho, co kernel smí použít. Ověření tady: porovnání `.cu` s očekávaným textem;
   kde je `nvcc`, i překlad.
6. **`gpurt-cuda.cu` a příklady.** `tests/gpu/gemm1.cc`, `gemm2.cc`, `gemm3.cc`,
   `transpose.cc` podle `kernels.cl`, každý porovná výsledek s násobením na CPU;
   `jacobi.cc` porovná GPU a CPU. Ověření na stroji s kartou.
7. **OpenCL.** Druhý výpis kernelu a `gpurt-opencl.cpp` (viz 7); příklad 1 běží na obou.
   Bez karty lze zkoušet s `pocl`, pokud se doinstaluje.
8. **`problem` a MFEM.** Gramatika, rozpoznání členů, výpis volání MFEM; geometrie
   v gmsh; `tests/gpu/heat-pipe.cc` proti výsledku z FreeFEM. Potřebuje přeložený MFEM;
   na etapách 2 až 7 nezávisí.
9. **Dokumentace.** Oddíl o GPU v `LANGUAGE.md`, řádek v `README.md`.

Pořadí podle příkladů: etapy 1 až 4 dají příklad 2 na CPU; 5 a 6 příklad 2 na GPU
a příklad 1 na CUDA; 7 příklad 1 na OpenCL; 8 příklad 3.

### 6.2 Soubory

- `cmm/cmm.g` (parser se generuje `grm`), nový `cmm/comp-gpu.cc` zapsaný do
  `cmm/compiler-sources.txt` (potom `python3 boef-makefiles.py`), volba v `cmm/cmm_main.cc`,
  výpis v `cmm/c2cpp.cc`.
- `cminirt/gpurt.h`, `gpurt-cuda.cu`, `gpurt-stub.cpp`.
- `cmm/run-gpu.sh`, `cmm/test-gpu.sh`, `tests/gpu/`.

### 6.3 Shoda s `g++`

Zdroják s novými klíčovými slovy `g++` přímo nepřeloží, vždy až jeho převedenou podobu.
Testy v `tests/examples/` překládají `g++` originál, příklady pro GPU tam proto nepatří
a mají vlastní adresář `tests/gpu/`.

---

## 7. Později

- **Vektorové typy** `float2/4/8` a přetypování pole `gpu float` na `gpu float4`
  (kernely 4, 7 až 10), `__ldg`, `__shfl`: tím se teprve dostaneme ke stránce 10 tutoriálu.
- **OpenCL:** druhý výpis kernelu (`__kernel`, `__global`, `__local`, `barrier (...)`,
  `get_local_id`) a `gpurt-opencl.cpp`. Kernel se překládá až za běhu, takže text kernelu
  se uloží do `prog-host.cpp` jako řetězec a spouštěcí funkce nastaví argumenty přes
  `clSetKernelArg`. Převod ve stromu zůstává, `nvcc` není potřeba.
- **Běh kernelu s `__shared__` a `__syncthreads` na CPU** pro ladění bez karty (smyčky
  přes bloky a vlákna; `__syncthreads` vyžaduje rozdělit tělo na úseky).
- **Kernel `each` na CPU ve více vláknech** (`#pragma omp parallel for` před vnější smyčkou).
- **Redukce** (součet, maximum přes pole na GPU), např. pro chybu mezi dvěma iteracemi.
- **Rozvoj `each`** podle 2.7: hodnoty za hranicí pole, automatické zmenšení rozsahu,
  sekce pro okraje, 3D, jehlany, dlaždice.

---

## 8. Zvažované cesty

1. **Převod ve stromu a běhová knihovna (zvoleno), výstup jen jako C++.** Původně jsem
   navrhoval převod až na obyčejné C--, aby hostitele přeložil i `--pasm` a `--basic`.
   Po upřesnění (jen `g++`, `clang++`, `nvcc`) stačí převést deklarace a spuštění; pole,
   kopírování, kontroly mezí a uvolnění řeší šablony v `gpurt.h`. Odpadá zásah do sémantiky
   typů i do generátorů kódu.
2. **Jen textový výstup do jednoho `.cu`.** S upřesněním se cestě 1 hodně přiblížila;
   zůstává rozdíl, že převod je samostatný průchod stromem a výstupy jsou dva, takže
   hostitele přeloží i `clang++` a OpenCL se obejde bez `nvcc`.
3. **Jen hlavička s makry a šablonami.** Neumí `float A [K][M]` s dynamickými mezemi,
   vázané meze ani vyjmutí funkce do `.cu`. Její dobrá část (šablony polí) je teď
   v `gpurt.h`.

## 9. Otevřené body ke schválení

- `globalIdx` jako jediné vlastní jméno mezi indexy vláken (2.4).
- U kernelu `each` spuštění `f [vlákna] (...)` s jedinou závorkou (2.6).
- Vázané meze v parametrech kernelu místo předávání `M, N, K` (2.4).
- Pole na CPU s dynamickými mezemi na haldě, ne na zásobníku (2.2).
- Zápis kolem `problem`: `mesh3`, `fespace`, `Vh T`, `solve heat;`, `save` (2.8).
- Direktivy `#line` ve výstupu a společná pravidla zápisu (2.9).
- Převod `problem` na integrátory MFEM podle vzorů, bez vlastního sestavování (2.8).
- Zápis `each (j : 1 .. NY-2, i : 1 .. NX-2)`, meze včetně, poslední index nejrychlejší (2.6).
- Výchozí `threads` u kernelu `each` a zákaz `__shared__`, `__syncthreads` a indexů vláken v něm (2.6).
- Dva výstupy `prog-host.cpp` a `prog-gpu.cu` místo jednoho souboru pro `nvcc` (3).
- Jak dostat `#include` a `#define` do výstupu C++ (3, etapa 1).
- `g = 0` jako vyplnění a `a2 = a1` jako kopie celého pole (2.3).
