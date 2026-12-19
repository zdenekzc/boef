// const / volatile after the name of a type in a header (qgrayraster.c: TPos volatile min;
// qgb18030codec.cpp: static quint16 const table [] = { ... })
#include <QString>
typedef long HPos;
struct HWorker
{
    HPos volatile min, max;
    int volatile n;
    QString const * name;
};
static quint16 const h_table [4] = { 10, 20, 30, 40 };
template <class X> X const & h_first (X const & a, X const & b) { return a < b ? a : b; }
inline int h_sum (HWorker const & w) { return int (w.min + w.max + w.n) + w.name->length (); }
