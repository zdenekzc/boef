# Qt 4.4.3 pro ToaruOS (hybridní nástroj)

Cíl: Qt 4.4.3 (Embedded/QWS) přeložené pro ToaruOS a běžící v něm; nejdřív malá okna
(`hello4`), potom qview. Tady jsou soubory, které k tomu vznikly při pokusech v
`/tmp/toaru-exp` a v `/abc/qt-headers`.

## Stav

* `hello4` (okno s labelem, řádkem a tlačítkem) **běží v ToaruOS** a srovnávací test
  prošel: texty `W`, `Wo`, … `World`, první hash obrazovky `8310e6c7` je shodný s
  referenčním hostitelským během, klik na tlačítko dorazil (`clicked, text "World"`),
  label se změnil na `Hello World`.
  Druhý hash (`e0946e9c` místo `8c097827`) se liší – na obrazovce je v tom okamžiku
  jiný stav blikajícího kurzoru/fokusu než v referenci; obsah oken je správný
  (`tests/hello4-toaru.png`).
* **qview běží v grafickém desktopu ToaruOS** (Yutani, tapeta, panel;
  `tests/qview-toaru.png`): menu File/Edit/View/Run/Demo/Tabs/Jump, postranní panely
  Project/Classes/Navigator/Tree/Input/Variables/Files, editor s taby. Okno qview je
  skutečné okno Yutani – `cmfb/cmfb-yutani.c` (frame buffer = backing buffer okna,
  `yutani_flip_region`, `yutani_poll_async`; klient Yutani ze zdrojů ToaruOS
  `src/lib/`). Postaveno s `USE_CMM` (integrace překladače: `cmm/comp.cc`,
  `cmm/qt-comp.cc`, `c2cpp.cc`, `cmm_parser/product/lexer` z qt-headers), ale bez
  `USE_QT5`, `USE_DBUS`, `USE_XLIB`, `USE_QT_IMPORT` (QUiLoader je v QtUiTools, které
  Qt4 build nemá) a bez odstraněných backendů `c2c*`, `c2py*`, `basic*`.
  qview úpravy pro Qt4/ToaruOS jsou v `patches/qview-qt4-toaru.patch`
  (`QMenu::setToolTipsVisible` jen pro Qt5, QUiLoader pod `USE_CMM`, `USE_CMFB`:
  `cmfb_qt_init()` + `QApplication::GuiServer`).
  build: `TOARU_QTBUILD=... TOARU_SRC=... sh scripts/build-qview.sh`
  (výsledek `qview-toaru.bin`, `BACKEND=yutani|mem`).
* Qt je statické, QWS v jednom procesu (`QT_NO_QWS_MULTIPROCESS`), displej přes
  `cmfb` (`cmfb-yutani.c` = okno desktopu, `cmfb-mem.c` = paměť a skript pro testy).
* Z Qt se staví jen `libQtCore.a` a `libQtGui.a` (bez WebKitu, Phononu, SVG,
  OpenGL, D-Bus, FreeType, accessibility, Qt3 support; QPF bitmapové fonty).
  Linuxové QWS ovladače vyřazuje configure (`-no-gfx-linuxfb`, `-no-gfx-multiscreen`,
  `-no-kbd-tty`, `-no-mouse-pc`, `-no-mouse-linuxtp`), takže se Makefily nemusí
  filtrovat.
* Z Qt se staví jen `libQtCore.a` a `libQtGui.a` (bez WebKitu, Phononu, SVG,
  OpenGL, D-Bus, FreeType, accessibility, Qt3 support; QPF bitmapové fonty).

## Jak to funguje

### Dynamické linkování a dekorace

qview je **dynamický** ToaruOS program (built `hybrid/toaru-gxx-dyn`): hostitelský
g++ překládá, Qt a libstdc++/libgcc zůstávají statické, ale libc je `libc.so` a program
startuje přes `/lib/ld.so` na adrese `0x40000000` (ld.so je na `0x3F000000`). Jen
takový program má funkční `dlopen` — statická `libc.a` obsahuje jen stub, skutečný
`dlopen` je v ld.so. Tomu odpovídá i `libtoaru_decorations.so`, která načítá téma
`libtoaru_decor-fancy.so` přes `dlopen`.

