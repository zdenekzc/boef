/* qt-factory.cc - the factory of Qt for the interpreter (cmm.bin --basic --load libcm-qt-factory.so;
   the interface is described in comp-foreign.cc, the decisions in docs/basic-foreign-names.md).

   Compiled by g++ with Qt (QUiLoader is a static library of Qt, so it cannot be loaded by
   itself); not a part of the compiler.

   - the classes it makes: the widgets and layouts QUiLoader knows whose names start with Q
     (a class of a plugin of KDE is not one of them), and QAction. A program names such a
     class without any declaration and has only pointers to its objects: new QPushButton,
     new QPushButton (parent).
   - the classes with a size: QCoreApplication, QGuiApplication, QApplication - an object of the
     program (QApplication app (argc, argv);), constructed here. When the process has an
     application already (Run Basic of the IDE), the object is masked - see mask_application. */

#include <QUiLoader>
#include <QApplication>
#include <QAction>
#include <QLayout>
#include <QWidget>
#include <QString>
#include <QStringList>
#include <QEventLoop>
#include <QTimer>
#include <QSet>
#include <cstring>
#include <new>

static QUiLoader * loader = nullptr;
static QStringList * widgets = nullptr;
static QStringList * layouts = nullptr;

static void load ()
{
   if (loader != nullptr) return;
   loader = new QUiLoader;
   widgets = new QStringList (loader->availableWidgets ());
   layouts = new QStringList (loader->availableLayouts ());
}

static int app_kind (const char * cls)
{
   if (strcmp (cls, "QApplication") == 0) return 3;
   if (strcmp (cls, "QGuiApplication") == 0) return 2;
   if (strcmp (cls, "QCoreApplication") == 0) return 1;
   return 0;
}

extern "C" int cm_factory_known (const char * cls)
{
   if (cls == nullptr || cls [0] != 'Q') return 0;
   if (strcmp (cls, "QAction") == 0) return 1;
   if (app_kind (cls) != 0) return 0;
   load ();
   QString name = QString::fromLatin1 (cls);
   return widgets->contains (name) || layouts->contains (name) ? 1 : 0;
}

extern "C" void * cm_factory_create (const char * cls, void * parent)
{
   if (! cm_factory_known (cls)) return nullptr;
   // (the parent is a QWidget or a QObject: both start at the address of the object)
   if (strcmp (cls, "QAction") == 0) return new QAction ((QObject *) parent);
   QString name = QString::fromLatin1 (cls);
   if (layouts->contains (name)) return loader->createLayout (name, (QObject *) parent);
   return loader->createWidget (name, (QWidget *) parent);
}

extern "C" long cm_factory_size (const char * cls)
{
   switch (app_kind (cls))
   {
      case 1: return sizeof (QCoreApplication);
      case 2: return sizeof (QGuiApplication);
      case 3: return sizeof (QApplication);
   }
   return 0;
}

/* The application that is masked (asked by the user on 2026-12-25): a process has one
   application object. When one exists already - the program runs in the process of the IDE
   (Run Basic of qview), or it makes a second one - the object of the program is not an
   application: a plain QObject is constructed in its place, and exec () of the program is a
   loop of events of its own that ends when the last window opened since then is closed (or
   hidden), or when the real application quits. The windows belong to the application that
   exists. Limits: a method of the application that is not static must not be called for the
   masked object (it is a QObject), connect to its slot quit () connects nothing (a warning of
   Qt), and QCoreApplication::quit () ends the real application - the IDE. */
static void * masked = nullptr;               // the object of the program that stands for the application
static QSet <QWidget *> * masked_before = nullptr;   // the windows that were there before it

static QWidgetList masked_windows ()
{
   QWidgetList result;
   if (qobject_cast <QApplication *> (QCoreApplication::instance ()) == nullptr) return result;
   const QWidgetList list = QApplication::topLevelWidgets ();
   for (QWidget * w : list)
      if (w->isVisible () && (masked_before == nullptr || ! masked_before->contains (w)))
         result.append (w);
   return result;
}

static bool mask_application (void * self)
{
   if (QCoreApplication::instance () == nullptr) return false;
   new (self) QObject;   // (not larger than an application: both are a pointer to the virtual table and one to the data)
   masked = self;
   if (masked_before == nullptr) masked_before = new QSet <QWidget *>;
   masked_before->clear ();
   if (qobject_cast <QApplication *> (QCoreApplication::instance ()) != nullptr)
   {
      const QWidgetList list = QApplication::topLevelWidgets ();
      for (QWidget * w : list) masked_before->insert (w);
   }
   return true;
}

static int masked_exec ()
{
   if (masked_windows ().isEmpty ()) return 0;
   QEventLoop loop;
   QTimer timer;
   QObject::connect (&timer, &QTimer::timeout, &loop, [&loop] () { if (masked_windows ().isEmpty ()) loop.quit (); });
   QObject::connect (QCoreApplication::instance (), &QCoreApplication::aboutToQuit, &loop, &QEventLoop::quit);
   timer.start (100);
   loop.exec ();
   return 0;
}

extern "C" void cm_qt_core_application (void * self, int * argc, char * * argv) { if (! mask_application (self)) new (self) QCoreApplication (* argc, argv); }
extern "C" void cm_qt_gui_application (void * self, int * argc, char * * argv) { if (! mask_application (self)) new (self) QGuiApplication (* argc, argv); }
extern "C" void cm_qt_application (void * self, int * argc, char * * argv) { if (! mask_application (self)) new (self) QApplication (* argc, argv); }
extern "C" void cm_qt_application_end (void * self)
{
   if (self == masked) { masked = nullptr; ((QObject *) self)->QObject::~QObject (); }
   else ((QCoreApplication *) self)->~QCoreApplication ();   // (virtual)
}
extern "C" int cm_qt_exec () { return masked != nullptr ? masked_exec () : QCoreApplication::exec (); }
extern "C" void cm_qt_process_events () { QCoreApplication::processEvents (); }

extern "C" const char * cm_factory_declarations (const char * cls)
{
   switch (app_kind (cls))
   {
      case 1:
         return "   QCoreApplication (int & p1, char * * p2) [[ name = cm_qt_core_application ]];\n"
                "   ~QCoreApplication () [[ name = cm_qt_application_end ]];\n"
                "   static int exec () [[ name = cm_qt_exec ]];\n"
                "   static void processEvents () [[ name = cm_qt_process_events ]];\n";
      case 2:
         return "   QGuiApplication (int & p1, char * * p2) [[ name = cm_qt_gui_application ]];\n"
                "   ~QGuiApplication () [[ name = cm_qt_application_end ]];\n"
                "   static int exec () [[ name = cm_qt_exec ]];\n"
                "   static void processEvents () [[ name = cm_qt_process_events ]];\n";
      case 3:
         return "   QApplication (int & p1, char * * p2) [[ name = cm_qt_application ]];\n"
                "   ~QApplication () [[ name = cm_qt_application_end ]];\n"
                "   static int exec () [[ name = cm_qt_exec ]];\n"
                "   static void processEvents () [[ name = cm_qt_process_events ]];\n";
   }
   return "";
}
