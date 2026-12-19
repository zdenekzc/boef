# Qt 4.4.3 X11: pure cmm --pasm experiment

(Taken over from `/abc/boef` on 2026-12-16 and run with the current cmm; see also `docs/qt4.md`.)

The X11 sources come from `qt-x11-opensource-src-4.4.3.tar.gz` (Qt 4.4.4 is not available in
that archive or upstream); `setup.sh` unpacks it once from `_import` of this repository (or of
`/abc/boef`; `QT4_X11_ARCHIVE` names another place). The working tree is `_build/qt4-x11-src` (`QT4_X11_SRC`);
generated changed-source copies are in `_build/qt4-changes`. moc and uic of Qt 4.4.3 are taken from
`/abc/boef/_build/qt4/ref/bin`, or when it is missing from its backup
`/big/backup/boef-qt-03/_build/qt-toaru/bin` (`MOC`, `UIC`, or `BOEF` for another place).
Both generated trees are ignored by Git. Only these scripts, small patches
in `patches/`, configuration, and test programs are committed. Original Qt source trees are not committed.

## Current state

- `cmm --lib-headers --lib-inline --pasm` compiles every object in the default set; there are no
  reference or fallback objects made by g++. The current result is **224 OK, 0 FAIL**.
- `QObject`, `QWidget`, `QApplication`, `QTreeView`, `QTextEdit`, `QString`, `QByteArray`,
  `QCoreApplication`, `QTextDocument`, `QBoxLayout`, and the X11 sources compile successfully.
- `cminirt`, `QBasicAtomicInt::ref/deref`, `QListData::shared_null`, and a small `cmm_support.cpp`
  with explicit template instantiations are compiled by cmm too. The final link is intended to use
  `ld`, not a gcc/g++ driver.
- The final X11 link is **not complete yet**: template methods and other Qt sources are still
  missing, so `test-widgets.sh` remains a development target and does not pass.
- A separate full-source experiment covers 499 files (362 sources of `cmm-sources-full.txt`, 27
  `*_x11.cpp` and 115 outputs of moc that no source includes - `moc/DIR/moc_x.cpp` entries made by
  `build-cmm-classes.sh`, without the 3 sources that another source includes) and currently gives **509 OK, 0 FAIL** (508 before the output of rcc for gui/styles/qstyle.qrc, 500 before the moc of the headers with Q_GADGET and of qcalendartextnavigator_p.h, 496 before qgrayraster.c, qblackraster.c, harfbuzz.c and harfbuzz-shaper-all.cpp) with the smaller configuration of `config/qconfig.h` (496 files with 4 outputs of moc of headers whose classes other sources implement; 2026-12-18)
  (2026-12-16 in this repository, with the headers of C of the system - `REAL=1` of
  `cmm-compile.sh`; 262 / 100 in `/abc/boef`; `docs/qt4.md` lists what was added to cmm). The link of `test-widgets.sh` misses
  no symbol and the program runs: `X11 widgets OK` (2026-12-19, docs/qt4.md, the twelfth part; 1 before the specialization of qt_memconvert, 3 before the conversion operators called by their names, 4 before the operator templates of the streams in bodies read on demand, 5 before the key functions with virtual methods defined inline after the class, 7 before the function templates defined after their calls, 8 before the operator templates of QPair in functions of headers, 10 before the instances of the operator templates of QPair, 12 before the types of it + n with iterators, 14 before the explicit calls of operators with a const object, 15 before the output of rcc for qstyle.qrc, 17 before the pointers to const with external linkage and the names of friend functions, 22 before the moc of the headers with Q_GADGET and of qcalendartextnavigator_p.h, 27 before the qt_metatype_id of the specializations of the metatypes, 30 before HUGE_VAL / INFINITY and crtbegin.o, 32 before the parameters of constructors of nested classes defined outside of them and the copy of classes of the source with their own copy constructors by value, 35 before the implicit members of classes of the source with arrays of objects and of classes defined in a typedef, 52 before QT_NO_CODECS, 60 before the sources of C of the rasters and HarfBuzz in the set, 69 before the implicit members of classes with arrays of objects and the implicit operator = of polymorphic classes, 73 before typename A::B (x) in a condition, 75 before va_start / va_arg, 80 before p->method () through the operator -> of a QPointer in inline bodies, 84 before the methods of local classes, 94 before the operators declared without a body before their definitions and the unary operators, 100 before the implicit copy constructors of classes of the source with a base, 108 before the static members defined in headers, 114 before the static variables of headers with a value in braces, 117 before the implicit copy constructors of polymorphic classes, 127 before the moc of qbuttongroup.h, qdesktopwidget.h, qximinputcontext_p.h and qnamespace.h, 130 before the names in bodies read on demand counted as used, 135 before T *j, *i; with a pointer T, 213 before the check of Q_OBJECT was left out in the calls of the C++ classes; `CMM_CLASSES=$PWD/_build/qt4-x11/full-cmm-classes.txt sh qt4-x11/test-widgets.sh`
  writes them to `_build/qt4-x11/widgets/undefined.txt`; 338 on 2026-12-16, 2541 at the start, 579 before the ninth part, 866 before the seventh part, 1317 before the sixth part, 1772 before the fourth
  part of `docs/qt4.md`).
  Its result is in `_build/qt4-x11/full-cmm-classes.txt`; it is not used by the default build.
- `va_start` / `va_arg` / `va_end` work in pasm (the va_list of the ABI of System V x86-64,
  2026-12-18); `QString::sprintf` needs no patch any more. `va_copy` gives the same va_list (not a copy).

The changed sources are copied to `_build/qt4-changes` under their original relative paths. Their
canonical inputs for Git are the small patches in `patches/`; `apply-changes.sh` reapplies them to a
fresh working tree.

Useful commands:

```sh
make -C cmm
sh qt4-x11/setup.sh
sh qt4-x11/cmm-compile.sh corelib/kernel/qobject.cpp
sh qt4-x11/cmm-compile.sh gui/kernel/qwidget.cpp
JOBS=2 bash qt4-x11/build-cmm-classes.sh
REUSE=2 bash qt4-x11/build-cmm-classes.sh   # keep successful objects, add/retry sources
# Optional full-source experiment:
CMM_SOURCES_FILE=$PWD/qt4-x11/cmm-sources-full.txt \
CMM_RESULT=$PWD/_build/qt4-x11/full-cmm-classes.txt \
  REUSE=2 bash qt4-x11/build-cmm-classes.sh
# test-widgets.sh is a development target; it does not pass yet.
```

The compiler itself gained Qt 4 `QBasicAtomicInt::ref/deref` generation and support for addresses of
members in static data (for example `shared_null.array` with the correct owner and offset).
