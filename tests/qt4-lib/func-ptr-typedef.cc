// a typedef of a pointer to a function declared in a header, as a parameter and as the argument
// of QList (qRegisterStaticPluginInstanceFunction of qpluginloader.cpp)
#include <fn-typedef.h>
#include <QList>
#include <stdio.h>
typedef QList <PluginFn> FnList;
Q_GLOBAL_STATIC (FnList, the_list)
static QObject * one () { return 0; }
void regPluginFn (PluginFn function)
{
    the_list ()->append (function);
}
int main ()
{
    regPluginFn (one);
    FnList * functions = the_list ();
    int n = 0;
    if (functions)
        for (int i = 0; i < functions->count (); ++ i)
            if ((* functions) [i] () == 0) n ++;
    printf ("%d %d\n", the_list ()->count (), n);
    return 0;
}
