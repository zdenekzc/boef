# Qt 4.4.3 compiled by cmm (in progress)

> Taken over from the project `qt-headers` together with the compiler `cmm`. The parts that use
> `qview` (steps 29 and 32: `APP=qview`, `test-qview.sh`, `qview-qws.bin`, `make -C cmm test-qview`)
> need the variant of `qview` for Qt 4, which stays in `qt-headers`; `../qview` here is the Qt 5 program.

Goal: compile Qt 4.4.3 - the classes used by `qview` - by our compiler `cmm` (pasm backend),
with the simplest display backend that a small hobby system could provide.

## Current boef build

The original Qt tree is unpacked into `../_library/qt4-cmm` and is deliberately ignored by Git:
original Qt sources are not committed. Changes needed by cmm are stored there and also as small
patches in `patches/` (04: out-of-line `QTextObjectInterface` destructor, 05: direct construction
of the parent `QModelIndex` in `QTreeViewPrivate::layout`). The compiler sources stay at `47ce919`.

```sh
JOBS=4 sh qt4/build-ref.sh          # minimal QWS configuration, g++ reference
JOBS=2 sh qt4/build-cmm-classes.sh  # objects of required classes into _build/qt4/cmm
JOBS=4 sh qt4/build-weak.sh         # fallback objects for inline/template functions
sh qt4/test-cmm.sh                  # 33 checks
sh qt4/test-mix.sh                  # hello4 with 261 Qt sources from cmm
sh qt4/test-widgets.sh              # QObject, QApplication, QWidget, QTreeView, QTextEdit
```

Verified: 262 of 262 listed sources compiled, 33/33 unit checks, hello4 and widgets4 produce the
expected output on the cmfb backend. The mixed hello4 contains 9008 functions from cmm.

## Backend: QWS over `cmfb.h`

