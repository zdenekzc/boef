# Boef - Python Parser Generator and Cmm Compiler

- grm - Pytthon Parser Generator

- utils - utilities for cmm
- asm - x86_64 assembler (pasm)
- cmm - Cmm (C--) compile

- view - mini IDE v Pythonu

## cmm - prekladac C--, generator Pythonu a BASIC interpret

`cmm/` vychazi z `/abc/compiler/cmm` (naposledy prevzato 2026-12-19 ze stavu `1bde1f7`,
bez backendu arm64, riscv64, c2c a llvm) a zachovava mistni opravy pro cteni Qt 5
hlavicek pres `-isystem` a kompilaci casti Qt 4. Parser a produkt generuje
**grm v Pythonu** z `cmm/cmm.g` rezimem `--gram-compat` (rozdeleny vystup jako
gram: `cmm_data`, `cmm_lexer`, `cmm_parser`, `cmm_product`; gram bin se nepouziva).

Backend `pasm` vytvari objekt x86-64, `c2py` je experimentalni prevod do Pythonu
a `basic` interpretuje strom programu a primo spousti `main` (potrebuje `libffi`).
`basic` je interpret **stejneho jazyka C--**, nikoli programovaciho jazyka BASIC.
Pro Qt pouziva `QUiLoader`, `QMetaType`, `QMetaObject` a `QMetaMethod`; deklarace
mimo metaobjekty (`QTreeWidgetItem`, `QGraphicsItem`, inline metody) voli pres libffi.

```sh
make                                      # asm, utils, cmm => cmm/cmm.bin
sh cmm/run-cmm.sh tests/examples/btree.cc # pasm a spusteni
sh cmm/run-cmm.sh basic tests/examples/btree.cc
sh cmm/run-cmm.sh py tests/examples/btree.cc
make -C cmm quick                         # pasm, basic a dalsi regresni testy
make -C cmm test-basic                    # samostatne 53 testu interpreteru
make -C cmm test-basic-qt                 # 4 Qt .t priklady, signaly a PyQt kontrola
sh cmm/run-t-basic.sh _output/tests/t-examples/button_output.cpp
make -C cmm test-qt-headers               # cteni <QtWidgets> (Qt 5 dev files)
make -C cmm test-self                     # samopreklad, testy pouze pasm (~5 min)
```

Priklady `.t` -> `.cpp` (Python prekladac v /abc/grm) lze prelozit
`cmm/cmm.bin` s hlavickami Qt 5, napr.:

```sh
cmm/cmm.bin $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I/-isystem/') \
   -I /abc/grm/grm --pasm out.asm button_output.cpp
```

## kpascal - jazykova podpora MiniPas v KDevelopu

`kpascal` je obdoba `klanguage` pro zjednoduseny Pascal z `kpascal/parsing/minipas.g`.
Podporuje `program`/`unit`/`library`, deklarace konstant, typu, promennych,
vyctu, trid, funkci a procedur, jednoduche vyrazy a prikazy, DUChain,
navigaci, doplnovani a syntaktickou diagnostiku. Dolni zalozka **Pascal Classes**
pouziva graficke boxy z kview pro tridy, pole, metody a dedicnost; dvojklik
otevre deklaraci ve zdroji.

```sh
make -C kpascal -j4 install
kpascal/start kpascal/tests/program.pas --new-session kpascal-demo
make -C kpascal test-parser
tests/run-kpascal.sh         # offscreen integracni test
```

Podrobnosti a aktualni omezeni: [kpascal/README.md](kpascal/README.md).

## qview - BASIC a Qt/Python v IDE

`qview` podporuje krome `pasm` take BASIC interpret a prevod Qt owner bloku do
Pythonu (`PyQt5`). Akce lze spustit bez otevirani okna:

```sh
qview/qview.bin --run-basic input/dama.c
qview/qview.bin --run-py input/component.t  # vystup: _output/_output.py
make -C qview test-qview                    # 7 testu vcetne BASIC a Qt/Python
```

## klanguage - jazykova podpora C-- v KDevelopu

```sh
make test-klanguage          # parser, metadata a projektove masky
sh tests/run-klanguage.sh    # sestavi plugin a otevre ukazkovy code.cmm
make -C klanguage test-routing  # GUI test C-- / Clang routing v nove session
```

Pripony `.cmm`, `.tt` a puvodni `.easy` patri vzdy C--. Soubory `.cc` zustavaji
ve vychozim stavu C++/Clang. V nastaveni projektu stranka **C-- Language**
umoznuje zadat po jednom pravidlu na radek pro C-- zdroje `.cc`:

```text
cmm/
legacy/**/*.cc
!legacy/generated/
```

Masky se vyhodnocuji proti ceste relativni ke koreni projektu. Maska bez `/`
se porovnava s nazvem souboru v libovolnem adresari, `*` plati v ramci adresare,
`**` prochazi adresari a `!` oznacuje vylouceni. Rozhoduje nejkonkretnejsi
shoda; pri stejne konkretnosti rozhoduje vylouceni. Po ulozeni se projekt
znovu naparsuje. Globalni `.t` zamerne neni vyhrazena, protoze se v repozitari
pouziva take pro vstupy Python prekladace `.t -> .cpp`.

Popis jazyka C--: [LANGUAGE.md](LANGUAGE.md)
