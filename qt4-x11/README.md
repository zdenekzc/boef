# Qt 4.4.3 X11: pure cmm --pasm experiment

The X11 sources come from `_import/qt-x11-opensource-src-4.4.3.tar.gz` (Qt 4.4.4 is not available in
that archive or upstream). The working tree is `_library/qt4-x11-cmm`; generated changed-source copies
are in `_build/qt4-changes`. Both generated trees are ignored by Git. Only these scripts, small patches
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
- A separate full-source experiment covers 362 files and currently gives **262 OK, 100 FAIL**.
  Its result is in `_build/qt4-x11/full-cmm-classes.txt`; it is not used by the default build.
- `QString::sprintf` and `QString::vsprintf` currently return an empty string because cmm does not yet
  implement `va_start` / `va_arg`. This is a deliberate documented limitation, not working varargs.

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
