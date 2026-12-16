// a program with the real std::vector of libstdc++ compiled by cmm (cmm/test-libstdcxx.sh, part 4):
// the layout of the instance, its symbols; the code of its methods is made by g++
// cmm-support: template class std::vector <int>; void cm_support_1 () { std::vector <int> x; }

#include <vector>
#include <stdio.h>
int main ()
{
   std::vector <int> v;
   v.push_back (3);
   v.push_back (4);
   for (int i = 0; i < 100; i ++) v.push_back (i * i);
   long sum = 0;
   for (unsigned long i = 0; i < v.size (); i ++) sum += v [i];
   printf ("%d %d %d %ld\n", (int) v.size (), v [1], v [101], sum);
   return 0;
}
