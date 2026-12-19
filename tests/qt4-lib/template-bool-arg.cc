// a function template called with false for a parameter bool (qt_stroke_side of qstroker.cpp)
#include <QLineF>
#include <stdio.h>
class Stroker;
class Fw { public: Fw (int n) : k (n) { } bool hasNext () const { return k > 0; } int next () { return k --; } int k; };
class Bw { public: Bw (int n) : k (0), n (n) { } bool hasNext () const { return k < n; } int next () { return ++ k; } int k, n; };
class Stroker
{
public:
    int sum;
    Stroker () : sum (0) { }
    void process ();
};
template <class Iterator> bool side (Iterator *it, Stroker *stroker, bool capFirst, QLineF *startTangent)
{
    while (it->hasNext ()) stroker->sum += it->next ();
    if (startTangent) * startTangent = QLineF (0, 0, 1, 1);
    return capFirst;
}
void Stroker::process ()
{
    Fw fwit (3);
    Bw bwit (2);
    QLineF a, b;
    bool fc = side (& fwit, this, false, & a);
    bool bc = side (& bwit, this, ! fc, & b);
    sum += bc ? 100 : 0;
}
int main ()
{
    Stroker s;
    s.process ();
    printf ("%d\n", s.sum);
    return 0;
}
