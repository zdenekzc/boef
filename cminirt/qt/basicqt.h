/* basicqt.h - C interface between the C-- interpreter and Qt (basicqt.cc).
   No Qt types cross the interface: basic.cc calls bqt_dispatch through libffi,
   the shared library uses QUiLoader, QMetaType and QMetaObject internally. */

#ifndef BASICQT_H
#define BASICQT_H

struct BasicQtCall
{
   int operation;
   const char * class_name;
   const char * method_name;
   const char * text;
   void * object;
   void * receiver;
   void * result;
   void * callback;
   void * * args;
   int argc;
   int callback_kind;
};

enum BasicQtOperation
{
   BQT_CREATE = 1,       // class_name, object = parent => QObject *
   BQT_CONSTRUCT = 2,    // object = target, class_name, optional text / result = copy
   BQT_DESTRUCT = 3,     // object, class_name => 1 when QMetaType handles it
   BQT_INVOKE = 4,       // object, method_name, args / argc, result => 1 when invoked
   BQT_CONNECT = 5       // object = sender, receiver, method_name = signal, callback
};

extern "C" void * bqt_dispatch (BasicQtCall * call);

#endif
