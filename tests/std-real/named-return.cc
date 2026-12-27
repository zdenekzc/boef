// return s; with a local std::string: the variable is made in the place of the result when every
// return of the function gives it (nrvo_decl of pasm), otherwise it is copied and destroyed
#include <string>
#include <vector>
#include <iostream>
using namespace std;
string plain (int n) { string s; for (int i = 0; i < n; i ++) s += "ab"; return s; }
string early (int n)
{
   string s = "start";
   string other = "another text, long enough to be on the heap";
   if (n < 0) return s;
   for (int i = 0; i < n; i ++)
   {
      string step = other.substr (0, i);
      s += step;
      if (s.size () > 20) return s;
   }
   return s;
}
string mixed (int n)
{
   string s = "mixed";
   if (n == 0) return "zero";
   if (n == 1) return s + "+one";
   s += "!";
   return s;
}
string inner (int n)
{
   for (int i = 0; i < 5; i ++)
   {
      string s = plain (i);
      if (i == n) return s;
   }
   string s = "none";
   return s;
}
string from_call (int n) { string s = plain (n); s += "."; return s; }
string copy_of (const string & o) { string s = o; s += "?"; return s; }
string sized (int n) { string s (n, 'x'); return s; }
string sw (int n)
{
   string s;
   switch (n)
   {
      case 0: s = "zero"; return s;
      case 1: s = "one"; break;
      default: s = "many";
   }
   s += "!";
   return s;
}
struct Box
{
   string name;
   string get () const { string r = name; r += "#"; return r; }
   string twice () const { string r = get (); r += get (); return r; }
};
int main ()
{
   cout << plain (0) << "|" << plain (3) << "|" << plain (20) << endl;
   cout << early (-1) << "|" << early (2) << "|" << early (30) << endl;
   cout << mixed (0) << "|" << mixed (1) << "|" << mixed (2) << endl;
   cout << inner (2) << "|" << inner (9) << endl;
   cout << from_call (2) << "|" << copy_of ("orig") << "|" << sized (3) << endl;
   cout << sw (0) << "|" << sw (1) << "|" << sw (2) << endl;
   Box b; b.name = "box";
   string t = b.twice ();
   string u = plain (40);
   u = from_call (1);
   cout << t << "|" << u << endl;
   return 0;
}
