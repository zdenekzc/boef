# Boef - Python Parser Generator and Cmm Compiler

- grm - Pytthon Parser Generator

- utils - utilities for cmm
- asm - x86_64 assembler (pasm)
- cmm - Cmm (C--) compile

- qtcmm - kopie prekladace cmm z /abc/qt-headers (stvetve s ctenim Qt 5
  hlavicek pres `-isystem` a kompilaci casti Qt 4). Samostatny strom s vlastnim
  `compiler-makefiles.py` (parser generuje `gram.bin` z `qtcmm/cmm/cmm.g`,
  nikoli `grm`), nijak neovlivnuje `cmm/` ani `grm/`:

  ```sh
  make qtcmm                       # asm, gram => gram.bin, cmm => cmm.bin
  sh qtcmm/cmm/run-cmm.sh tests/examples/btree.cc
  make -C qtcmm/cmm quick          # testy prekladace (~20 s)
  make -C qtcmm/cmm test-qt-headers  # cteni <QtWidgets> (potrebuje qt5-qtbase-devel)
  ```

Popis jazyka C--: [LANGUAGE.md](LANGUAGE.md)
