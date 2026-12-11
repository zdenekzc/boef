/* objekty tridy C-- v miste, kde nejsou prikazy tela (docs/refactoring.md R9 krok 1):
   hodnota polozky ve tride (Num n = 5;), operator v argumentu konstruktoru (T x (a + b)),
   operator s docasnym objektem (Num (2) + a), implicitni hodnota parametru objektu,
   return s uklidem parametru hodnotou, (char) jako argument pretizene funkce */
#include <stdio.h>

class Num
{
public:
   int v;
   Num () { v = 0; }
   Num (int x) { v = x; }
   Num (const Num & o) { v = o.v; }
   ~Num () { v = -1; }
};

Num operator + (const Num & a, const Num & b) { return Num (a.v + b.v); }

class Holder
{
public:
   Num n = 5;
   Num m;
   Holder () { }
   Holder (Num x) : m (x) { }
};

int show (Num x = 3) { printf ("show %d\n", x.v); return x.v; }

Num twice (Num a) { return a + a; }

void put (int x) { printf ("int %d\n", x); }
void put (char c) { printf ("char %c\n", c); }

int main ()
{
   Holder h;
   printf ("h %d %d\n", h.n.v, h.m.v);
   Num a (1);
   Num b (2);
   Holder k (a + b);
   printf ("k %d %d\n", k.n.v, k.m.v);
   Num c = Num (10) + a;
   printf ("c %d\n", c.v);
   show ();
   show (b);
   Num t = twice (b);
   printf ("t %d\n", t.v);
   put ((char) ('0' + 7));
   put (7);
   return 0;
}
