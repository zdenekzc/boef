// using.cc - using std::string; (a declaration, not using namespace std;) in the source: at the
// top, in a namespace and in a function
#include <cstdio>
#include <string>
namespace app { using std::string; string name () { return "app"; } }
int length (int n)
{
   using std::string;
   string s = "x";
   for (int i = 0; i < n; i ++) s += "y";
   return (int) s.size ();
}
using std::string;
string top () { string a = "abc"; a += "d"; return a; }
int main ()
{
   std::string a = app::name ();
   string b = top ();
   printf ("[%s] %d [%s] %d\n", a.c_str (), length (3), b.c_str (), (int) b.size ());
   return 0;
}
