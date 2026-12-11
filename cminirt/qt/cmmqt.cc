/* cmmqt.cc - signals of Qt connected to functions of C-- (cmmqt.h): cmm_connect, cmm_connect_int,
   cmm_connect_str, cmm_connect_bool.  Compiled by g++ together with moc_cmmqt.cpp (the receiver
   CmmReceiver needs moc) into _build/qt/cmmqt.o (cmm/qt-env.sh). */

#include "cmmqt.h"
#include <QByteArray>

static int cmm_connect_any (QObject * sender, const char * signal, CmmSlot f, CmmSlotInt fi, void * data,
                            CmmSlotStr fs = nullptr, CmmSlotBool fb = nullptr)
{
   if (sender == nullptr || signal == nullptr) return 0;
   QByteArray sig = signal;
   if (! sig.startsWith ('2')) sig.prepend ('2');   // SIGNAL ("clicked()") => "2clicked()"
   CmmReceiver * r = new CmmReceiver (sender, f, fi, data);
   r->func_str = fs;
   r->func_bool = fb;
   const char * slot = fi != nullptr ? SLOT (callInt (int)) : fs != nullptr ? SLOT (callStr (QString)) :
                       fb != nullptr ? SLOT (callBool (bool)) : SLOT (call ());
   bool ok = QObject::connect (sender, sig.constData (), r, slot);
   if (! ok) delete r;
   return ok ? 1 : 0;
}

extern "C" int cmm_connect (QObject * sender, const char * signal, CmmSlot f, void * data)
{
   return cmm_connect_any (sender, signal, f, nullptr, data);
}

extern "C" int cmm_connect_int (QObject * sender, const char * signal, CmmSlotInt f, void * data)
{
   return cmm_connect_any (sender, signal, nullptr, f, data);
}

extern "C" int cmm_connect_str (QObject * sender, const char * signal, CmmSlotStr f, void * data)
{
   return cmm_connect_any (sender, signal, nullptr, nullptr, data, f, nullptr);
}

extern "C" int cmm_connect_bool (QObject * sender, const char * signal, CmmSlotBool f, void * data)
{
   return cmm_connect_any (sender, signal, nullptr, nullptr, data, nullptr, f);
}

#include "moc_cmmqt.cpp"
