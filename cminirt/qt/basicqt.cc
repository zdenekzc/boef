/* basicqt.cc - Qt metaobject bridge of the C-- interpreter (cmm.bin --basic).

   QUiLoader supplies QWidget classes and their QMetaObjects. QObject creation
   also tries QMetaObject::newInstance; the small set of Qt classes without an
   invokable constructor uses ordinary Qt factories below. Value objects are
   constructed and destroyed through QMetaType. Calls and typed signal
   connections use QMetaMethod / QMetaObject::invokeMethod.

   The interpreter calls only bqt_dispatch through libffi. Classes and methods
   that are not represented by Qt metaobjects continue through the original
   libffi backend (QTreeWidgetItem, QGraphicsItem, ordinary C++ methods, ...). */

#include "basicqt.h"
#include "cmmqt.h"

#include <QtWidgets>
#include <QtGui>
#include <QtCore>
#include <QUiLoader>

#include <QHash>
#include <QByteArray>
#include <QList>

static QHash <QByteArray, const QMetaObject *> bqt_metaobjects;
static bool bqt_initialized = false;

static void bqt_add_meta (const QMetaObject * meta)
{
   if (meta == nullptr) return;
   bqt_add_meta (meta->superClass ());
   bqt_metaobjects.insert (meta->className (), meta);
}

static void bqt_initialize ()
{
   if (bqt_initialized) return;
   bqt_initialized = true;

   // QUiLoader is the registry of the available QWidget implementations.
   QUiLoader loader;
   const QStringList names = loader.availableWidgets ();
   for (const QString & name : names)
   {
      QWidget * widget = loader.createWidget (name);
      if (widget != nullptr)
      {
         bqt_add_meta (widget->metaObject ());
         delete widget;
      }
   }

   // Frequently used QObject classes which are not widgets themselves.
   bqt_add_meta (& QAction::staticMetaObject);
   bqt_add_meta (& QLayout::staticMetaObject);
   bqt_add_meta (& QVBoxLayout::staticMetaObject);
   bqt_add_meta (& QHBoxLayout::staticMetaObject);
   bqt_add_meta (& QGraphicsScene::staticMetaObject);
   bqt_add_meta (& QMimeData::staticMetaObject);
   bqt_add_meta (& QDrag::staticMetaObject);
}

static const QMetaObject * bqt_meta (const QByteArray & name)
{
   bqt_initialize ();
   QHash <QByteArray, const QMetaObject *>::const_iterator it = bqt_metaobjects.constFind (name);
   return it == bqt_metaobjects.constEnd () ? nullptr : it.value ();
}

static void * bqt_create (BasicQtCall * call)
{
   const QByteArray name (call->class_name != nullptr ? call->class_name : "");
   QObject * parent = static_cast <QObject *> (call->object);
   if (name.isEmpty () || name == "QApplication" || name == "QGuiApplication" || name == "QCoreApplication")
      return nullptr;

   bqt_initialize ();
   QUiLoader loader;
   if (loader.availableWidgets ().contains (QString::fromLatin1 (name)))
   {
      QWidget * parent_widget = qobject_cast <QWidget *> (parent);
      if (QWidget * widget = loader.createWidget (QString::fromLatin1 (name), parent_widget))
         return widget;
   }

   if (const QMetaObject * meta = bqt_meta (name))
   {
      if (parent == nullptr)
         if (QObject * object = meta->newInstance ()) return object;
      if (QWidget * widget_parent = qobject_cast <QWidget *> (parent))
         if (QObject * object = meta->newInstance (QGenericArgument ("QWidget*", & widget_parent))) return object;
      if (parent != nullptr)
         if (QObject * object = meta->newInstance (QGenericArgument ("QObject*", & parent))) return object;
   }

   // Qt 5 does not mark these constructors Q_INVOKABLE. Keep the factories
   // here rather than requiring every inline constructor through libffi.
   if (name == "QAction") return new QAction (parent);
   if (name == "QVBoxLayout") return new QVBoxLayout;
   if (name == "QHBoxLayout") return new QHBoxLayout;
   if (name == "QGraphicsScene") return new QGraphicsScene (parent);
   if (name == "QMimeData") return new QMimeData;
   if (name == "QDrag") return new QDrag (parent);
   return nullptr;
}

static int bqt_construct (BasicQtCall * call)
{
   if (call->class_name == nullptr || call->object == nullptr) return 0;
   const QByteArray name = call->class_name;
   const int id = QMetaType::type (name);
   if (id == QMetaType::UnknownType) return 0;

   if (call->text != nullptr)
   {
      const QString text = QString::fromUtf8 (call->text);
      if (name == "QString")
      {
         QString value (text);
         return QMetaType::construct (id, call->object, & value) != nullptr;
      }
      if (name == "QColor")
      {
         QColor value (text);
         return QMetaType::construct (id, call->object, & value) != nullptr;
      }
      if (name == "QKeySequence")
      {
         QKeySequence value (text);
         return QMetaType::construct (id, call->object, & value) != nullptr;
      }
      if (name == "QIcon")
      {
         QIcon value (text);
         return QMetaType::construct (id, call->object, & value) != nullptr;
      }
      if (name == "QPixmap")
      {
         QPixmap value (text);
         return QMetaType::construct (id, call->object, & value) != nullptr;
      }
      return 0;
   }
   return QMetaType::construct (id, call->object, call->result) != nullptr;
}

