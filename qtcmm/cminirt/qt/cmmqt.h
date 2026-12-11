/* cmmqt.h - signals of Qt connected to functions of C-- (from the compiler project,
   gccplugin/input/cmmqt.h)

   C-- has no moc: a slot is a plain function with a data pointer; the receiver CmmReceiver
   (a QObject with slots, compiled by g++ and moc into cmmqt.o) calls it.  The receiver is
   a child of the sender - it is destroyed with it.

   The header is read by g++ and by cmm (cmm.bin -isystem cminirt/qt); programs are linked
   with _build/qt/cmmqt.o (cmm/qt-env.sh).

      cmm_connect (button, "clicked()", on_click, & data);              void on_click (void * data)
      cmm_connect_int (spin, "valueChanged(int)", on_value, & data);    void on_value (void * data, int value)
      cmm_connect_str (edit, "textChanged(QString)", on_text, & data);  void on_text (void * data, const QString * text)
      cmm_connect_bool (check, "toggled(bool)", on_toggle, & data);     void on_toggle (void * data, bool value) */

#ifndef CMMQT_H
#define CMMQT_H

#include <QObject>
#include <QString>

typedef void (* CmmSlot) (void * data);
typedef void (* CmmSlotInt) (void * data, int value);
typedef void (* CmmSlotStr) (void * data, const QString * text);
typedef void (* CmmSlotBool) (void * data, bool value);

class CmmReceiver : public QObject
{
   Q_OBJECT
public:
   CmmReceiver (QObject * parent, CmmSlot f, CmmSlotInt fi, void * d)
      : QObject (parent), func_str (nullptr), func_bool (nullptr), func (f), func_int (fi), data (d) { }
   CmmSlotStr func_str;
   CmmSlotBool func_bool;
public slots:
   void call () { if (func != nullptr) func (data); }
   void callInt (int value) { if (func_int != nullptr) func_int (data, value); }
   void callStr (const QString & text) { if (func_str != nullptr) func_str (data, & text); }
   void callBool (bool value) { if (func_bool != nullptr) func_bool (data, value); }
private:
   CmmSlot func;
   CmmSlotInt func_int;
   void * data;
};

extern "C"
{
   /* sender, signal without parameters or with ignored parameters ("clicked()"),
      function f (data) - returns 1 on success */
   int cmm_connect (QObject * sender, const char * signal, CmmSlot f, void * data);
   /* signal with an int parameter ("valueChanged(int)"), function f (data, value) */
   int cmm_connect_int (QObject * sender, const char * signal, CmmSlotInt f, void * data);
   /* signal with a QString parameter ("textChanged(QString)"), function f (data, text) */
   int cmm_connect_str (QObject * sender, const char * signal, CmmSlotStr f, void * data);
   /* signal with a bool parameter ("toggled(bool)"), function f (data, value) */
   int cmm_connect_bool (QObject * sender, const char * signal, CmmSlotBool f, void * data);
}

#endif
