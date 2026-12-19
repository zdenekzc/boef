/* member-pointer.c - pointers to data members: & S::m, x .* pm, p ->* pm (offsets, cm_member_at) */
#include <stdio.h>
struct Box
{
   int a;
   int b;
   long c;
};
long Box::* gpm = & Box::c;
int main ()
{
   Box x;
   x.a = 1; x.b = 2; x.c = 3;
   int Box::* pm = & Box::b;
   Box * p = & x;
   printf ("%d %d\n", x .* pm, p ->* pm);
   pm = & Box::a;
   x .* pm = 7;
   printf ("%d %d\n", x.a, p ->* pm);
   printf ("%ld\n", x .* gpm);
   return 0;
}
