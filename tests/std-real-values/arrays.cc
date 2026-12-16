// arrays.cc - arrays of objects of a class of C++ with a list of values: global, static in a
// function (filled at the first pass of the declaration); every element is constructed in its
// place (a short std::string holds the address of its own bytes)
#include <cstdio>
#include <string>
using namespace std;
static const string names [3] = { "one", "two", "a text longer than fifteen characters" };
string conv (int param)
{
   static const string table [4] = { "end of source", "identifier", "(", "long text of more than fifteen chars" };
   if (param < 0 || param >= 4) return "???";
   return table [param];
}
int calls (int i)
{
   static string local [2] = { "a", "b" };
   local [i] += "c";
   return (int) (local [0].size () * 10 + local [1].size ());
}
int main ()
{
   for (int i = -1; i < 5; i ++) { string a = conv (i); printf ("[%s] ", a.c_str ()); }
   printf ("\n");
   for (int i = 0; i < 3; i ++) { string a = names [i]; printf ("[%s] ", a.c_str ()); }
   int c1 = calls (0), c2 = calls (1), c3 = calls (1);
   printf ("\n%d %d %d\n", c1, c2, c3);
   return 0;
}
