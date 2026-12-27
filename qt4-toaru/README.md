# Qt 4.4.3 and qedit for ToaruOS, compiled by cmm

(boef: the older port with Qt built by g++ - `hybrid/`, `scripts/`, `tests/` - is described in
`README-hybrid.md`.)

Qt 4.4.3 for Embedded Linux (QWS) - QtCore and QtGui - and the editor `../qedit` compiled by
`cmm --pasm` for ToaruOS 2.3.2 and running in its desktop, in the system that
`../tests/build-toaru-cmm.sh` makes (kernel, libc, libraries and programs by cmm).

```sh
START=none sh tests/build-toaru-cmm.sh    # the system (once)
sh tests/build-toaru-qt4.sh               # Qt, qedit, the ramdisk, QEMU with the desktop and qedit
CHECK=1 sh tests/build-toaru-qt4.sh       # without a window: a screenshot, FAIL when qedit fell
```

`APP=qview` before these commands (and before `build-qedit.sh`, `install-qedit.sh`) takes
**qview** in place of qedit: the editor of `../qview` with the compiler cmm inside (its sources,
the sources of `../cmm` and the assemblers, all by cmm), with the menus Examples (the files of
`/extras/qview/tools.ini`: the programs of `/extras/examples`) and Project (the file of the
editor compiled by `/extras/cmm/cmm.bin --toaru-exe` and run, its output in the output pane).
It opens its window in the desktop of ToaruOS (2026-12-19). What ToaruOS does not have - libffi,
`open_memstream` (the interpreter of the menu Run) - is in `compat/toaru-ffi-stub.c`.
Tried in QEMU with the keys sent by its monitor (2026-12-19): Alt+X opens the menu Examples,
`jezdec.cc` of its submenu opens in a tab, Ctrl+F9 (Project / Run with C--) compiles it by the
cmm of the system and runs it - the output pane ends with `O.K.` and `[exit 0]`; the same with
`hello.c` of the C examples, and with `dama.cc` chosen and run by the mouse. The programs
are started by fork and exec with a pipe (no QProcess in a Qt without threads; `/bin/sh` of
ToaruOS does not know `2>&1`, so no popen).

State (2026-12-20): **all the 588 sources of Qt are compiled by cmm** (the last 3, `qdrawhelper.cpp`,
`qcryptographichash.cpp`, `qdumper.cpp`, were compiled by g++ till 2026-12-20); qedit, the screen driver, the
window of the desktop, the additions to the libc and the runtime are compiled by cmm. qedit
opens its window in the desktop of ToaruOS (a window of Yutani with the decorations of the
system): the menu bar, the docks, the tabs, the editor with the colours of the syntax.
The main window fills the window of the desktop (`CMFB_SIZE`), without the title bar and the
mouse cursor of QWS. The keyboard and the mouse work (the menus, the shortcuts; tried in QEMU:
keys by `sendkey` of its monitor, the mouse by `input-send-event` of QMP with absolute
positions - `mouse_move` of the monitor does not reach the absolute mouse of ToaruOS).
Not tried yet: the dialogs.

**Qt in shared libraries** (2026-12-20): `QT_SO=1 CHECK=1 sh tests/build-toaru-qt4.sh` - the
sources of Qt by `cmm --pic` (`QT_PIC=1 build-cmm-classes.sh`: `_build/qt4-toaru/cmm-pic`),
`build-qt-so.sh` links `libQtCore.so.4` (corelib, zlib, the codecs) and `libQtGui.so.4` (gui, libpng)
with `-Bsymbolic` (`/lib` of ToaruOS); qedit (`QT_SO=1 build-qedit.sh`, its sources with
`--far-externs`: the data of Qt from the GOT, no copies) is 1.8 MB instead of 25 MB and runs in
the desktop. What it needed: `--pic` and `--far-externs` take the address of a static member of a
class from the GOT (`QString::shared_null` of libQtCore for libQtGui); the objects without
`.eh_frame` (GNU ld left `R_X86_64_NONE` entries); ld.so of ToaruOS (`patch-kernel.py`): the
symbols of the program before the libraries are relocated (`operator new` of the `libstdc++.a` of
the program was 0 for libQtGui), `R_X86_64_NONE` does nothing.

The method is the one of `/abc/boef/qt4-toaru` (Qt by g++) and `/abc/tiny/qt5-toaru`; the
files of the port come from the first.

