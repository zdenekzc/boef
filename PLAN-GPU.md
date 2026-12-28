# PLAN: rozšíření C-- pro GPU (CUDA, později OpenCL)

> Poznámky a plán, 2026-12-28. Vzor: tutoriál násobení matic
> https://cnugteren.github.io/tutorial/pages/page1.html (stránka 10 = kernel 8),
> zdrojáky v `/abc/gibbon/mix/cuda-matrix` (`cuGEMM.cu`, `kernels.cl`, `settings.h`,
> `cl_to_cuda.h`). Zatím jen návrh, nic není naprogramováno.

## TL;DR

- Cíl: příklady jako `myGEMM1` až `myGEMM3` z tutoriálu napsat v C-- bez `cudaMalloc`,
  `cudaMemcpy`, `cudaFree`, bez ručního `k*M + m` a bez předávání rozměrů.
- **Pole:** `float A [K][M]` s dynamickými mezemi na CPU, `gpu float gA [K][M]` na GPU,
  přiřazení `gA = A` a `C = gC` místo alokace a kopírování.
- **Kernel:** funkce označená `kernel` se vypíše do `.cu` a přeloží `nvcc`.
- **Dlaždice:** rozdělení na bloky a vlákna píše programátor sám; jazyk dává jen
  pohodlná jména indexů, vícerozměrné indexování, `local` pole a `barrier`.
- **Stavba:** `cmm` tu slouží jen jako převodník zdrojáku. Načte program do AST, přepíše
  nové konstrukce a vypíše C++ pro `g++` nebo `clang++` a `.cu` pro `nvcc`. Vlastní výstupy
  (`--pasm`, `--basic`, `--c2py`) se pro GPU nepoužívají.
- Na vývojovém stroji není `nvcc` ani OpenCL: tady se ověří vygenerovaný text a hostitelská
  část přeložená `g++` s náhradní knihovnou, skutečný běh kernelu až na stroji s kartou.

---

## 1. Záměr

Rozhodnuto v rozhovoru (2026-12-28):

- zjednodušit předávání polí do a z GPU: jedna deklarace pro CPU, jedna s jiným klíčovým
  slovem pro GPU, přiřazení místo alokace a kopírování,
- kernel je funkce označená klíčovým slovem, zkopírovaná do `.cu` a přeložená např. `nvcc`,
- dlaždice: syntaktické zápisy pro pohodlnější práci s poli,
- rozdělení na bloky a vlákna zůstává na programátorovi, jen s pohodlnějšími jmény,
- cesta 1 (převod ve stromu a běhová knihovna),
- upřesnění: pro GPU se používá `g++` (nebo `clang++`), `nvcc` a další standardní nástroje
  Linuxu; vlastní asm, LLVM IR, c2c a basic se v této situaci nepoužívají. Zdrojáky se
  načtou do AST, transformují a vypíšou jako C++.

Vše ostatní níže jsou moje návrhy; kde jde o volbu, je označená **(návrh)**.

### Cíle

- `myGEMM1`, `myGEMM2`, `myGEMM3` a pomocný `transpose` z `kernels.cl` zapsané v C--,
  s výsledkem shodným s násobením na CPU.
- Hostitelský kód bez jediného volání CUDA API.
- Převod nezávislý na tom, zda je cílem CUDA nebo OpenCL.
- Výstup je čitelné C++, které se dá otevřít, krokovat a upravit běžnými nástroji.

### Mimo rozsah první verze

- Vektorové typy `float2/4/8` (kernely 4, 7 až 10), `__ldg`, `__shfl` (stránka 10).
- Výstup pro OpenCL (viz 7).
- Automatické odvození mřížky nebo dlaždic (rozhodnuto: píše programátor).
- Běh kernelu na CPU bez karty.
- Překlad hostitelské části vlastními výstupy `cmm` (`--pasm`, `--basic`, `--c2py`).
- Překlad nepřevedeného zdrojáku přímo `g++` (viz 6.3).

### Čemu se vyhnout

- Nová klíčová slova nesmí rozbít dosavadní zdrojáky: `local`, `run`, `threads`, `blocks`
  jsou běžné identifikátory i v Qt. Rozšíření se proto zapíná jen volbou `--gpu`
  a regrese Qt 4.4.3 (588 OK, 0 FAIL) musí zůstat beze změny.
- Žádné tiché chyby v mezích: neshoda rozměrů při přiřazení polí nebo při spuštění kernelu
  končí hlášením a `abort`, stejně jako index mimo rozsah u `Sequence`.

---

## 2. Jazyk

### 2.1 Příklad: kernel 2 z tutoriálu

