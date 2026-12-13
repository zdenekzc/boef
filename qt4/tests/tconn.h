#include <QtCore/qatomic.h>
#include <QtCore/qlist.h>
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
struct Conn { void * receiver; int method; uint connectionType : 3; QBasicAtomicPointer<int> argumentTypes; };
int * conn_types (const QList<QByteArray> & typeNames);
long conn_sum (const Conn & c, void * * argv, int * out_types, long * out_args);
bool conn_set (const Conn & c, int * tmp);