- Ze stock ramdisku se do `$SYSROOT/dyn` extrahuje `libc.so`, `ld.so`, `libm.so`,
  všechny `libtoaru_*.so` a `libgcc_s.so` (dělá `make-sysroot.sh`/`run-toaru.sh`).
- `qsort.o` z `compat/` se přidává i do dynamického odkazu: `libc.so` má stejný
  rozbitý qsort jako `libc.a` (kopie pivotu) a Qt by se zacyklil.
- Qt okno je `Qt::FramelessWindowHint`; rám kreslí `cmfb-yutani.c` do horních
  `decor_bounds.top_height` řádků Yutani okna (`render_decorations`), Qt kreslí
  do bufferu posunutého o titulní lištu a `cmfb_flush` posouvá souřadnice.
  Myš v liště dostává `decor_handle_event()` (tažení, tlačítka, resize), zbytek Qt.

## Qt 4.4.3 pro ToaruOS (statická část)

Hybridní nástroj (`hybrid/toaru-gcc`, `hybrid/toaru-gxx`): překládá **hostitelský
gcc/g++** (současný C++ v režimu `gnu++98 -fpermissive`, jak Qt 4.4.3 potřebuje) proti
**hlavičkám ToaruOS** a linkuje s **cílovým runtime z cross gcc_local** (libstdc++,
libgcc, crtbegin/crtend) a s **libc ToaruOS** ze sysrootu. Výsledek je statický ELF
na adrese `0x3F000000`, zarovnaný `toaru-elfpad.py` (kernel ToaruOS mapuje PT_LOAD
stránkově).

Bez hybridu by šel použít i samotný `gcc_local` (cross gcc 10.3.0 x86_64-pc-toaru),
ale hybrid je rychlejší a používá současný kompilátor; runtime je stejně cílový.

### Co Qt 4.4.3 na ToaruOS potřebovalo

`compat/toaru-compat.c` (do `libtoaru-compat.a`, linkuje se před `libc.a`):

* pthready: condition variables nad mutexem a `usleep`, `pthread_self` přes `gettid`,
  klíče/once, cancel/detach/sched stuby;
* `select`/`pselect` nad `poll` (ToaruOS má 32bitový `fd_set`), `sysconf`
  (`_SC_CLK_TCK = 1000000`, protože `times()` v ToaruOS vrací **mikrosekundy** –
  bez toho Qt posouvá časovače do minulosti a ty vyhoří hned);
* `mmap`/`munmap`: ToaruOS nemá mapování souborů, soukromé mapování je tedy
  `malloc` + `pread` (QPF fonty se mapují read-only);
* `sincos`/`sincosf`, `getgrgid`, inotify/shm/fenv/dl stuby, hlavičkové doplňky.

`compat/toaru-qsort.c` nahrazuje `qsort` v `libc.a` (archivní člen `qsort.o`):
libc ToaruOS předává komparátoru **kopii pivotu**; Qt `qt_cmp_si` řadí stejné klíče
podle adresy prvku, s kopií na zásobníku dostane nekonzistentní pořadí a quicksort
libc se zacyklí (reprodukováno i na hostiteli). Nahrazení je heapsort, který
porovnává jen prvky v poli.

`patches/qeventdispatcher_unix.pipe-drain.patch`: `fcntl(F_SETFL, O_NONBLOCK)` v
ToaruOS nic nedělá (jen F_GETFD/F_SETFD), takže „vysávání“ budicí roury
`while (read(...) > 0);` zablokuje. Stačí jedno `read` (flag `wakeUps` zaručuje
zápis).

`cmfb/cmfb-mem.c` (přejato z `/abc/qt-headers/qt4/`, upraveno pro ToaruOS):

* skript se parsuje ručně (`words()`), protože `sscanf` v ToaruOS umí jen `%d`/`%u`
  (žádné `%s`/`%*s`);
* příkaz `b64`: vypíše RGB pixely jako base64 (`b64 W H` … `b64 end`) – snímek
  obrazovky přes sériovou linku z headless VM; `scripts/b64-to-ppm.py` z logu udělá
  PPM.

### Mkspec a build Qt

`mkspec/qmake.conf` + `qplatformdefs.h` se vloží do zdrojů Qt jako
`mkspecs/qws/linux-toaru-g++/`. `QMAKE_CC/CXX` ukazují na `$(TOARU_QT_BIN)/toaru-gcc`
a `toaru-gxx`, takže při `make` musí být `TOARU_QT_BIN` v prostředí (např.
`/abc/boef/qt4-toaru/hybrid`).

