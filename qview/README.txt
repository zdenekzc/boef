qview - male IDE pro testovani prekladace cmm (Qt5)

Prevzato z /abc/compiler/qview, commit 47ce919, s pozdejsimi opravami z
/abc/compiler. V boef jsou zapnute backend pasm, BASIC interpret a generator
Qt/Python; ostatni generatory zustavaji vypnute. Parser cmm generuje Python grm,
nepouziva se C++ gram ani USE_GRAM.

Preklad a spusteni (z adresare qview - cesty ../input, ../_output, ../cmm/include):

   make                          (v hlavnim adresari, qview jen je-li Qt5 - USE_QT)
   cd qview && ./qview.bin
   make test-qview               IDE bez obrazovky (QT_QPA_PLATFORM=offscreen)

   ./qview.bin --run-nasm SOUBOR   Run / NASM => ../_output/_output.asm a .o
   ./qview.bin --run-basic SOUBOR  BASIC interpret, vysledek main do panelu Info
   ./qview.bin --run-py SOUBOR.t   Qt owner bloky => ../_output/_output.py
   ./qview.bin --run-cmm SOUBOR    naparsuje zdroj a zobrazi deklarace a AST
      bez obsluhy: otevre soubor, provede akci, panel Info vypise na stdout a skonci

Konfigurace qview/Makefile a build-cmm.sh:
   USE_QT5 USE_CMM USE_XLIB USE_AREA USE_FILES USE_QT_IMPORT
   Bez USE_GRAM, USE_DBUS, USE_GREP a USE_LAMBDA.
   MOC pouziva stejna makra. C++ zdroje cmm se kompiluji s PYTHON_GRM a GRAM_COMPAT.
   BASIC pouziva libffi (-lffi). Qt/Python vystup pouziva PyQt5.
   qt-comp.cc je semantika CmmQtCompiler pro import Qt, neni to vystupni backend.

Test test-qview.sh kontroluje pasm, BASIC, hlaseni chyby prekladu, panely po
naparsovani, syntaxi Qt/Python vystupu, beh obsluh converter.t a spusteni okna.
