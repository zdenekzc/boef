# Boef - Python Parser Generator and Cmm Compiler

- grm - Pytthon Parser Generator

- utils - utilities for cmm
- asm - x86_64 assembler (pasm)
- cmm - Cmm (C--) compile

- view - mini IDE v Pythonu

## cmm - prekladac z /abc/qt-headers (vetev ver2)

`cmm/` je kopie prekladace z projektu `/abc/qt-headers` (vetev s ctenim
Qt 5 hlavicek pres `-isystem` a kompilaci casti Qt 4); jeho zdroje jsou ve
spolecne podmnozine C++, C-- a CMini (`/abc/cmini`). Parser a produkt
generuje **grm v Pythonu** z `cmm/cmm.g` rezimem `--gram-compat`
(rozdeleny vystup jako gram: `cmm_data`, `cmm_lexer`, `cmm_parser`,
`cmm_product`; gram bin se nepouziva):

```sh
make                             # asm, utils, cmm => cmm/cmm.bin
sh cmm/run-cmm.sh tests/examples/btree.cc
make -C cmm quick                # testy prekladace: pasm, chyby, lowered,
                                 # mangle, weak, ti, lib-headers (~20 s)
make -C cmm test-qt-headers      # cteni <QtWidgets> (Qt 5 dev files)
make -C cmm test-self            # samopreklad (pevny bod, ~5 min)
```

Priklady `.t` -> `.cpp` (Python prekladac v /abc/grm) lze prelozit
`cmm/cmm.bin` s hlavickami Qt 5, napr.:

```sh
cmm/cmm.bin $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I/-isystem/') \
   -I /abc/grm/grm --pasm out.asm button_output.cpp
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
