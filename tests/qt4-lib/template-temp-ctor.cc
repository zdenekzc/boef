// a temporary of an instance of a class template of a header, T <A> (...) - Q_ARG (bool, on)

struct PlainBase { const char * n; const void * d; PlainBase (const char * a, const void * b) : n (a), d (b) { } };
template <class T> class A3 : public PlainBase
{
public:
    inline A3 (const char * aName, const T & aData) : PlainBase (aName, static_cast <const void *> (& aData)) {}
};
template <class T> class B3
{
public:
    const void * d;
    inline B3 (const char * aName, const T & aData) : d (& aData) {}
};
template <class T> class C3
{
public:
    const void * d;
    inline C3 (const T & aData) { d = & aData; }
};
#include <QObject>
template <class T> class MyArg : public QGenericArgument
{
public:
    inline MyArg (const char * aName, const T & aData) : QGenericArgument (aName, static_cast <const void *> (& aData)) {}
};
template <class T> class MyArg2 : public QGenericArgument
{
public:
    inline MyArg2 (const char * aName, const T & aData) : QGenericArgument (aName, static_cast <const void *> (& aData)) {}
};

#include <stdio.h>
static void show (QGenericArgument a) { printf ("%s %d\n", a.name (), * (const int *) a.data ()); }
static void showp (const PlainBase & a) { printf ("%s %d\n", a.n, * (const int *) a.d); }
int main ()
{
    int n = 7;
    MyArg <int> x ("a", n);
    show (x);
    showp (A3 <int> ("p", n));
    return 0;
}
