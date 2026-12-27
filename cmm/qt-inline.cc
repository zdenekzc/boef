/* qt-inline.cc - the inline functions of the headers of Qt (QtCore, QtGui, QtWidgets) as symbols
   of a library, for the interpreter (cmm.bin --basic; docs/basic-foreign-names.md).

   Compiled by g++ with -fkeep-inline-functions into libcm-qt-inline.so (make qt-factory); the
   library of the factory (qt-factory.cc) is linked with it, so --load libcm-qt-factory.so
   brings both. A constructor such as QString (const char *), which no library of Qt has, is
   then found by the interpreter like any other function of C++. A class used by value
   (QString s = "abc"; QPoint p (3, 4);) takes its declaration and its size from its header
   (#include <QString>, cmm.bin --lib-headers) and its functions from here.

   - Not in qt-factory.cc itself: QUiLoader is a static library compiled with hidden
     visibility, and a weak symbol that it has too (~QString) would be hidden in the result.
   - -DQT_NO_OPENGL: the inline functions of qopenglversionfunctions.h call functions that no
     library defines, the library would not load.
   - Not here: the instances of templates (QList <int>), and the copy constructors and
     destructors a class does not declare (g++ writes them only where they are used). */

#include <QtWidgets>