static int bqt_destruct (BasicQtCall * call)
{
   if (call->class_name == nullptr || call->object == nullptr) return 0;
   const int id = QMetaType::type (call->class_name);
   if (id == QMetaType::UnknownType) return 0;
   QMetaType::destruct (id, call->object);
   return 1;
}

static QMetaMethod bqt_method (QObject * object, const char * name, int argc, bool signal, int callback_kind = 0)
{
   if (object == nullptr || name == nullptr) return QMetaMethod ();
   const QMetaObject * meta = object->metaObject ();
   const QByteArray wanted (name);
   for (int i = 0; i < meta->methodCount (); ++ i)
   {
      const QMetaMethod method = meta->method (i);
      if (method.name () != wanted) continue;
      if (signal && method.methodType () != QMetaMethod::Signal) continue;
      if (! signal && method.methodType () == QMetaMethod::Signal) continue;
      if (! signal && method.parameterCount () != argc) continue;
      if (signal && callback_kind != 0)
      {
         if (method.parameterCount () != 1) continue;
         const QByteArray type = method.parameterTypes ().first ();
         if (callback_kind == 1 && type != "int") continue;
         if (callback_kind == 2 && type != "QString") continue;
         if (callback_kind == 3 && type != "bool") continue;
      }
      return method;
   }
   return QMetaMethod ();
}

static int bqt_invoke (BasicQtCall * call)
{
   QObject * object = static_cast <QObject *> (call->object);
   const QMetaMethod method = bqt_method (object, call->method_name, call->argc, false);
   if (! method.isValid () || call->argc < 0 || call->argc > 10) return 0;

   QGenericArgument arguments [10];
   const QList <QByteArray> types = method.parameterTypes ();
   for (int i = 0; i < call->argc; ++ i)
      arguments [i] = QGenericArgument (types [i].constData (), call->args [i]);
   QGenericReturnArgument result;
   if (QByteArray (method.typeName ()) != "void")
      result = QGenericReturnArgument (method.typeName (), call->result);
   return QMetaObject::invokeMethod (object, method.name ().constData (), Qt::DirectConnection, result,
      arguments [0], arguments [1], arguments [2], arguments [3], arguments [4],
      arguments [5], arguments [6], arguments [7], arguments [8], arguments [9]) ? 1 : 0;
}

static int bqt_connect (BasicQtCall * call)
{
   QObject * sender = static_cast <QObject *> (call->object);
   if (sender == nullptr || call->receiver == nullptr || call->callback == nullptr) return 0;
   const QMetaMethod signal = bqt_method (sender, call->method_name, -1, true, call->callback_kind);
   if (! signal.isValid ()) return 0;

   CmmSlot func = call->callback_kind == 0 ? reinterpret_cast <CmmSlot> (call->callback) : nullptr;
   CmmSlotInt func_int = call->callback_kind == 1 ? reinterpret_cast <CmmSlotInt> (call->callback) : nullptr;
   CmmReceiver * receiver = new CmmReceiver (sender, func, func_int, call->receiver);
   if (call->callback_kind == 2) receiver->func_str = reinterpret_cast <CmmSlotStr> (call->callback);
   if (call->callback_kind == 3) receiver->func_bool = reinterpret_cast <CmmSlotBool> (call->callback);

   const char * slot_name = call->callback_kind == 1 ? "callInt" : call->callback_kind == 2 ? "callStr" :
                            call->callback_kind == 3 ? "callBool" : "call";
   const QMetaMethod slot = bqt_method (receiver, slot_name, call->callback_kind == 0 ? 0 : 1, false);
   if (slot.isValid ())
   {
      const QMetaObject::Connection connection = QObject::connect (sender, signal, receiver, slot);
      if (connection) return 1;
   }
   delete receiver;
   return 0;
}

extern "C" void * bqt_dispatch (BasicQtCall * call)
{
   if (call == nullptr) return nullptr;
   switch (call->operation)
   {
      case BQT_CREATE: return bqt_create (call);
      case BQT_CONSTRUCT: return reinterpret_cast <void *> (static_cast <uintptr_t> (bqt_construct (call)));
      case BQT_DESTRUCT: return reinterpret_cast <void *> (static_cast <uintptr_t> (bqt_destruct (call)));
      case BQT_INVOKE: return reinterpret_cast <void *> (static_cast <uintptr_t> (bqt_invoke (call)));
      case BQT_CONNECT: return reinterpret_cast <void *> (static_cast <uintptr_t> (bqt_connect (call)));
   }
   return nullptr;
}
