// a program with the real std::string of libstdc++ compiled by cmm (cmm/test-libstdcxx.sh,
// part 4): the layout of std::__cxx11::basic_string <char> (32 bytes), its symbols with the
// inline namespace; the code of the methods is in libstdc++.so, nothing is made by g++

#include <string>
#include <stdio.h>

std::string twice (const std::string & s)
{
   std::string r = s;
   r += s;
   return r;
}

int count (std::string s, char c)
{
   int n = 0;
   for (unsigned long i = 0; i < s.length (); i ++)
      if (s [i] == c) n ++;
   return n;
}

int main ()
{
   std::string a ("abc");
   std::string b = a;
   b += "def";
   b += 'g';
   printf ("%d %s\n", (int) b.length (), b.c_str ());
   std::string c = twice (b);
   printf ("%d %d %s\n", (int) c.size (), count (c, 'd'), c.c_str ());
   std::string d;
   d = c.substr (3, 4);
   printf ("%s %d %d %d\n", d.c_str (), (int) d.empty (), (int) c.find ("efg"), (int) (a == b));
   a = "a longer text that does not fit into the local buffer of the string";
   b = a;
   printf ("%d %d %d\n", (int) b.size (), (int) (a == b), (int) (a.compare (d) < 0));   // (only the sign is defined)
   std::string e = a + " / " + d;
   printf ("%s\n", e.c_str ());
   return 0;
}
