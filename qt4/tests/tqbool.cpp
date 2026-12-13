// QBool for bool (qapplication_qws.cpp); tqbool-cmm.cpp by cmm (test-cmm.sh)
#include "tqbool.h"
#include <stdio.h>
int Eff::count = 0;
void Eff::setEnabled (int which, bool enable) { if (enable) count += which; }
int main ()
{
    QStringList l; l << QLatin1String ("general") << QLatin1String ("fademenu") << QLatin1String ("animatemenu");
    printf ("%d\n", Eff::test (l));
    printf ("%d %d\n", (int) Eff::has (QLatin1String ("hello world"), "lo w"), (int) Eff::has (QLatin1String ("hello"), "x"));
    return 0;
}
