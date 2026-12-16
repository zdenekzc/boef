// a program with the real std::map of libstdc++ compiled by cmm (cmm/test-libstdcxx.sh, part 4):
// the layout of _Rb_tree (a member template with a default value __is_pod (...), a partial
// specialization of _Node_traits), the symbols with std::pair <const int, int>; the code of
// the methods is made by g++
// cmm-support: template class std::map <int, int>; void cm_support_1 () { std::map <int, int> m; m.find (1) == m.end (); m.begin ()->second; ++ m.begin (); m.begin () != m.end (); }

#include <map>
#include <stdio.h>

int main ()
{
   std::map <int, int> m;
   m [1] = 10;
   m [2] = 20;
   for (int i = 3; i <= 50; i ++) m [i] = i * i;
   m [2] = 21;
   printf ("%d %d %d %d\n", (int) m.size (), m [1], m [2], m [50]);
   printf ("%d %d\n", (int) m.count (7), (int) m.count (70));
   std::map <int, int>::iterator it = m.find (7);
   printf ("%d %d\n", (int) (it == m.end ()), (int) (m.find (70) == m.end ()));
   printf ("%d %d\n", it->first, it->second);
   long sum = 0;
   for (std::map <int, int>::iterator i = m.begin (); i != m.end (); ++ i) sum += i->second;
   printf ("%ld\n", sum);
   m.erase (7);
   printf ("%d %d\n", (int) m.size (), (int) m.empty ());
   return 0;
}
