/* specializace metody instance a explicitni instance metody (docs/plan.md bod 7.22):
   template <> int Box <int>::get () nahradi telo metody jen pro Box <int> (jako g++) */
#include <stdio.h>
template <class T> class Box
{
public:
   T v;
   T get () { return v; }
   int id ();
   int twice () { return id () * 2; }
};
template <class T> int Box <T>::id () { return 1; }
template <> int Box <int>::get () { return v + 40; }      // metoda ve tride
template <> int Box <char>::id () { return 2; }           // metoda vzoru mimo tridu
template int Box <short>::id ();                          // explicitni instance metody
template <class T> int show (Box <T> & b) { return b.id (); }
int main ()
{
   Box <int> a;
   a.v = 2;
   Box <double> b;
   b.v = 2.5;
   Box <char> c;
   printf ("%d %g %d %d %d\n", a.get (), b.get (), a.id (), c.id (), b.id ());
   printf ("%d %d %d\n", c.twice (), a.twice (), show (c));
   return 0;
}
