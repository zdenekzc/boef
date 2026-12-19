// QList of pointers to functions (typedef QList <QtPluginInstanceFunction> of qpluginloader.cpp):
// the typedef as the argument of the template, new of a typedef of an instance, (* list) [i] ()
#include <QList>
#include <QString>
#include <stdio.h>
typedef int (* Fn) ();
typedef QList <Fn> FnList;
static int one () { return 1; }
static int two () { return 2; }
int main ()
{
    FnList * functions = new FnList;
    functions->append (one);
    functions->append (two);
    int sum = 0;
    for (int i = 0; i < functions->count (); ++ i)
        sum += (* functions) [i] ();
    printf ("%d\n", sum);
    return 0;
}
