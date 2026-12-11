#include <stdio.h>
#include <iostream>
using namespace std;

class Num
{
public:
   int v;
   Num (int a) { v = a; }
   ~Num () { printf ("~Num %d\n", v); }
   Num operator + (const Num & o) const { return Num (v + o.v); }
};

int twice (int x) { return 2 * x; }
double twice (double x) { return 2 * x; }

Num make (bool c)
{
   Num a (1);
   Num b (2);
   return c ? a + b : Num (7);
}

int main ()
{
   Num s = make (true);
   cout << s.v << " " << twice (3) << " " << twice (1.5) << endl;
   return 0;
}