```cpp
const int TS = 32;

kernel void gemm2 (gpu float A [K][M], gpu float B [N][K], gpu float C [N][M])
{
   local float Asub [TS][TS], Bsub [TS][TS];
   int row = thread_x, col = thread_y;
   int gRow = global_x, gCol = global_y;

   float acc = 0;
   for (int t = 0; t < K / TS; t++) {
      Asub [col][row] = A [TS*t + col][gRow];
      Bsub [col][row] = B [gCol][TS*t + row];
      barrier;
      for (int k = 0; k < TS; k++)
         acc += Asub [k][row] * Bsub [col][k];
      barrier;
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
   run gemm2 (gA, gB, gC) blocks (M / TS, N / TS) threads (TS, TS);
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

- `kernel void f (parametry) { ... }`: funkce se do hostitelského programu nepřeloží,
  vypíše se do `.cu`.
- Parametry: skaláry hodnotou a pole `gpu T p [X][Y]`.
- **Vázané meze (návrh):** jméno v mezích parametru, které není jinak deklarované, se tím
  zavádí jako `const int` s rozměrem předaného pole (`K`, `M`, `N` v příkladu). Opakované
  jméno znamená, že rozměry musí být stejné; kontroluje se při spuštění. Proto odpadají
  parametry `M, N, K` z tutoriálu.
- Uvnitř kernelu jsou předem deklarované **(návrh jmen)**:

| jméno | význam | CUDA | OpenCL |
|---|---|---|---|
| `thread_x`, `_y`, `_z` | index vlákna v bloku | `threadIdx.x` | `get_local_id (0)` |
| `block_x`, `_y`, `_z` | index bloku | `blockIdx.x` | `get_group_id (0)` |
| `global_x`, `_y`, `_z` | `block * threads + thread` | výraz | `get_global_id (0)` |
| `threads_x`, `_y`, `_z` | vláken v bloku | `blockDim.x` | `get_local_size (0)` |
| `blocks_x`, `_y`, `_z` | počet bloků | `gridDim.x` | `get_num_groups (0)` |

- `local T s [C1][C2];`: sdílená paměť bloku, meze konstantní (`__shared__`).
- `barrier;`: synchronizace vláken bloku (`__syncthreads ()`).
- `device` před funkcí: pomocná funkce volatelná z kernelu (`__device__`), také jde do `.cu`.
- Kernel smí použít: své parametry a lokální proměnné, globální `const` s konstantní
  hodnotou (`TS`), funkce `device`, matematické funkce. Makra řeší preprocesor ještě před
  převodem. Cokoli jiného (globální proměnné, třídy, `new`, volání obyčejné funkce) je
  chyba překladu.

### 2.5 Spuštění

```cpp
run f (argumenty) blocks (bx, by) threads (tx, ty);
```

- Jedna až tři hodnoty v `blocks` i `threads`.
- Volání se vrací hned; počká až `a = g` nebo `gpu_sync ()`.
- **Změna proti náčrtu z rozhovoru:** tam bylo `gemm2 <M/TS, N/TS> <TS, TS> (...)`. Znaky
  `<` a `>` se v gramatice perou s porovnáním a se šablonami, příkaz s klíčovými slovy je
  jednoznačný a čte se sám. Ke schválení.

---

## 3. Převod: AST → C++

`cmm` zdroják načte do AST, přepíše v něm nové konstrukce a strom vypíše jako C++
(`c2cpp.cc`, dnešní volba `--cpp`). Vzniknou dva soubory:

- `prog-host.cpp`: hostitelská část, překládá `g++` nebo `clang++`,
- `prog-gpu.cu`: kernely, funkce `device` a spouštěcí funkce, překládá `nvcc`.

Protože cílem je C++, většinu práce s poli převezme knihovna šablon (oddíl 4) a převod
ve stromu je malý:

| ve zdrojáku | ve výstupu |
|---|---|
| `float A [K][M];` (meze nejsou konstanty) | `HostArray <float, 2> A (K, M);` |
| `gpu float gA [K][M];` | `GpuArray <float, 2> gA (K, M);` |
| `A [i][j]` na hostiteli | beze změny (`operator []` šablony) |
| `gA = A;`, `C = gC;`, `g = 0;` | beze změny (`operator =` šablony, kontrola mezí uvnitř) |
| uvolnění na konci bloku | nic (destruktor šablony) |
| `kernel void f (...) {...}` | v `prog-host.cpp` jen prototyp `void f_launch (...)`, tělo jde do `.cu` |
| `run f (a, b, c) blocks (...) threads (...);` | `f_launch (GpuGrid (...), GpuGrid (...), a, b, c);` |
| `g [i][j]` na hostiteli | chyba překladu (`GpuArray` nemá `operator []`) |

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

void gemm2_launch (GpuGrid blocks, GpuGrid threads,
                   GpuArray <float, 2> & A, GpuArray <float, 2> & B, GpuArray <float, 2> & C)
{
   int K = A.size (0), M = A.size (1), N = B.size (0);
   gpu_bounds (B.size (1), K, "gemm2: B [N][K]");      // vázané meze
   gpu_bounds (C.size (0), N, "gemm2: C [N][M]");
   gpu_bounds (C.size (1), M, "gemm2: C [N][M]");
   gemm2 <<< dim3 (blocks.x, blocks.y, blocks.z), dim3 (threads.x, threads.y, threads.z) >>>
      (A.data (), B.data (), C.data (), K, M, N);
   gpu_check ("gemm2");
}
```

