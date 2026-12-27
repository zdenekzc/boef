#!/bin/sh
# test-foreign.sh - the names the interpreter finds without headers (docs/basic-foreign-names.md)
#   the table of the symbols of the linked libraries: cmm.bin --list-symbols PREFIX
#   (foreign-symbols.cc); with Qt 5 (libQt5Widgets.so.5) also the symbols of a class of Qt
cd "$(dirname "$0")" || exit 2
CMM=${CMM:-./cmm.bin}
ok=0; fail=0
result ()
{
   if [ "$2" = OK ]; then ok=$((ok + 1)); else fail=$((fail + 1)); fi
   printf "  %-12s %s\n" "$1" "$2"
}
out=$($CMM --list-symbols "std::terminate" 2>&1)
case "$out" in
   *"F  std::terminate()  _ZSt9terminatev"*) result libstdc++ OK ;;
   *"0 of 0 symbols"*) printf "  %-12s %s\n" libstdc++ "skipped (no __cxa_demangle in this cmm.bin)" ;;
   *) result libstdc++ "FAIL  $(echo "$out" | tail -1)" ;;
esac
if $CMM --load libQt5Widgets.so.5 --list-symbols "QLabel::setText(" 2>&1 | grep -q "Cannot load"
then printf "  %-12s %s\n" qt5 "skipped (no libQt5Widgets.so.5)"
else
   out=$($CMM --load libQt5Widgets.so.5 --list-symbols "QLabel::setText(" 2>&1)
   case "$out" in
      *"F  QLabel::setText(QString const&)  _ZN6QLabel7setTextERK7QString"*) result qt5-method OK ;;
      *) result qt5-method "FAIL  $(echo "$out" | tail -1)" ;;
   esac
   # the declaration of C-- for a symbol (foreign_declaration)
   decl ()   # NAME PREFIX TEXT
   {
      out=$($CMM --load libQt5Widgets.so.5 --list-symbols "$2" 2>&1)
      case "$out" in
         *"$3"*) result "$1" OK ;;
         *) result "$1" "FAIL  no line: $3" ;;
      esac
   }
   decl decl-ref "QLabel::setText(" "   void setText (const QString & p1) [[ name = _ZN6QLabel7setTextERK7QString, procedure ]];"
   decl decl-class "QLabel::setText(" "   class QString"
   decl decl-enum "QLabel::setTextFormat(" "   void setTextFormat (int p1) [[ name = _ZN6QLabel13setTextFormatEN2Qt10TextFormatE, procedure ]];"
   decl decl-flags "QWidget::setWindowFlags(" "   void setWindowFlags (int p1) [[ name = _ZN7QWidget14setWindowFlagsE6QFlagsIN2Qt10WindowTypeEE, procedure ]];"
   decl decl-ctor "QApplication::QApplication(" "   QApplication (int & p1, char * * p2, int p3) [[ name = _ZN12QApplicationC1ERiPPci ]];"
   decl decl-base "QApplication::QApplication(" "   no declaration: a variant of a constructor or destructor"
   decl decl-dtor "QLabel::~QLabel(" "   ~QLabel () [[ name = _ZN6QLabelD1Ev ]];"
   decl decl-const "QWidget::sizeHint(" "   void sizeHint () const [[ name = _ZNK7QWidget8sizeHintEv, procedure ]];"
   decl decl-ptrs "QObject::connect(QObject const*, char" "   void connect (const QObject * p1, const char * p2, const QObject * p3, const char * p4, int p5) [[ name = _ZN7QObject7connectEPKS_PKcS1_S3_N2Qt14ConnectionTypeE, procedure ]];"
   decl decl-value "QString::arg(QString const&, int, QChar)" "   class QChar (by value)"
   decl decl-inline "QWidget::move(QPoint" "   void move (const QPoint & p1) [[ name = _ZN7QWidget4moveERK6QPoint, procedure ]];"
   # the result of a function that reads a property, from the meta object of the class
   decl meta-bool "QAbstractButton::isChecked(" "   bool isChecked () const [[ name = _ZNK15QAbstractButton9isCheckedEv ]];"
   decl meta-int "QLabel::indent(" "   int indent () const [[ name = _ZNK6QLabel6indentEv ]];"
   decl meta-flags "QLabel::alignment(" "   int alignment () const [[ name = _ZNK6QLabel9alignmentEv ]];"
   decl meta-real "QWidget::windowOpacity(" "   double windowOpacity () const [[ name = _ZNK7QWidget13windowOpacityEv ]];"
   decl meta-object "QLabel::text(" "   void text () const [[ name = _ZNK6QLabel4textEv, procedure ]];"
   decl meta-point "QWidget::pos(" "   void pos () const [[ name = _ZNK7QWidget3posEv, procedure ]];"
   decl meta-none "QLabel::buddy(" "   void buddy () const [[ name = _ZNK6QLabel5buddyEv, procedure ]];"
   out=$($CMM --load libQt5Widgets.so.5 --list-symbols QWidget 2>&1)
   case "$out" in *"base QObject at 0"*"base QPaintDevice at 16"*) result qt5-bases OK ;; *) result qt5-bases "FAIL  $(echo "$out" | tail -2)" ;; esac
   out=$($CMM --load libQt5Widgets.so.5 --list-symbols "QLabel::staticMetaObject" 2>&1)
   case "$out" in
      *"O  QLabel::staticMetaObject  _ZN6QLabel16staticMetaObjectE"*) result qt5-meta OK ;;
      *) result qt5-meta "FAIL  $(echo "$out" | tail -1)" ;;
   esac