| file | what |
|------|------|
| `setup.sh` | the sources (`_import/qt-embedded-linux-opensource-src-4.4.3.tar.gz` => `_build/qt4-toaru-src`), the patches, the include tree `_build/qt4-toaru/include` |
| `config/qconfig.h`, `qconfig.cpp` | the configuration: QWS in one process (`QT_NO_QWS_MULTIPROCESS`), 32 bits of colour, bitmap fonts (QPF), one thread (`QT_NO_THREAD`), no codecs of Asia, printer, MDI, effects, ... (the reductions of `../qt4-x11/config`) |
| `cmm-sources.txt` | the 588 sources: the `SOURCES` of the Makefiles of that configuration, the outputs of moc (`moc/DIR/moc_x.cpp`) and of rcc |
| `cmm-compile.sh`, `build-cmm-classes.sh` | one source / all of them by cmm => `_build/qt4-toaru/cmm/*.o`, `cmm-classes.txt` |
| `gxx-compile.sh` | a source by the g++ of the host with the same headers => `_build/qt4-toaru/gxx/*.o`: for the sources that cmm does not compile yet, and for the search of a bug (`QT_GXX="name ..."` of `build-qedit.sh` takes these objects in place of the ones of cmm - they link together) |
| `build-qedit.sh` | qedit and the platform files by cmm, the link => `_build/qt4-toaru/qedit/qedit.bin` |
| `install-qedit.sh` | `/extras/qedit` (the program, `qedit-desktop.sh`), `/extras/qt4/lib/fonts`, `/extras/input` in the tree of the ramdisk |
| `cmfb/` | `cmfb-qws.cpp` (the screen, mouse and keyboard driver of QWS over `cmfb.h`), `cmfb-yutani.c` (a window of the desktop of ToaruOS with its decorations), `cmfb-mem.c` (memory, for tests) |
| `compat/` | `toaru-compat.c` (condition variables, select over poll, mmap of files, ...), `toaru-qsort.c` (the qsort of the libc gives the comparison a copy of the pivot), `toaru-cxx-init.cc` (the streams of libstdc++) |
| `sysroot/include/` | the headers of ToaruOS with the additions of the port |
| `kr2ansi.py` | the function definitions of the old style of C of zlib rewritten for cmm |
| `patches/` | the changes of the sources of Qt (the port; what cmm does not compile; errors of the sources) |

How it is compiled and linked:

* cmm reads the headers of ToaruOS (`sysroot/include`, with `../toaru-compile/include` before
  them: `_cheader.h` with `__redirect (stat, __statns)` as cmm reads it) and the headers of the
  libstdc++ of the cross gcc for ToaruOS (`TOARU_GCC_LOCAL`, gcc 10.3; its predefined macros
  are asked once: `_build/qt4-toaru/predef.h`). The compiler driver of that gcc compiles nothing.
* the link (GNU ld): a dynamic program at 0x40000000 with `/lib/ld.so`, `crt0.o` / `crti.o` /
  `crtn.o` and `libc.so`, `libtoaru_yutani.so`, `libtoaru_decorations.so` of cmm, `libm.so`
  of the ISO, and statically `libstdc++.a`, `libgcc.a`, `libgcc_eh.a`, `crtbegin.o`, `crtend.o`
  of the cross gcc.

A program linked without `-fPIC` objects (libstdc++.a, crtbegin.o) refers to the variables of
`libc.so` (`stderr`, `stdout`, `errno`) through copy relocations; the linker needs the sizes of
these symbols. The assembler of cmm (`../asm/code.c`) gives the PUBLIC symbols of data segments
the type object and a size (before: size 0, `stderr` of the program was an empty variable and
`qFatal` fell in `fprintf`).

An error of the libc of ToaruOS found with qview: `fseek` left the position of the last read
of the buffer and `ftell` answered it (`QFile::readLine`: lines of `tools.ini` joined);
`../toaru-compile/patch-kernel.py` corrects `fseek`.

Known limits (2026-12-19):

* a call through a pointer to a method kept in a member (`((d->engine)->*(d->fillrect_func))
  (rt, brush)` of `QPainter::fillRect`, a short cut of QWS) passes the address of the member
  as the object: the short cut is switched off (`patches/qpaintengine_raster.no-fillrect-backdoor.patch`).
* (corrected 2026-12-20) `qbswap <T> (src, dest)` of `qendian.h` took the explicit specialization
  of the pattern with one parameter (the number of the arguments was not checked); two explicit
  specializations without written arguments (`eff_alpha_2` of `qdrawhelper.cpp`): the name of the
  call was replaced by a new one and the old one reported as an address of an overloaded
  function; `d << list [i]` (`qdumper.cpp`): `operator []` of the base `QList <QString>` of
  `QStringList` gave no type - the call was ambiguous (`tests-libsrc/tpl-qt4.cc`).
* a variable declared in the condition of `if` stays known after the statement
  (`cmfb-qws.cpp`: the name was changed).
* an array defined in a header that a source of C includes gets its data only where it is
  used (`trees.h` of zlib: `kr2ansi.py` puts it into the source).
