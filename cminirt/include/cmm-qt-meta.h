/* cmm-qt-meta.h - the meta data of the classes of Qt 5 from their headers, without moc and
   without the plugin of gcc (part D2 of docs/options-and-classes-plan.md).

   qobjectdefs.h defines Q_PROPERTY (...) as QT_ANNOTATE_CLASS (qt_property, ...) and Q_SIGNALS
   as public QT_ANNOTATE_ACCESS_SPECIFIER (qt_signal), and it defines the two macros empty only
   when nobody defined them. Here they leave a mark in the class, which the parser of library
   headers reads (lib_parse, comp-lib.cc: __cm_qt_annotate):

      Q_PROPERTY (QString text READ text WRITE setText)   => __cm_qt_annotate (qt_property, QString text READ text WRITE setText);
      Q_SIGNALS:                                          => public : __cm_qt_annotate (qt_signal); public :
      public Q_SLOTS:                                     => public :

   This file is read before the source by cmm.bin --qt-cpp / --qt-py with --classes=headers. */
#define QT_ANNOTATE_CLASS(type, ...) __cm_qt_annotate (type, __VA_ARGS__);
#define QT_ANNOTATE_CLASS2(type, a1, a2)
#define QT_ANNOTATE_FUNCTION(x)
#define QT_ANNOTATE_ACCESS_SPECIFIER(x) __CM_QT_ACCESS_##x
#define __CM_QT_ACCESS_qt_slot
#define __CM_QT_ACCESS_qt_signal : __cm_qt_annotate (qt_signal); public
