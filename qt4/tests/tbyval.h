#include <QtCore/qobject.h>
#include <QtCore/qstring.h>
int bv_test (const QString & s);
int bv_gxx (QString s);     // compiled by g++, changes its parameter
int bv_cmm (QString s, int k);   // compiled by cmm, changes its parameter
