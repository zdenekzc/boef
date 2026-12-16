// objects passed by value (cmm/test-libstdcxx.sh, part 4): the parameter is the temporary that
// the caller made - the callee works with it in its place (it was moved to the frame as bytes:
// a std::string with its text in its local buffer then pointed into the temporary of the caller)

#include <string>
#include <stdio.h>
using namespace std;

string grow (string s, int n)
{
   for (int i = 0; i < n; i ++) s += "xy";
   s [0] = 'Z';
   return s;
}

int len (string s) { s += "!"; return (int) s.length (); }

// (the seventh argument and the next ones are on the stack of the caller)
int many (int a, int b, int c, int d, int e, string s, string t, int f)
{
   s += t;
   t = s + s;
   return a + b + c + d + e + f + (int) s.length () + (int) t.length ();
}

struct Pair { string first; string second; };

string join (Pair p, string sep) { p.first += sep; p.first += p.second; return p.first; }

int main ()
{
   string a = "abc";
   string b = grow (a, 1);
   string c = grow (a, 20);
   printf ("%s %s %d %s\n", a.c_str (), b.c_str (), (int) c.length (), c.c_str ());
   printf ("%d %d %s\n", len (a), len (c), a.c_str ());
   printf ("%d %s\n", many (1, 2, 3, 4, 5, a, "0123456789abcdefghij", 6), a.c_str ());
   Pair p;
   p.first = "left";
   p.second = "right";
   printf ("%s %s %s\n", join (p, " and ").c_str (), p.first.c_str (), p.second.c_str ());
   return 0;
}
