/* odr.h: sablona pro kontrolu ODR v .ti (test-ti.sh) - s -D ODR_BIG ma jine telo metody */
template <class T> class Cell
{
public:
   T v;
#ifdef ODR_BIG
   T get () { return v + 100; }
#else
   T get () { return v; }
#endif
};
#ifdef ODR_SPEC
template <> class Cell <char>
{
public:
   char v;
   char get () { return 'x'; }
};
#endif
#ifdef ODR_FUNC
template <class T> T odrf (T x) { return x + 1; }
#else
template <class T> T odrf (T x) { return x; }
#endif
struct Pt
{
   int x;
#ifdef ODR_PT
   double y;   // jine rozlozeni typu argumentu Cell <Pt> (bod 7.28)
#endif
};
