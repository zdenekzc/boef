// const / volatile after the name of a type (a typedef, a class, a parameter of a template) or
// after the words of a simple type: TPos volatile min, quint16 const table [], T const & x
#include <cv-after-type.h>
#include <stdio.h>
typedef unsigned short TPos;
struct Band { TPos volatile min, max; int volatile n; unsigned char volatile flag; };
static TPos const table [] = { 1, 2, 3 };
static unsigned short const ushorts [2] = { 7, 8 };
struct Point { int x, y; };
static Point const origin = { 5, 6 };
static int len (QString const & s) { return s.length (); }
static int dist (Point const * p) { return p->x + p->y; }
template <class T> T const & larger (T const & a, T const & b) { return a < b ? b : a; }
int main ()
{
    Band b;
    b.min = 3; b.max = 4; b.n = 5; b.flag = 1;
    QString s = QString::fromLatin1 ("abcd");
    HWorker w;
    w.min = 1; w.max = 2; w.n = 3; w.name = & s;
    printf ("%d %d %d %d\n", b.min + b.max + b.n + b.flag, table [2] + ushorts [1], dist (& origin), len (s));
    printf ("%d %d %d %d\n", h_sum (w), h_table [3], h_first (4, 9), larger (4, 9));
    return 0;
}
