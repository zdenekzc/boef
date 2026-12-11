/* expl.h: explicitni instance (docs/plan.md bod 7.19) - expl-a.c je definuje, expl-b.c je vidi
   jen pres extern template */
template <class T> class Box
{
public:
   T v;
   Box () { v = 0; }
   T get () { return v; }
   T twice () { return v + v; }   // v expl-a.c nepouzita - prelozi ji jen explicitni instance
   virtual T shift (T d) { return v + d; }
   template <class U> U scale (U x) { return x * v; }   // sablona metody (bod 7.27)
};
class Calc
{
public:
   int k;
   template <class U> U conv (U x) { return x + k; }
};
template <class T> T sq (T x) { return x * x; }
template <class T> T add3 (T a, T b, T c) { return a + b + c; }
