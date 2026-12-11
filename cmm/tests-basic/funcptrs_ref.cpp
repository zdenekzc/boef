/* objekt tridy C-- hodnotou pres ukazatel na funkci (pole struktur s polozkou
   void (* run) (T), lokalni ukazatel): volajici vytvori kopii, volana funkce ji zrusi
   (samopreklad: tabulka cmm_passes, docs/refactoring.md R9 krok 2); objekty hodnotou
   za 6. parametrem (pasm: adresa na zasobniku) */
#include <stdio.h>

int live = 0;
int made = 0;

class Val
{
public:
   int v;
   Val () { v = 0; live ++; made ++; }
   Val (int x) { v = x; live ++; made ++; }
   Val (const Val & o) { v = o.v; live ++; made ++; }
   ~Val () { live --; }
};

int sum = 0;

void add (int k, Val x) { sum += k * x.v; }
void sub (int k, Val x) { sum -= k + x.v; }
int peek (const Val & x) { return x.v; }

// objekty za 6. parametrem (pasm: na zasobniku adresa originalu)
int many (int a, int b, int c, int d, int e, int f, Val x, int g, Val y)
{
   x.v ++;
   return a + b + c + d + e + f + x.v + g + y.v;
}

struct Step
{
   const char * name;
   void (* run) (int k, Val x);
};

static const Step steps [] =
{
   { "add", add },
   { "sub", sub },
   { "add", add },
};

int main ()
{
   Val a (10);
   for (int i = 0; i < (int) (sizeof (steps) / sizeof (steps [0])); i ++)
      steps [i].run (i + 1, a);
   printf ("sum %d live %d\n", sum, live);

   void (* f) (int, Val) = add;
   f (2, a);
   Val b (5);
   f (1, b);
   int (* g) (const Val &) = peek;
   printf ("sum %d peek %d live %d\n", sum, g (a), live);
   printf ("many %d", many (1, 2, 3, 4, 5, 6, a, 7, b));
   int (* m) (int, int, int, int, int, int, Val, int, Val) = many;
   printf (" %d a %d live %d\n", m (1, 1, 1, 1, 1, 1, b, 1, a), a.v, live);
   printf ("made %d\n", made);
   return 0;
}
