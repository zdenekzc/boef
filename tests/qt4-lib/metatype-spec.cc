// qt_metatype_id of the explicit specializations of the metatypes of Qt 4.4.3 (inc/metatype-spec.h):
// QMetaTypeId2 <ulong> (the argument a typedef), QMetaTypeId <QTextOption::Tab> (a nested type:
// the text of :: in the key), QMetaTypeId <QGraphicsItem *> (qRegisterMetaType of a body read on
// demand: ConstructPtr cptr = qMetaTypeConstructHelper <T>; bound after the bodies are read)
#include <metatype-spec.h>
static int next_id = MType::User;
static int deletes = 0;
int MType::registerType (const char * name, Destructor d, Constructor c)
{
    void * o = c (0);
    d (o);
    deletes ++;
    printf ("registered %s\n", name);
    return next_id ++;
}
int main ()
{
    int a = mMetaTypeId <unsigned long> ();
    int b = mMetaTypeId <int> ();
    int c = mMetaTypeId <MItem *> ();
    int d = mMetaTypeId <MOption::Tab> ();
    int e = mMetaTypeId <MItem *> ();
    printf ("%d %d %d %d %d %d\n", a, b, c, d, e, deletes);
    return 0;
}