The package `qt-x11-opensource-src-4.4.3` has only the X11 backend. The frame buffer backend
of Qt 4 (QWS, "Qt for Embedded Linux") is in `qt-embedded-linux-opensource-src-4.4.3` - the
same Qt 4.4.3; it is downloaded into `_import` (https://download.qt.io/archive/qt/4.4/).

QWS draws everything with the raster engine of Qt into a frame buffer and needs only a screen,
a keyboard and a mouse driver. Ours are in `cmfb-qws.cpp` over a small C interface `cmfb.h`:

| function | meaning |
|----------|---------|
| `cmfb_open (width, height)` | returns the frame buffer: 32-bit pixels in memory |
| `cmfb_flush (x, y, w, h)` | a rectangle changed |
| `cmfb_poll (&event)` | next keyboard or mouse event, does not wait |
| `cmfb_close ()` | |

A system implements these four functions; `cmfb-mem.c` is the implementation without a screen
(memory, events from a script, pictures to PPM files) used by the tests.

Configuration (`build-ref.sh`): one process (`QT_NO_QWS_MULTIPROCESS` - no sockets, no shared
memory), 32-bit frame buffer, bitmap fonts (QPF, no FreeType), no OpenGL / SVG / WebKit /
Phonon / accessibility / Qt3 support / glib / D-Bus; zlib and libpng from the Qt sources.

## Steps

1. **Reference by g++** (done): `sh qt4/build-ref.sh` builds `moc`, `libQtCore.a` and
   `libQtGui.a` by a current g++ in the mode of 2008 (`-std=gnu++98 -fpermissive`; one
   patch in `patches/`). `sh qt4/test-ref.sh` runs `tests/hello4.cpp` (window, label, line
   edit, button) on the backend: a script types a text and clicks the button, the output
   is compared and the frame buffer is written to `_output/qt4/hello4.ppm`.
   This is the target: the same program must work when the objects of Qt come from cmm.
2. **Census** (done): `sh qt4/census.sh` reads every `.cpp` of QtCore and QtGui that the
   reference build compiles with `cmm.bin --lib-headers --uses` - the headers as library
   headers (declarations only), the source itself with its bodies, tolerantly. The new option
   `--lib-headers` makes every included file a library header (the headers of Qt are in the
   same directories as its sources). Result in `_output/qt4/census.txt`:
   412 sources, 403 read to the end (317 without a skipped item), 9 with a fatal error;
   171 160 declarations and statements read, 233 skipped (0.1 %).
   Reading is not compiling: this is what the parser accepts, the upper bound for the next steps.
3. **First sources compiled by cmm** (done): `sh qt4/test-cmm.sh` compiles the sources listed
   in `cmm-sources.txt` (now `qsize.cpp` and `qpoint.cpp`) by `cmm-compile.sh`, checks that
   each object defines the same functions (symbols) as the object of g++, and links the test
   `tests/tsize.cpp` with the objects of cmm in place of the objects of g++ from
   `libQtCore.a`; the output must be the same.
   The mode is hybrid: the headers of Qt are library headers (layout, symbols and vtables as
   g++ makes them), the functions of the `.cpp` are compiled by cmm. What the compiler learned:
   - methods of library classes defined in the main file are compiled under their symbols
     (also `operator<<`, `operator>>`), with the field offsets of the library layout and
     with an implicit `this`
   - `static inline` functions and function templates of the headers (`qIsNull`, `qAbs`,
     `qMin`...) have no symbol in any object: their bodies are kept and they are compiled
     into the object when the source uses them (directly or through each other)
   - overloads of free functions of the headers, `float` / `double` and `float &` / `double &`
     distinguished; typedefs (`qreal`) in argument types
   - local `union` / `struct` in a function, an object of a class without constructors
   - `s << double (x)` (functional cast after an operator), `p.rx () = x` (assignment to
     a reference returned by a C++ method)
   - inline functions of the headers that have a symbol (methods of classes) are called by
     the symbol and come from an object made by g++ (`-fkeep-inline-functions`); compiling
     them by cmm is a later step

   Not yet: constructors and destructors defined in the sources (step 6), classes of 16 bytes and more
   passed or returned by value (`QRect`, `QLineF`), default arguments of library methods,
   `operator->` of the atomic pointers, fields of non-primary bases.
4. **Census of compiling** (done): `sh qt4/cmm-census.sh` tries to compile every source of
   QtCore and QtGui by `cmm-compile.sh` and writes `_output/qt4/cmm-census.txt`: for a source
   the number of functions (text symbols) of g++, of cmm and common to both, or the first
   error; the most frequent errors at the end. Now: 58 of 412 sources are compiled, and in
   them cmm makes 204 of the 479 functions of g++ (constructors and destructors are missing).
   This is the measure of the next steps - `hello4` needs all of QtCore and QtGui.
   Added in the compiler for this step:
   - overloaded function templates that differ in `const` (`qobject_cast <T> (QObject *)`
     and `(const QObject *)`)
   - `QFlags <E>` is an `int` in the compiled source (`flags |= x`)
   - `typedef void (T::*F) (int);` declares `F` (it declared `T` and hid the class)
   - definitions of methods are matched with the declarations of the class by their symbols
     (overloads, member operators as `QTextStream::operator>> (char &)`)
   - a method of a library class defined in the source is a C++ function for the checks of
     calls (overloads with a different number of arguments)
5. **A Qt program with a part of Qt from cmm** (done): `sh qt4/build-weak.sh` makes a
   fallback object for every object of QtCore and QtGui - the source compiled by g++ without
   optimization (every inline function and template instance it uses is in the object) with
   all symbols made weak. `sh qt4/test-mix.sh` (`make -C cmm test-qt4-mix`) links `hello4`
   from these objects and from the objects of cmm for the sources of `cmm-mix.txt`: a function
   compiled by cmm replaces the weak function of g++, everything else (inline functions,
   template instances, constructors, the sources cmm does not compile yet) is still from g++.
   The program runs on the cmfb backend with the same output and the same picture.
   Now 52 sources of Qt are in the mix: 169 functions of about 42 000 in the program - the
   way is open, the share is small. `sh qt4/mix-select.sh` chooses the list: every source cmm
   compiles is tried alone (52 of 57 pass; the others call a function that does not exist -
   methods of class templates, `va_list`, `try`).
   The mixed build finds wrong code, not only wrong symbols. Found and fixed in this step:
   - `QFlags <E>` of Qt 4 declares a copy constructor, so the ABI passes it by the address of
     a temporary and returns it through a hidden pointer (in Qt 5 it is an int in a register):
     calls of the library and the methods compiled by cmm follow it
   - the result of a function returning an enum has only 32 valid bits
   - `T f ()` and `T f () const` are chosen by the object (`d_func ()` in a const method)
   - a call that no overload of the library accepts is an error (it silently called the
     first declaration)
   - functions of the built-in headers (`memcpy`, `isdigit`) are functions of C

   Limits of the mixed build: a variable `static` in a source exists twice (in the object of
   cmm and in the fallback object) - correct only while all functions that use it come from
   one side; functions with a `QFlags` parameter that are not methods are not adapted.

6. **Constructors and destructors** (done): the constructors and destructors that a source
   defines for the classes of the headers are compiled by cmm under the symbols of g++:
   `C1` and `C2` of a constructor, `D1`, `D2` and (class with a virtual table) the deleting
   `D0` of a destructor - one code with more entries, the classes of Qt have no virtual bases.
   A constructor calls the constructors of the bases (the base object constructor `C2`, with
   the arguments of the initializer or the default one) and of the members in the order of
   the class, stores the pointers to the virtual tables made by g++ (`_ZTV...`, also at the
   offsets of the other bases) and runs the body; a destructor stores the tables, runs the
   body and destroys the members and the bases in the reverse order. Implicit constructors
   and destructors (a class that declares none, but has members or bases that need them) are
   called by their symbols and come from g++.
   The test `tests/tctor.cpp` (in `test-cmm.sh`) uses the classes of `qbytearraymatcher.cpp`
   and `qvalidator.cpp` whose objects are from cmm: objects on the stack and on the heap,
   copies, virtual calls through the tables stored by the constructors, `delete` through a
   pointer to the base.
   Census now: 67 of 412 sources compiled, in them cmm makes 481 of the 567 functions of g++
   (it was 204 of 479). Mixed build: 60 sources, 421 functions in `hello4`.
   Found on the way and fixed:
   - `f (a, b, c)` in a method called the definition of `f (a, b)` of the same source (the name
     was bound to it): the overloads of the class are examined, the virtual one is called
     through the table (`QAbstractEventDispatcher::registerTimer` - endless recursion)
   - `operator= (other)` in a method (the operator of `this`)
   - a call of an overloaded function of the library (`qWarning (const char *, ...)` and
     `QDebug qWarning ()`) reserved place for the result of the wrong overload
   - `HUGE_VAL` in `math.h`

   Not yet in constructors: cleanup of the constructed parts when a constructor throws
   (arrays of objects as members: step 9).

7. **Instances of class templates** (done): `QList <int>`, `QVector <double>`,
   `QHash <QString, int>`, `QMap <int, QString>`... in a compiled source are instances made by
   cmm from the template of the header (the mechanism of the templates of C--: the text of the
   template with the arguments is read again). The instance is a library class: its layout
   is computed, its methods have the symbols of the instance (`_ZN5QListIiE6appendERKi`,
   `_ZNK5QListI7QStringEixEi`) and are called by them. The code of these methods is not made
   by cmm yet - in the mixed build it is in the fallback objects of g++ (every instance a
   source uses is there), so `test-cmm.sh` links the fallback objects of its sources too.
   `QFlags <E>` stays an int.
   With the instances:
   - `a [i]` of an object of a library class calls its `operator []` (chosen by the argument
     and by `const` of the object); the result has the type of the operator (`list [i].length ()`,
     `list [i] = x`). Before, `a [i]` with a reference to an object was silently compiled
     as an index of a pointer.
   - a value passed to `const int &`, `const double &`, `T * const &` (`list.append (3)`,
     `list << x + 1`): the address of a temporary
   - `template <class Key, class T>` of a library header lost its second parameter (the
     keyword `class` after a comma was left out as in `f (int, class X *)`)
   The test `tests/tlist.cpp` uses `qobjectcleanuphandler.cpp` (a `QList <QObject *>`) from cmm.
   Census now: 83 of 412 sources compiled, 713 of the 834 functions of g++ (it was 67 sources,
   481 of 567). Mixed build: 75 sources, 647 functions in `hello4`.

   Not yet: nested classes of instances by value (`QList <T>::iterator`, `foreach`), instances
   whose argument cannot be written in a symbol, other operators of objects (`*it`, `++ it`,
   `|=`), the code of the instances compiled by cmm.

8. **Conversions of arguments** (done): the most frequent error of the census after step 7
   was a call that no overload accepts. Added to the choice of the function and to the call:
   - conversion operators of library classes: `QString::fromLatin1 (byteArray)`
     (`QByteArray::operator const char * ()`, symbol `_ZNK10QByteArraycvPKcEv`),
     `model->rowCount (persistentIndex)` (`operator const QModelIndex & ()`),
     `item->setData (icon, role)` (`QIcon::operator QVariant ()`)
   - `using Base::f;` in a class: the functions of the base are not hidden
     (`menu->addAction (action)`, `stringList.indexOf (QLatin1String ("x"))`)
   - `T b (a)`, `T (a)` of a class without a declared copy constructor (`QRect`, `QChar`):
     the implicit one - a copy of the bytes, or the constructor made by g++
   - a parameter `const QList <T> &` (also through a typedef as `QModelIndexList`) of a function
     of a header is the instance; `template <class T> class QList;` repeated after the
     definition does not hide the definition
   Census now: 93 of 412 sources compiled, 914 of the 1054 functions of g++.
   Mixed build: 83 sources, 816 functions in `hello4`.

9. **Bit fields, arrays of objects, enums in overloads** (done):
   - bit fields of library classes (`uint resolve_mask : 28`, `bool d : 1`, an enum in 2 bits):
     the layout keeps the first bit and the width; a bit field is read and written through the
     unit of its declared type (shift and mask; `=`, `|=`, `++`, initializers of constructors).
     Test `tests/tbits.cpp` (methods of `tbits-cmm.cpp` by cmm, the program by g++).
   - a member that is an array of objects of a library class, also with more dimensions
     (`QBrush br [NColorGroups] [NColorRoles]` in `QPalettePrivate`): the constructor calls
     the default constructor of every element, the destructor destroys them from the last one
     (the elements were left zero - a crash later)
   - a value of an enum is accepted only by a parameter of the same enum: `QBrush (Qt::black)`
     is `QBrush (Qt::GlobalColor, Qt::BrushStyle)`, it was compiled as `QBrush (Qt::BrushStyle)`
   - `sh qt4/mix-bisect.sh name` finds the wrong functions of a source that fails in the mixed
     build: the program is linked and run with one function of cmm at a time. The two errors
     above were found by it in `qpalette.cpp`.
   Census now: 104 of 412 sources compiled, 1142 of the 1299 functions of g++.
   Mixed build: 89 sources, 945 functions in `hello4`.

10. **Objects by value** (done): arguments, parameters and results that are objects of trivially
   copyable classes follow the ABI of System V in both directions:
   - at most 16 bytes: in registers by eightbytes - an eightbyte of `float` / `double` members
     in an xmm register, another one in an integer register (`QSize`, `QPoint`, `QRect`: rax and
     rdx; `QPointF`, `QSizeF`: xmm0 and xmm1; mixed classes)
   - more than 16 bytes (`QRectF`, `QLineF`): arguments on the stack, the result through a
     hidden pointer
   - a method of a library class compiled by cmm takes such parameters from the registers
     or from the stack (it expected an address) and returns a 16-byte result in two registers
   Test `tests/tvalue.cpp`: methods and their caller compiled by cmm and by g++ in the three
   combinations.
   Also: static members of library classes have their symbols (`QWidget::staticMetaObject`),
   the check of `Q_OBJECT` in `qobject_cast <T>` makes no code.
   Census now: 117 of 412 sources compiled, 1598 of the 1790 functions of g++.
   Mixed build: 104 sources, 1385 functions in `hello4`.

11. **Function templates, `Q_GLOBAL_STATIC`, objects as conditions** (done):
   - overloaded function templates: the candidates are compared by the classes of their
     parameters (`qstyleoption_cast <T> (const QStyleOption *)` / `(QStyleHintReturn *)`); an
     explicit specialization (`qSwap <QString>` of `Q_DECLARE_SHARED`) is used only for its type
   - tokens of a macro have the position of its use: `Q_GLOBAL_STATIC (T, name)` in a source
     declares a variable and a function of the source (they were taken as declarations of
     `qglobal.h`, where the macro is defined)
   - an object of a library class used as a condition or as a number / pointer calls its
     `operator !` or conversion operator: `if (! atomicPointer)`, `T * p = atomicPointer`,
     `return atomicPointer`, `int n = atomicInt`. Before, the address of the object was
     used without any error; a class without such an operator is an error now.
   - `QBasicAtomicPointer <T>` is an instance as the other templates; `static_cast <const T *>
     (p)->member`
   Test `tests/tglobal.cpp` (`Q_GLOBAL_STATIC`, atomic objects in conditions).
   Census now: 126 of 412 sources compiled, 1958 of the 2174 functions of g++.
   Mixed build: 110 sources, 1545 functions in `hello4`.

12. **More of the sources, more silent errors found** (done):
   - `T (x)` with a qualified name of an enum or of a typedef is a cast
     (`Qt::FocusPolicy (n)`, `Qt::KeyboardModifiers (m)`), `::f (x)` is a call of `f`
   - variables declared in headers are extern (`qt_screen`); `static const` variables of headers
     with a value are constants (`Q_PI`, `QLAYOUTSIZE_MAX` - with storage when the address is
     needed); `errno.h`, `fcntl.h`, `float.h`, `locale.h` among the built-in headers
   - explicit specializations of function templates chosen by the explicit arguments of the
     call (`qobject_cast <QStyleFactoryInterface *>` of `Q_DECLARE_INTERFACE`)
   - operators `&`, `|`, `^`, `&=`, `|=`, `^=`, `%=`, `<<=`, `>>=` of classes (`region & mask`
     was compiled as an AND of two addresses); an operator of numbers applied to an object
     is an error now (`stream << x` without a usable `operator <<`)
   - a function of the source that returns a small object (`QSize`, `QRect`) and is called from
     the same source: the registers with the object are stored to the frame (they were used
     as an address)
   - `return c ? a : (a & b)` with a cleanup of local objects: the flags of the conditional
     temporaries were not reserved
   Test `tests/tregion.cpp`. `CMM_WRAP` of `cmm-compile.sh` runs the compiler in a debugger.
   Census now: 155 of 412 sources compiled, 2649 of the 2970 functions of g++.
   Mixed build: 131 sources, 1934 functions in `hello4`.

13. **Classes of the sources, order of members** (done):
   - members declared together (`int alloc, begin, end;`) were laid out as `alloc, end, begin`
     (the parser inserted every further declarator right after the first one) - wrong offsets
     in `QListData::Data` and in every class with such members. Test `tests/tfields.cpp`.
   - a class defined in a compiled source (with `Q_OBJECT`: its code of moc is in an included
     file and comes from g++): methods, constructors and static members have the symbols of
     C++ (`_ZN9QTipLabel11qt_metacallEN11QMetaObject4CallEiPPv`, `staticMetaObject`); a class
     of a source with more base classes is an error (only the first base was in the object)
   - nested classes in symbols and in arguments of templates by their names in the source
     (`QList <QInputMethodEvent::Attribute>`, `QMap <Qt::DropAction, QPixmap>`)
   - `x = y` of a class without `operator =` whose members are numbers and pointers is a copy
     of the bytes (`QModelIndex` - it has a copy constructor only)
   - the address of a function of a header is its symbol (`stream << hex`); an object given
     for flags is converted by its `operator int ()` (`QFlag (n)`)
   Census now: 160 of 412 sources compiled, 3059 of the 3395 functions of g++.
   Mixed build: 149 sources, 2770 functions in `hello4`; no source runs wrong.

14. **`foreach` and other constructs of the sources** (done):
   - `foreach (T x, container)` / `Q_FOREACH`: the macro of Qt needs `__typeof__` and statement
     expressions, so the compiled source is rewritten before parsing (as the range `for` of C--)
     to a loop over a copy of the container: `{ C c = container; for (int i = 0; i < c.size ();
     i ++) { T x = c.at (i); body } }` - for the containers with `size ()` and `at ()` (`QList`,
     `QVector`, `QStringList`)
   - **the reference build was wrong here**: the `Q_FOREACH` of Qt 4.4.3 runs its body only once
     when compiled by g++ 9 and newer (`break` in a statement expression of the `for` header).
     `patches/02-gcc-foreach.patch` replaces the macro by an equivalent one without statement
     expressions; the reference and the fallback objects were rebuilt. (`build-ref.sh` also made
     its compiler wrapper call itself through ccache.)
   - rewritten in the same pass: `for (int i = 0, n = f (); ...)` (the variables are declared
     before the loop in a block), `namespace { ... }` (its declarations), `extern T f ();` and
     `extern T v;` in a function (moved before the function)
   - `struct timespec * t`, `struct tm x;` in a source; `time.h` and `sys/time.h` with the
     structures of Linux
   - a class with an implicit destructor only (`QStringList : QList <QString>`) was not destroyed:
     a class is not trivial when its base is not; the instance is the base class in the layout
   - a function declared in a header and defined in a source is exported under its symbol of
     C++ (`_Z5qFreePv`; it was `qFree`, so the function of g++ stayed in use - also in the
     tests `tglobal` and `tforeach`, which test the code of cmm only now)
   Test `tests/tforeach.cpp`.
   Census now: 164 of 412 sources compiled, 3201 of the 3559 functions of g++.
   Mixed build: 150 sources, 2832 functions in `hello4`; no source runs wrong.

15. **Smart pointers and iterators** (done): operators `->`, unary `*`, `++`, `--` of library
   classes: `d->group->addAction (this)` with a `QPointer <QActionGroup>`, `(*it).r2`,
   `it->name`, `++ it`, `ci ++`, `*i = *i + 1` with iterators of `QList <T>` (local objects of
   the nested classes of the instances). `p->member` with an object `p` is read as
   `(p.operator-> ())->member`. Test `tests/titer.cpp`.
   Errors of the generator name the line of the source (`Unknown field x, line n`).
   `build-ref.sh` writes a log for every run (`make-<time>.log`): a later, partial build of the
   reference no longer hides the compile commands of the other sources from `build-weak.sh`
   and `cmm-census.sh`.
   Census now: 176 of 412 sources compiled, 3785 of the 4220 functions of g++.
   Mixed build: 160 sources, 3239 functions in `hello4`; no source runs wrong.

16. **Templates of functions calling each other, pointers to bases** (done):
   - an instance of a function template kept the name of the template only in its own
     declaration: `qDeleteAll (const Container & c) { qDeleteAll (c.begin (), c.end ()); }`
     called itself (the text of the instance had every `qDeleteAll` renamed); now the inner call
     chooses and instantiates `qDeleteAll (ForwardIterator, ForwardIterator)`
   - a conversion operator to a pointer is accepted for a pointer to a base class
     (`connect (pointer, ...)` with a `QPointer <QUndoGroup>` for `const QObject *`)
   Census now: 192 of 412 sources compiled, 4412 of the 4959 functions of g++.
   Mixed build: 170 sources, 3632 functions in `hello4`; no source runs wrong.

17. **The code of moc, `foreach` with iterators, `const` objects** (done):
   - the output of moc included in a source (`#include "x.moc"`, `#include "moc_x.cpp"`) is a
     part of the source, as for g++: `qt_metacall`, `qt_metacast`, `metaObject`, the signals
     and the data of the meta object are compiled by cmm. Needed for it: a static member object
     defined with a list of values (`const QMetaObject T::staticMetaObject = { { &Base::
     staticMetaObject, strings, data, 0 } };` was all zeros), `char t [] = { "text" };`
   - `foreach` is a loop with the const iterators of the copy of the container, as the macro
     of Qt (`begin () const`, `end () const`, `!=`, `*`, `++`): the functions it calls are
     those of the object of g++, and every container works (`QSet`, `QHash`, `QMap`)
   - `const T x;` and a member used in a const method are const objects for the choice of
     `f ()` / `f () const` and of `operator - (x)` / `operator - (x) const`
   Census now: 193 of 412 sources compiled, 4688 of the 5019 functions of g++.
   Mixed build: 176 sources, 4169 functions in `hello4`; no source runs wrong.

18. **Arrays of pointers, `a < int (b)`, enums for `QVariant`** (done):
   - a member `T * a [n]` was laid out as one pointer (`QAction * actions [NCountActs]` in
     `QLineEditPrivate`: every member after it was 48 bytes too low). The test of the layouts
     with Qt 5 has no such class; `tests/tfields.cpp` has one now.
   - `a < int (b)` and `a > int (b)` in a function are comparisons with a cast (the parser took
     `<` for a template bracket and stopped: the body of `qvariant_cast <T>` was not read, so
     `qvariant_cast <QColor> (v)` was not a template call)
   - a value of an enum converts to a class by a constructor with an `int` (`setData
     (Qt::Unchecked, role)` with a `QVariant`); a function template named by a friend
     declaration of a class is looked up in the namespace
   Census now: 202 of 412 sources compiled, 5129 of the 5472 functions of g++.
   Mixed build: 183 sources, 4533 functions in `hello4`; no source runs wrong.

19. **Unary operators, numbers from objects, structures of C** (done):
   - `- point`, `+ x`, `~ x` with an object: a member operator, or a function `operator - (const
     T &)`
   - an object with a conversion to a number in an operator of numbers
     (`button->shortcut () & mask`: `QKeySequence::operator int ()`)
   - `T::member` with a qualified name as a variable (`QScreen::d = depth`, `Base::d_ptr` in a
     method)
   - `struct stat64 st; ::stat64 (name, & st)`: a structure and a function of the same name
     (cmm has one space of names): the built-in `sys/stat.h` declares `__cm_struct_stat64` and
     the parser uses that name after `struct`
   Census now: 213 of 412 sources compiled, 5653 of the 6007 functions of g++.
   Mixed build: 192 sources, 4946 functions in `hello4`; no source runs wrong.

20. **`QVarLengthArray`, system types, members of instance types** (done):
   - the default value of a template parameter can be on another declaration of the template
     (`template <class T, int Prealloc = 256> class QVarLengthArray;`); `sizeof` in the size of
     an array member (`char array [sizeof (qint64) * ...]`)
   - a member whose type is an instance is laid out by the instance (`QPair <int, int>` -
     the pattern has members of the types `T1`, `T2`)
   - built-in `pthread.h`, `sys/types.h`, `sys/select.h`, `sys/ipc.h`, `sys/shm.h` (the sizes
     of `pthread_mutex_t`, `fd_set`...: classes with such members had no layout)
   - `* p` with a pointer to an object is the object for the choice of an overload
     (`QThread (* new QThreadPrivate (data))` called `QThread (QObject *)`)
   Census now: 220 of 412 sources compiled, 5808 of the 6149 functions of g++.
   Mixed build: 197 sources, 5045 functions in `hello4`; no source runs wrong.

21. **Members declared with a body** (done): `union { ... } data;`, `struct { ... } simple;`,
   `struct Shared { ... } * shared;` as members of library classes. The parser reads the name
   after the class as a statement; at the end of the enclosing class it is made a member of
   that type, so its members are known in expressions (`ct.argb.alpha`, `d.data.shared->ref`,
   `event->simpleData.state`) and the layout has one rule for all members. `tests/tfields.cpp`
   has such a class.
   Found with it (the mixed build of `qcolor.cpp` ran wrong):
   - **the preprocessor replaced the arguments of a macro twice**: an argument with the name
     of another parameter - `Q_MAX_3 (r, g, b)` of a macro `Q_MAX_3 (a, b, c)` - gave
     `r, g, g`. The error was in `utils/envio.cc` for every program of cmm, not only for Qt.
   - a copy of an object used its size rounded to 8 bytes (`ct.argb = color.ct.argb` with a
     structure of 10 bytes wrote behind the object)
   Census now: 226 of 412 sources compiled, 6305 of the 6655 functions of g++.
   Mixed build: 201 sources, 5378 functions in `hello4`; no source runs wrong.

22. **Operator templates of headers** (done): `stream << list`, `in >> d->values` - the operators
   of `QDataStream` for `QList`, `QVector`, `QMap`, `QHash`, `QSet` are function templates of
   `qdatastream.h`. For `<<` and `>>` with an instance of a class template on the right the
   compiler makes the instance of the operator template whose second parameter is that template
   (a local function of the object, as other instances of function templates).
   - `typename QVector <T>::const_iterator it` had no type, so `s << *it` chose a wrong operator
     without an error (a `QString` written as a `QChar`); the declaration now has the named type
   - `tests/tstream.cpp`: containers written and read by functions of cmm, the same bytes as g++
   Census now: 230 of 412 sources compiled, 6789 of the 7147 functions of g++.
   Mixed build: 202 sources, 5451 functions in `hello4`; no source runs wrong.

23. **qSort, qLowerBound, objects by value in functions** (done): the templates of
   `qalgorithms.h` with function objects (`qLess <T> ()`) and pointers to functions.
   - deduction of template arguments: a temporary object, the name of a function (a typedef of
     the pointer type is declared for the text of the instance), `c.begin ()` by const of the
     object (also of a member in a const method)
   - an instance of a pattern in a namespace is read in that namespace
     (`QAlgorithmsPrivate::qSortHelper` calls its neighbours without the name)
   - `less (a, b)` with an object calls its `operator ()` (it was a jump to the address of the
     variable); a call through a pointer of a typedef type passes references as addresses
   - **ABI error**: a function (not a method) with a trivial object by value - `int area
     (QSize s, int k)` - took it by the convention of C--, the callers of g++ crashed. The
     function and its calls from cmm now pass the object as C++ (also `QFlags` parameters)
   - text of instances: `int n = 0, m = 1;` lost `m` (an error for all programs of cmm);
     `T low = a, high = b;` with `T = int *` declared `high` as an int
   - after an instance of the specialization `qSwap <QString>` a call of `qSwap` with another
     type was bound to it
   - `tests/tsort.cpp`: the same output as g++
   Census now: 230 of 412 sources compiled, 6789 of the 7147 functions of g++.
   Mixed build: 206 sources, 5648 functions in `hello4`; no source runs wrong.

24. **Types of a class in definitions outside of it, pointers to functions** (done):
   - `QDirIterator::QDirIterator (const QString & path, IteratorFlags flags)`: a type of the
     class named without the class in the parameters of a definition had no type - the
     function got no symbol and **was not compiled, without an error** (the fallback of g++
     was used). The parameters get their types when the class of the definition is known;
     about 110 more functions are compiled
   - a call through a pointer to a function with an object result
     (`(*QFilePrivate::encoder) (fileName)`) passed no place for the result
   - `::f (x)` in a method with a member of the same name called the member
   - `FILE *` in symbols is `_IO_FILE` as in glibc (`QFile::open (FILE *, ...)`)
   - `new X (...)` with `class X;` of a header and the class itself in the source
   - built-in `sys/types.h` includes `sys/select.h` (`FD_SETSIZE`)
   - `run-app.sh`: the tests remove the font data base of Qt (`/tmp/qtembedded-0/fonts/fontdb`)
     before a run - a program with wrong code left a broken one and then every program,
     also the reference one, drew its texts as boxes
   - `tests/tptr.cpp`: the same output as g++
   Census now: 231 of 412 sources compiled, 6903 of the 7172 functions of g++.
   Mixed build: 209 sources, 5905 functions in `hello4`; no source runs wrong.
   Not solved: copies that g++ omits (`return list;`, `T x = f ();`) need the copy
   constructors of template instances, which the fallback objects of g++ do not have
   (qsidebar, qtablewidget, ...); `va_list` in symbols (`QString::vsprintf`); static functions
   with a body in a private header (`normalizeTypeInternal`).

25. **Implicit copy constructors** (done): `T::T (const T &)` of a class that does not declare
   it (`QPair <QString, int>`, a structure with a `QString`) is made by cmm - a weak function
   that copies the bytes of the object and calls the copy constructors of its bases and
   members. A C++ compiler emits it only where it is used, so a call of cmm (`return pair;`)
   had no definition. Not made (the symbol stays undefined): classes with virtual methods,
   members that are arrays of objects with constructors.
   - `build-weak.sh`: the fallback objects are compiled with `-fno-elide-constructors`, so
     that they have the copy constructors of template instances for the copies that cmm
     makes and g++ omits (`return list;`, `T x = f ();`)
   Census now: 231 of 412 sources compiled, 6903 of the 7172 functions of g++ (unchanged).
   Mixed build: 213 sources, 6105 functions in `hello4`; no source runs wrong.

26. **Tables with their structure, casts in for, qobject_cast, objects as conditions** (done):
   - `static const struct [X] { ... } table [] = { ... };` - the text is changed before parsing
     to `struct X { ... } ; static const X table [] = { ... };` (about 11 sources)
   - `for (init; int (x) != y; step)`: `T (x)` in the header of a for statement is a cast
   - an instance of an explicit specialization (`qobject_cast <QWidget *>`) had the name of
     the template; after its first call `qobject_cast <X *> (o)` was read as a comparison.
     Such instances have their own names
   - `delete obj` with an object that converts to a pointer (`QAtomicPointer <T>`) deleted the
     address of the object itself; the conversion operator is called
   - an object as a condition inside an expression (`n + (obj ? 10 : 0)`, `obj && x`, `! obj`):
     the call of its conversion operator destroyed the left operand
   - `tests/ttable.cpp`: the same output as g++
   Census now: 242 of 412 sources compiled, 7184 of the 7456 functions of g++.
   Mixed build: 222 sources, 6343 functions in `hello4`; no source runs wrong.

27. **Unions, qobject_cast and qFindChild in more cases, local types with variables** (done):
   - **a union of the compiled source was laid out as a struct** (members one after another,
     `sizeof` 16 in place of 8; `u.d = 1.0` did not change `u.bits`) - an error for all
     programs of cmm
   - `f (T, T)` and `f (T1, T2)` for two arguments of one type were ambiguous
     (`qYouForgotTheQ_OBJECT_Macro` of `Q_OBJECT`): `qobject_cast <X *>` with a class of the
     source that has `Q_OBJECT` was silently not instantiated. The pattern with fewer
     parameters wins
   - the definition of a function template takes the default values of its earlier
     declaration with the same parameter types (`qFindChild <T *> (w)`)
   - `union { ... } u;`, `enum { A, B } mode = A;`, `struct P { ... } p, * q;` in a function are
     split into the type and its variables in the text - also in the text of an instance
     (`qFindChildren`)
   - `Unsupported expression` has its line
   Census now: 249 of 412 sources compiled, 7630 of the 7919 functions of g++.
   Mixed build: 228 sources, 6664 functions in `hello4`; no source runs wrong.

28. **Temporaries of default arguments, bases without virtual methods, casts of objects** (done):
   - "temporary objects exceed frame reservation": no place was reserved for the temporaries
     of default arguments evaluated at a call (`f ()` with `const QString & s = QString ()`)
     and of member initializers of a class of the source (`format (QLatin1String ("%p%"))`)
   - a class of the source derived from a library class without virtual methods
     (`QSharedData`, `QString`, `QList <T>`): only the constructor of the base is called (the
     class itself must have no virtual methods)
   - `(int) obj`, `(T *) obj` with an object of a library class (`(int) d->ref`): the
     conversion operator - the address of the object was converted (not `(void) x`)
   Census now: 254 of 412 sources compiled, 7865 of the 8156 functions of g++.
   Mixed build: 230 sources, 6759 functions in `hello4`; no source runs wrong.
   Not solved: a constructor of a class of the source whose arguments need conversions of
   C++ (`K ("text")` for `const QString &`, a pointer to a second base).

29. **qview for Qt 4.4.3** (done): the variant of `../qview` that g++ compiles with Qt 4.4.3
   (16 sources; `-std=gnu++11`, `USE_CMM USE_AREA USE_FILES USE_GREP`).
   - `make -C cmm test-qview` (`cmm/test-qview.sh`): g++ with the headers of the reference
     build, cmm in the tolerant mode `--uses`, and a new column `pasm` - the real compilation by
     cmm with library headers (`qt4/cmm-compile.sh`); results in `_output/qview/summary.txt`.
     The test fails when fewer than `MIN_COMPILED` (10) sources are compiled
   - the preprocessor allowed 32 nested includes and macros; the forwarding headers of Qt 4
     double the depth (`#include <QToolButton>` as the first include failed with
     "Unknown token"). The limit is 200
   - `qt4/qview-classes.py`: the classes of Qt named in qview and in the headers of those
     classes, with the state of their sources in the census and in the mixed build
     (`_output/qt4/qview-classes.md`)
   State: g++ 16 of 16, cmm compiles 10 of 16 sources of qview (`view`, `edit`, `tree`, `prop`,
   `opt`, `area` not yet).

30. **Global objects of a unit without main** (done): with library headers a unit of a
   library has no `main`, and its global objects with constructors (`static QString name
   ("...");`, `QStringList list;`) **were not constructed at all**. The unit now has a function
   in the init array (pasm: segment `INIT_ARRAY`, section `.init_array`) that constructs them;
   their destructors are registered by `__cxa_atexit`.
   - a global array of objects with a list of values that are not constants
     (`const QColor table [n] = { f (...), ... };`): the elements are made at the start
   - `tests/tinit.cpp`: the same output as g++
   In the mixed build a global object with external linkage is constructed twice (by the
   function of cmm and by the fallback object of g++, which sees the same symbol); the tests
   pass, a build from cmm only has no such case.
   Census now: 257 of 412 sources compiled, 7913 of the 8212 functions of g++.
   Mixed build: 233 sources, 6807 functions in `hello4`; no source runs wrong.
   qview: cmm compiles 11 of 16 sources.

31. **Alternative tokens** (done): `and`, `or`, `not`, `not_eq`, `bitand`, `bitor`, `xor`,
   `compl`, `and_eq`, `or_eq`, `xor_eq` are defined as macros with library headers
   (`if (inx >= 1 and inx <= n)` in `qview/tree.cc`); in C-- they stay names.
   qview: cmm compiles 12 of 16 sources. The other four need:
   - `view.cc`, `opt.cc`: `std::vector <string>` - templates of the standard library
   - `prop.cc`, `area.cc`: `v.value <QColor> ()` - a method template of a library class
     (`QVariant`); the body of such a pattern is not kept, so no instance can be made
     (`qvariant_cast <QColor> (v)` and `qVariantValue <QColor> (v)` work)

32. **qview is the test program** (done): `../qview` is built by the generated Makefile
   (`compiler-makefiles.py`, module `QVIEW`) in two variants:
   - `qview.bin` with the installed Qt 4 (pkg-config `QtGui`, X11; here 4.8.7) - to see how
     the program behaves on this computer
   - `qview-qws.bin` with the reference build of Qt 4.4.3 on the cmfb backend (`USE_CMFB` in
     `view-main.cc`: `cmfb_qt_init ()`, `QApplication::GuiServer`)
   `make -C qview test-qview-qws` (`test-qview.sh`) runs it with the display in memory and the
   script `tests/qview.script` (menu File, keys, a tab of the left panel; the program opens
   `../input/example.c` in its editor with syntax highlighting); pictures in `_output/qview`.
   `make -C qview test-qview-mix` (`APP=qview sh test-mix.sh`) links the same objects of qview
   with the mix of Qt (sources of `cmm-mix.txt` from cmm, the rest from g++); its output and
   the hashes of its pictures must be the same as with the fallback objects only.
   - qview reaches much more of Qt than `hello4`: `APP=qview sh mix-select.sh` tries the
     sources of `cmm-mix.txt` alone in qview. 5 of the 233 sources that run in `hello4` run
     wrong in qview (`qabstractitemmodel.cpp`, `qlayout.cpp`, `qsyntaxhighlighter.cpp`,
     `qmenubar.cpp`, `qtoolbar.cpp` - list in `_output/qt4/mix-select-qview.txt`); they are
     removed from `cmm-mix.txt` until their code is right (`mix-bisect.sh` finds the functions).
   - **a bug of Qt 4.4.3** found by the comparison: `qt_get_named_rgb` (`qcolor_p.cpp`) ends the
     name without spaces at the old length, one byte of the stack stays in it - "lime green"
     was a known color or not by the content of the stack (different with -O0, -O2 and cmm).
     `patches/03-qcolor-name.patch`.
   - a trial build of `mix-select.sh` deletes its program (233 programs of qview filled the disk)
   Mixed build: 228 sources, 6483 functions; `hello4` and qview run with the same output.

33. **QObject** (done): `qobject.cpp` is compiled by cmm (91 functions, the same symbols as
   g++) and runs in `hello4` and in qview. What it needed:
   - **two classes for one type**: `template <class T1, class T2> struct QPair; typedef QPair
     <int, int> TimerInfo; QList <TimerInfo> registeredTimers ();` - the template is only
     declared there, so the type of the typedef was the template itself and the list was an
     instance `QList_QPair`, another class than `QList <QPair <int, int> >` of the source. An
     instance of a declared template is now a class without members under its name
     (`QPair_int_int`); the definition of the template gives it the members.
   - **a list of values of a local structure was left out without an error**: `Sender s =
     { sender, signal, 1 };` and `Connection c = { r, method_index, type,
     Q_BASIC_ATOMIC_INITIALIZER (types) };` with a structure of a header - the object stayed as
     the stack was. Now the members are stored (bit fields too); a class with constructors
     is an error.
   - **an atomic pointer with an index**: `c.argumentTypes [n]` with a `QBasicAtomicPointer
     <int>` indexed the address of the object. The index belongs to the pointer that the
     conversion operator of the object gives; a class without one is an error.
   - `try { A } catch (...) { B }` in a source of a library is the block `{ A }` (as g++
     -fno-exceptions would compile it): exceptions of C++ cannot pass the code of cmm, and its
     own exceptions (setjmp of cminirt) are not those of the library
   - an auxiliary parsing of the source (range for, exceptions) left its classes in the list
     of the classes of C++: a method was then compiled from the tree of that parsing and the
     variables of the source it uses were unknown (`static int DIRECT_CONNECTION_ONLY`)
   - `extern "C" void qt_addObject (QObject *) { ... }` of a compiled source has its plain symbol
   - a local variable is declared already in its own value (`TreeItem * node = new TreeItem
     (node, txt);` of `qview/tree.cc`, "Unknown variable node")
   Tests `tests/taggr.cpp`, `tconn.cpp`, `tfwd.cpp`. `mix-bisect.sh` also with `APP=qview`; it
   cannot judge functions that share a static variable of the source (the functions of cmm and
   of g++ have each their own).
   Census now: 264 of 412 sources compiled, 8551 of the 8828 functions of g++.
   Mixed build: 238 sources, 7102 functions; `hello4`
   and qview run with the same output. In qview run wrong (alone): `qabstractitemmodel.cpp`,
   `qlayout.cpp`, `qwidget_qws.cpp`, `qsyntaxhighlighter.cpp`, `qmenubar.cpp`.
   qview: cmm compiles 12 of 16 sources (`make -C cmm test-qview`).

34. **QWidget** (done): `qwidget.cpp` is compiled by cmm (294 of its 297 functions - the three
   thunks of the second base `QPaintDevice` come from g++) and runs in `hello4` and in qview.
   - a default value of a parameter is read in the complete class: `void paintBackground
     (QPainter *, const QRect &, int flags = DrawAsRoot) const;` before `enum DrawWidgetFlags`
     (`qwidget_p.h`) - the names of members not known yet are found at the end of the class
   - **a changed copy**: `adjustFlags (data.window_flags, q)` with a parameter `Qt::WindowFlags &`
     got the address of a temporary with the flags (as a `const QFlags <E> &` does), so the
     function changed the temporary - a top level widget was not a window. A variable for a
     `QFlags <E> &` gives its address.
   - **a friend called as a method**: `qt_syncBackingStore (this)` in a method of `QWidget`, with
     three overloads declared as friends in the class - the name was bound to the last one and
     called as `QWidget::qt_syncBackingStore (QRegion, QWidget *, bool)`. Friends declared in a
     class are functions of the enclosing namespace; all of that name are candidates.
   - a function template accepts an object with a conversion operator to the pointer of its
     parameter: `qobject_cast <QStyleSheetStyle *> (d->extra->style)` with a `QPointer <QStyle>`
   - `inline bool QRect::intersects (const QRect & r) const { ... }` in a source (`qwidget_qws.cpp`;
     the method is defined in `qrect.cpp` too) is a weak symbol, as an inline function of C++ -
     the two objects of cmm are linked together
   Tests `tests/tlate.cpp`, `tflags.cpp`.
   Census now: 265 of 412 sources compiled, 8845 of the 9125 functions of g++.
   Mixed build: 240 sources, 7444 functions; `hello4` and qview run with the same output
   (`qwidget_qws.cpp` too). In qview run wrong (alone): `qabstractitemmodel.cpp`, `qlayout.cpp`,
   `qsyntaxhighlighter.cpp`, `qmenubar.cpp`.

35. **QApplication, objects by value, static objects in functions** (done): `qapplication.cpp`
   (103 functions) and `qapplication_qws.cpp` (128 functions) are compiled by cmm with the
   symbols of g++ and run in `hello4` and in qview. Four of the corrections are of code that was
   compiled wrong without any error:
   - **objects passed by value**: for `void f (QString s)` the address of the variable of the
     caller was passed, so a function that changes its parameter changed the variable. The
     caller now makes a temporary by the copy constructor (as C++ does); a result of a call or a
     temporary object is passed as it is, another value is converted by a constructor
     (`repaintDecoration (desktop ()->rect (), false)` with a parameter `QRegion`: the address of
     the `QRect` was passed). A function compiled by cmm moved the bytes of the temporary to its
     frame and changed that copy - the caller then destroyed the old state. The bytes are moved
     back before the return. And `d->repaint (r, false)` lost its `this` (already in `rdi`) when
     the copy constructor of the argument was called.
   - **static objects in functions** (`static QString result;` of `qws_dataDir ()`) were not
     constructed at all - a `QString` of zero bytes. They are constructed when the declaration
     is passed for the first time (a guard in the data), destructors by `__cxa_atexit`.
   - **a temporary for a `const double &`** was passed in a register of numbers in floating
     point (`QGradientStop (0.5, color)` crashed) - it is an address; **an `int` variable for a
     `const double &`** gave the address of the variable - a variable of another type of
     numbers is converted to a temporary. A whole number is accepted for a `const double &`
     (`QGradientStop (0, Qt::black)`).
   And what the sources needed to be compiled:
   - **instances of templates that name each other**: `QList <QWidget *>` has `QSet <QWidget *>
     toSet ()`, and that instance has `QList <QWidget *> toList ()` - the inner reference came
     when the outer instance was not finished, and its type stayed the template (`list +=
     set->toList ()`: "No operator += for class QList"; in `qwindowdefs.h`, with `QList`
     declared again after its definition). The class of an instance in progress is declared
     already and is used.
   - `extern T f ();` in a block is read by the parser in the global scope (grammar: a
     statement). It was moved in the text of the source before the function - a declaration
     made by a macro was not seen (`Q_INIT_RESOURCE (qstyle)`), and a moved one could land in a
     part left out by `#if` ... `#endif`: `qRegisterGuiVariant` was then called as a function of C.
   - an object for a `bool` parameter (`setEffectEnabled (Qt::UI_General, effects.contains
     (name))` with a `QBool`): the truth of the object by its conversion operator
   - `QKeyEvent e (type, code, state, text, autor, int (text.length ()));` - `int (x)` among the
     arguments of the constructor of a local variable is a value
   - the implicit constructor of a class of the source reserves the temporaries of the default
     values of the constructor of its base ("temporary values exceed frame reservation")
   - `widget->raiseOnClick ()` with a `QPointer <QETWidget>` and a method of the class of the source
   - `return ::appName;` - a global name as a value
   - 0 for a constructor with a pointer parameter (`rowDelegates.value (row, 0)` with a `QPointer
     <T>`); a member of a class without constructors made from a value (`pos (point)`)
   Tests `tests/tqbool.cpp`, `tapp.cpp`, `tbyval.cpp`, `tgrad.cpp`.
   Census now: 274 of 412 sources compiled, 9377 of the 9673 functions of g++.
   Mixed build: 249 sources, 7978 functions; `hello4` and qview run with the same output.
   `qabstractitemmodel.cpp` and `qsyntaxhighlighter.cpp` run right in qview now; wrong (alone)
   are `qlayout.cpp` and `qmenubar.cpp`.

36. **QTreeWidget, QMenu and other classes of qview; classes of the source among library
   classes** (done): `qtreewidget.cpp` (177 of 179 functions; two thunks from g++), `qlistwidget.cpp`,
   `qtablewidget.cpp`, `qstandarditemmodel.cpp`, `qsortfilterproxymodel.cpp`, `qshortcutmap.cpp`,
   `qmovie.cpp`, `qmimedata.cpp`, `qdatawidgetmapper.cpp`, `qbezier.cpp` and
   `qgraphicsitemanimation.cpp` are compiled by cmm and run in `hello4` and in qview.
   (`qmenu.cpp`, `qtreeview.cpp`, `qicon.cpp`, `qregion.cpp`, `qpaintengine.cpp` and
   `qtextbrowser.cpp` are compiled too, but do not link yet: cmm chooses `operator [] (int) const`
   of a container where g++ takes the other one, and the inline function is not in the object
   of g++.)
   Three corrections are of code that was compiled wrong without an error at the compilation:
   - **a call left to a function of C**: `LessThan compare = ...; qStableSort (sorting.begin (),
     sorting.end (), compare);` - a variable of a typedef of a pointer to a function gave no
     type for the deduction, and the call stayed a call of `qStableSort` (an undefined symbol at
     the link). The name of the typedef is the type.
   - **a reference to an object of a class of the source** returned by a library function
     (`QShortcutEntry entry = list.at (i);` with a `QList <QShortcutEntry>`): the first 8 bytes of
     the object were loaded and used as its address
   - **a copy of an object of a class of the source** with members of library classes was a
     call of `cm_copy` of the run-time library of C-- (not present in a program of Qt): it is
     the copy constructor of C++ of the class (declared, or the implicit one that g++ makes in
     the object of the same source - the code of cmm for it is a later step)
   And for the compilation:
   - `list << entry`, `list += entry` with a list of a library class and an object of a class of
     the source: the operator of the library class ("No operator << for class ...")
   - a local array of objects of a class of C++ without a destructor (`QPoint points [4];`): the
     default constructor of every element
   - the difference of pointers to elements of 16, 32, ... bytes (`QPair <T *, int>`)
   - `flags.testFlag (f)` with flags of the type `QFlags <E>` (an int in the compiled source)
   Test `tests/ttree.cpp`.
   Census now: 286 of 412 sources compiled, 10268 of the 10575 functions of g++.
   Mixed build: 260 sources, 8912 functions; `hello4` and qview run with the same output.
   Wrong in qview (alone): `qlayout.cpp`, `qmenubar.cpp`.

37. **QMenuBar, QLayout** (done): the two sources that ran wrong in qview. Both were code
   compiled wrong without an error:
   - **an object compared in a condition**: `if (d->currentAction == action)` with a `QPointer
     <QAction>` compared the address of the object with the pointer - never equal (the selected
     item of the menu bar was not drawn as selected). In a condition too the object gives its
     value by the conversion operator, as it did in an expression.
   - **a pointer to a second base**: `removeWidgetRecursively (this, w)` - a function of the
     source with a parameter `QLayoutItem *` got the `QLayout *` as it was; the place of the
     base in the object (16) is added, null stays null
   The same correction shows a third one: in `qthreadpool.cpp` the instance of `qUpperBound`
   compares two `QPair <QRunnable *, int>` in a condition (`value < *middle`) - their addresses
   were compared. The operator is a function template of `qpair.h` (`operator <` of two pairs);
   templates of operators are not chosen for objects yet, so the source is an error now ("No
   operator ltExpr for an object of the class QPair_QRunnable_P_int") and left the mixed build.
   Test `tests/tcmp.cpp`.
   Census now: 285 of 412 sources compiled, 10238 of the 10544 functions of g++.
   Mixed build: 261 sources, 9005 functions; `hello4` and qview run with the same output, and
   every one of the 261 sources runs right alone in qview.

## Next

qview is the test program now (`make -C qview test-qview-mix`). What the last steps left open, in
the order in which qview needs it:

- `QMenu`, `QTreeView`, `QIcon`, `QRegion`, `QPaintEngine`, `QTextBrowser` are compiled but do not
  link: for `list [i]` cmm takes `operator [] (int) const` of a container where g++ takes the
  other overload (the object is not const), and the inline function is not in the object of g++
- operators that are function templates of the headers for two objects (`operator <` of two
  `QPair`: `qthreadpool.cpp`)
- `QAbstractItemView`: the address of an instance of a function template (`ConstructPtr cptr =
  qMetaTypeConstructHelper <T>;` in `qRegisterMetaType <T>`)
- `QByteArray`, `QMetaType` and 6 more sources: a global object whose list of values holds the
  address of its own member (`shared_null = { ..., shared_null.array, ... }`)
- `QString`: `va_arg (ap, const ushort *)`
- thunks of the methods of a second base (`QWidget`: `QPaintDevice`) - three functions of
  `qwidget.cpp` still come from g++
- the implicit copy constructor of a class of the source is taken from the object of g++
  (step 36); a build without g++ needs the code of cmm for it
- the script of the test (`tests/qview.script`) uses a small part of qview: the tree of the
  project, the panels and the dialogs would reach more of Qt
- the other errors of the census (`_output/qt4/cmm-census.txt`): 20 x "Unknown variable" (macros
  of system headers: `NSIG`, `TCIOFLUSH`, ...; static members), 10 x "Unknown field", local `struct`
  with an initializer, `QDebug`, `va_list`