fi
# a class declared only by its name: the methods from the symbols of a library made here by g++
OUT=../_build/test/foreign
CXX=${CXX:-g++}
mkdir -p $OUT
if ! $CXX -shared -fPIC -o $OUT/libforeign.so tests-foreign/lib.cc 2> $OUT/lib.log
then printf "  %-12s %s\n" library "skipped (no $CXX)"
else
   LIB=$(cd $OUT && pwd)/libforeign.so
   $CMM $CMM_FLAGS --load $LIB --basic tests-foreign/calls.cc 2>&1 | grep -v "^debug\|^cmm: O.K." > $OUT/calls.out
   if cmp -s $OUT/calls.out tests-foreign/calls.txt; then result calls OK; else result calls "FAIL  diff $OUT/calls.out tests-foreign/calls.txt"; fi
   # the bases of a class from its type information; a method of a base
   out=$($CMM --load $LIB --list-symbols Box 2>&1)
   case "$out" in *"base Named at 0"*"base Sized at 16"*) result bases-info OK ;; *) result bases-info "FAIL  $(echo "$out" | tail -2)" ;; esac
   $CMM $CMM_FLAGS --load $LIB --basic tests-foreign/bases.cc 2>&1 | grep -v "^debug\|^cmm: O.K." > $OUT/bases.out
   if cmp -s $OUT/bases.out tests-foreign/bases.txt; then result bases OK; else result bases "FAIL  diff $OUT/bases.out tests-foreign/bases.txt"; fi
   # the factory of the library: classes that are not declared, new by the factory, an object
   # of a class whose size the factory tells, delete
   $CMM $CMM_FLAGS --load $LIB --basic tests-foreign/factory.cc 2>&1 | grep -v "^debug\|^cmm: O.K." > $OUT/factory.out
   if cmp -s $OUT/factory.out tests-foreign/factory.txt; then result factory OK; else result factory "FAIL  diff $OUT/factory.out tests-foreign/factory.txt"; fi
   # without the symbols the method is not known
   out=$($CMM $CMM_FLAGS -fno-foreign-symbols --load $LIB --basic tests-foreign/calls.cc 2>&1)
   case "$out" in *"Unknown field add"*) result calls-off OK ;; *) result calls-off "FAIL  $(echo "$out" | tail -1)" ;; esac
   bad ()   # NAME TEXT
   {
      out=$($CMM $CMM_FLAGS --load $LIB --basic tests-foreign/$1.cc 2>&1)
      case "$out" in *"$2"*) result "$1" OK ;; *) result "$1" "FAIL  $(echo "$out" | tail -1)" ;; esac
   }
   bad err-result "error: The result of value is used: the function was found among the symbols"
   bad err-object "error: Object of the class Counter: the class was found among the symbols"
   bad err-new "error: new Counter: the class was found among the symbols"
   bad err-unknown "error: Unknown field nothing"
   bad err-args "error: new Box with 2 arguments: the object is made by the factory"
   bad err-default "error: name with 0 of 1 arguments: the function was found among the symbols"
