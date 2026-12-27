// error: jumps over the declaration
#include <stdio.h>
class Res
{
public:
   int id;
   Res (int i) { id = i; }
   ~Res () { printf ("drop %d\n", id); }
};
int main ()
{
   goto later;
   Res r (1);
later:
   printf ("%d\n", r.id);
   return 0;
}