Konfigurace (shadow build):

```sh
export TOARU_QT_BIN=/abc/boef/qt4-toaru/hybrid
export TOARU_GCC_LOCAL=/abc/tiny/_library/gcc_local
export TOARU_SYSROOT=/tmp/toaru-exp/sysroot-flat
export LD_LIBRARY_PATH=$TOARU_GCC_LOCAL/x86_64-pc-linux-gnu/x86_64-pc-toaru/lib:$TOARU_GCC_LOCAL/lib
$QT_SRC/configure -embedded toaru -confirm-license -static -release -fast \
   -no-qt3support -no-webkit -no-phonon -no-phonon-backend -no-svg -no-xmlpatterns \
   -no-opengl -no-openssl -no-dbus -no-nis -no-cups -no-iconv -no-glib -no-accessibility \
   -no-freetype -qt-zlib -no-libtiff -no-libmng -no-libjpeg -qt-libpng -no-gif \
   -no-mmx -no-3dnow -no-sse -no-sse2 -nomake examples -nomake demos -nomake tools \
   -nomake docs -depths 32 -D QT_NO_QWS_MULTIPROCESS -prefix <install>
make -j4 sub-moc sub-rcc sub-uic
make -j4 sub-corelib sub-gui
```

Linuxové QWS ovladače, které ToaruOS nemá, vyřadí už configure:
`-no-gfx-linuxfb -no-gfx-multiscreen -no-kbd-tty -no-mouse-pc -no-mouse-linuxtp`
(ověřeno: `qscreenlinuxfb_qws.cpp`, `qmousepc_qws.cpp`, `qmouselinuxtp_qws.cpp`
v Makefile nejsou). Dnotify (`qfilesystemwatcher_dnotify.cpp`) se naopak zkompiluje
díky doplněným konstantám v `sysroot/include` (`F_NOTIFY`, `DN_*`, `SIGIO`, `si_fd`,
`dirfd`); za běhu `fcntl` vrátí -1, takže QFileSystemWatcher jen nemá dnotify engine.
`cmfb_qt_init` nastavuje `QWS_DISPLAY=cmfb`, `QWS_KEYBOARD=none`,
`QWS_MOUSE_PROTO=none`, takže se žádný linuxový ovladač nevytváří.

## Jeden příkaz: tests/run-toaru.sh

```sh
./tests/run-toaru.sh          # vše: sysroot, Qt, qview, ramdisk+kernel(+ISO), QEMU
VISIBLE=0 ./tests/run-toaru.sh  # jen artefakty, QEMU se nespustí
```

Skript ohlásí chybějící balíčky s hintem na instalaci, stáhne ISO 2.3.2 (md5),
z ISO vytáhne `libc.a`, `crt*.o` a zdroje Yutani klienta, postaví sysroot
(`build-compat.sh`), Qt (`build-qt.sh`), qview (`build-qview.sh`, BACKEND=yutani),
zabalí `qview-toaru.bin` + fonty + `qview-desktop.sh` do `/extras` ramdisku
(`_build/ramdisk.tgz`), připraví `_build/kernel.mb` a případně `_build/toaru-qt.iso`,
a spustí viditelný QEMU s desktopem a oknem qview. Zastavení:
`kill $(cat _build/qemu.pid)`.

Starší skripty pro testy paměťového backendu (`cmfb-mem.c`) zůstávají:
`scripts/build-hello4.sh`, `scripts/build-qview.sh` s `BACKEND=mem` a
`scripts/run-headless.sh` (headless, skriptované události, snímek přes `b64`).

## Co dál

* qview: doladit Qt4 chování nad reálným Yutani oknem (klávesy/myš, menu, dialogy).
* hello4: druhý hash po kliknutí (`e0946e9c` vs `8c097827`) – stav blikajícího
  kurzoru/fokusu v okamžiku snímku.
* qview File Open: vlastní dialog nad `QDir` (seznam, Up/Open/Cancel) místo
  `QFileDialog`; ten v Qt 4.4 používá vláknový `QFileSystemModel`/`QFileInfoGatherer`,
  na kterém qview padal. Dialog je součástí `patches/qview-qt4-toaru.patch`.