fi
# the factory of Qt (qt-factory.cc, with QUiLoader): a program of Qt with no header.
# It is linked with libcm-qt-inline.so, the inline functions of the headers of Qt (qt-inline.cc, about
# 15 s of g++), so the two are made again only when a source or the Makefile is newer.
QOUT=../_build/qt5
qt_factory_ok=1
if ! pkg-config --exists Qt5Widgets Qt5UiTools 2> /dev/null
then qt_factory_ok=0
elif [ ! -f $QOUT/libcm-qt-factory.so ] || [ ! -f $QOUT/libcm-qt-inline.so ] || [ qt-factory.cc -nt $QOUT/libcm-qt-factory.so ] ||
     [ qt-inline.cc -nt $QOUT/libcm-qt-factory.so ] || [ Makefile -nt $QOUT/libcm-qt-factory.so ]
then make -s qt-factory > $OUT/qt-factory.log 2>&1 || qt_factory_ok=0
fi
if [ $qt_factory_ok = 0 ]
then printf "  %-12s %s\n" qt-factory "skipped (no Qt5UiTools or g++ failed: $OUT/qt-factory.log)"
else
   QLIB=$(cd $QOUT && pwd)/libcm-qt-factory.so
   # classes used by value: the declarations and sizes from the headers, the inline functions
   # of the headers from the library of the factory
   QT_I=""
   for d in $(pkg-config --cflags-only-I Qt5Widgets | sed 's/-I//g'); do QT_I="$QT_I -isystem $d"; done
   for t in qt-values qt-mixed
   do
      QT_QPA_PLATFORM=offscreen $CMM $CMM_FLAGS $QT_I --lib-headers --load $QLIB --basic tests-foreign/$t.cc 2>&1 |
         grep -v "^debug\|^cmm: O.K.\|^library headers:\|^   [0-9]* in " > $OUT/$t.out
      if cmp -s $OUT/$t.out tests-foreign/$t.txt; then result $t OK; else result $t "FAIL  diff $OUT/$t.out tests-foreign/$t.txt"; fi
   done
   # no #include of Qt: the header named as a class is read when the program names the class
   QT_QPA_PLATFORM=offscreen $CMM $CMM_FLAGS $QT_I --load $QLIB --basic tests-foreign/qt-auto.cc 2>&1 |
      grep -v "^debug\|^cmm: O.K.\|^library headers:\|^   [0-9]* in " > $OUT/qt-auto.out
   if cmp -s $OUT/qt-auto.out tests-foreign/qt-auto.txt; then result qt-auto OK; else result qt-auto "FAIL  diff $OUT/qt-auto.out tests-foreign/qt-auto.txt"; fi
   # a second application in the process is masked (Run Basic of the IDE)
   QT_QPA_PLATFORM=offscreen timeout 60 $CMM $CMM_FLAGS $QT_I --load $QLIB --basic tests-foreign/qt-mask.cc 2>&1 |
      grep -v "^debug\|^cmm: O.K.\|^library headers:\|^   [0-9]* in " > $OUT/qt-mask.out
   if cmp -s $OUT/qt-mask.out tests-foreign/qt-mask.txt; then result qt-mask OK; else result qt-mask "FAIL  diff $OUT/qt-mask.out tests-foreign/qt-mask.txt"; fi
   QT_QPA_PLATFORM=offscreen $CMM $CMM_FLAGS --load $QLIB --basic tests-foreign/qt-widgets.cc 2>&1 | grep -v "^debug\|^cmm: O.K." > $OUT/qt-widgets.out
   if cmp -s $OUT/qt-widgets.out tests-foreign/qt-widgets.txt; then result qt-widgets OK; else result qt-widgets "FAIL  diff $OUT/qt-widgets.out tests-foreign/qt-widgets.txt"; fi
fi
echo "  $ok OK, $fail FAIL"
[ $fail = 0 ]
