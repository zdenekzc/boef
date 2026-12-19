// methods of a nested class defined outside: a parameter of the type of the nested class and a
// name of the class around it in the body (QRegExpEngine::Box of qregexp.cpp)
#include <QString>
#include <QMap>
#include <stdio.h>
class Engine
{
public:
    Engine () : n (4) { }
    enum { MaxRefs = 14 };
    class Box
    {
    public:
        Box (Engine * engine);
        Box (const Box & b) { operator= (b); }
        Box & operator= (const Box & b);
        void clear () { operator= (Box (eng)); }
        void set (int v);
        int total () const { return minl + str.length () + lanchors.size () + eng->n; }
    private:
        Engine * eng;
        QMap <int, int> lanchors;
        QString str;
        int minl;
    };
    friend class Box;
    int n;
};
Engine::Box::Box (Engine * engine) : eng (engine), minl (0) { }
void Engine::Box::set (int v)
{
    minl = v;
    str = QString::number (v);
    if (v >= 1 && v <= MaxRefs) lanchors.insert (v, v);
}
Engine::Box & Engine::Box::operator= (const Box & b)
{
    eng = b.eng;
    lanchors = b.lanchors;
    str = b.str;
    minl = b.minl;
    return * this;
}
int main ()
{
    Engine e;
    Engine::Box a (& e);
    a.set (12);
    Engine::Box b (a);
    Engine::Box c (& e);
    c = b;
    b.clear ();
    printf ("%d %d %d\n", a.total (), b.total (), c.total ());
    return 0;
}