Uvnitř kernelu zůstávají holé ukazatele a ruční výpočet indexu, aby text odpovídal tomu,
co by se psalo ručně, a nezávisel na tom, co `nvcc` dovolí v šablonách na zařízení.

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
struct GpuGrid { int x, y, z; GpuGrid (int x, int y = 1, int z = 1); };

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
void   gpu_sync (void);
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

Každá etapa je samostatně ověřitelná; 1 až 3 nepotřebují kartu.

1. **Výstup C++ pro úplný program.** `#include` (a případně `#define`) beze změny do
   výstupu, aby převedený zdroják bez nových konstrukcí přeložil `g++` a dával stejný
   výstup jako originál. Ověření: příklady z `tests/examples/` přes `--gpu` a `g++`
   proti `tests/examples/expected/`.
2. **Gramatika.** Klíčová slova `gpu`, `kernel`, `device`, `local`, `barrier`, `run`,
   `blocks`, `threads` v `cmm/cmm.g`, platná jen s `--gpu`.
   Ověření: `make -C cmm quick`, `test-self`, regrese Qt beze změny.
3. **Pole a běhová knihovna.** `gpurt.h`, `gpurt-stub.cpp`, převod deklarací podle tabulky
   v 3. Ověření s `g++` a náhradní knihovnou: násobení matic na CPU s `float A [K][M]`,
   pole poslané na „GPU“ a zpět, hlášení při neshodě mezí.
4. **Kernel a `run`.** Vyjmutí funkce, výpis `.cu`, spouštěcí funkce s vázanými mezemi,
   kontroly toho, co kernel smí použít. Ověření tady: porovnání `.cu` s očekávaným textem;
   kde je `nvcc`, i překlad.
5. **`gpurt-cuda.cu` a příklady.** `tests/gpu/gemm1.cc`, `gemm2.cc`, `gemm3.cc`,
   `transpose.cc` podle `kernels.cl`, každý porovná výsledek s násobením na CPU.
   Ověření na stroji s kartou.
6. **Dokumentace.** Oddíl o GPU v `LANGUAGE.md`, řádek v `README.md`.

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
- **Běh kernelu na CPU** pro ladění bez karty (smyčky přes bloky a vlákna; `barrier`
  vyžaduje rozdělit tělo na úseky).

---

## 8. Zvažované cesty

1. **Převod ve stromu a běhová knihovna (zvoleno), výstup jen jako C++.** Původně jsem
   navrhoval převod až na obyčejné C--, aby hostitele přeložil i `--pasm` a `--basic`.
   Po upřesnění (jen `g++`, `clang++`, `nvcc`) stačí převést deklarace a `run`; pole,
   kopírování, kontroly mezí a uvolnění řeší šablony v `gpurt.h`. Odpadá zásah do sémantiky
   typů i do generátorů kódu.
2. **Jen textový výstup do jednoho `.cu`.** S upřesněním se cestě 1 hodně přiblížila;
   zůstává rozdíl, že převod je samostatný průchod stromem a výstupy jsou dva, takže
   hostitele přeloží i `clang++` a OpenCL se obejde bez `nvcc`.
3. **Jen hlavička s makry a šablonami.** Neumí `float A [K][M]` s dynamickými mezemi,
   vázané meze ani vyjmutí funkce do `.cu`. Její dobrá část (šablony polí) je teď
   v `gpurt.h`.

## 9. Otevřené body ke schválení

- Zápis spuštění `run f (...) blocks (...) threads (...)` místo `f <...> <...> (...)` (2.5).
- Jména `thread_x`, `block_x`, `global_x`, `threads_x`, `blocks_x` (2.4).
- Vázané meze v parametrech kernelu místo předávání `M, N, K` (2.4).
- Pole na CPU s dynamickými mezemi na haldě, ne na zásobníku (2.2).
- Dva výstupy `prog-host.cpp` a `prog-gpu.cu` místo jednoho souboru pro `nvcc` (3).
- Jak dostat `#include` a `#define` do výstupu C++ (3, etapa 1).
- `g = 0` jako vyplnění a `a2 = a1` jako kopie celého pole (2.3).
