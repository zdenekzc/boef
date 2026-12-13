#include "tconn.h"
static int MARK = 0;
int * conn_types (const QList<QByteArray> & typeNames)
{
    int *types = static_cast<int *>(qMalloc((typeNames.count() + 1) * sizeof(int)));
    for (int i = 0; i < typeNames.count(); ++i) {
        const QByteArray typeName = typeNames.at(i);
        if (typeName.endsWith('*'))
            types[i] = QMetaType::VoidStar;
        else
            types[i] = QMetaType::type(typeName);
        if (!types[i]) {
            qFree(types);
            return 0;
        }
    }
    types[typeNames.count()] = 0;
    return types;
}
bool conn_set (const Conn & c, int * tmp)
{
    if (!c.argumentTypes || c.argumentTypes != &MARK) {
        Conn &x = const_cast<Conn &>(c);
        if (!tmp)
            tmp = &MARK;
        if (!x.argumentTypes.testAndSetOrdered(0, tmp)) {
            if (tmp != &MARK)
                return false;
        }
    }
    if (c.argumentTypes == &MARK)
        return false;
    return true;
}
long conn_sum (const Conn & c, void * * argv, int * out_types, long * out_args)
{
    int nargs = 1;
    while (c.argumentTypes[nargs-1])
        ++nargs;
    int *types = (int *) qMalloc(nargs*sizeof(int));
    long *args = (long *) qMalloc(nargs*sizeof(long));
    types[0] = 0;
    args[0] = 0;
    for (int n = 1; n < nargs; ++n)
        args[n] = (long) argv[n] + (types[n] = c.argumentTypes[n-1]);
    long sum = nargs;
    for (int n = 0; n < nargs; ++n) { sum = sum * 10 + types [n] + args [n]; out_types [n] = types [n]; out_args [n] = args [n]; }
    return sum;
}
