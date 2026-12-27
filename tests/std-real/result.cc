// The result of a function of the source made in the declared variable: T x = f ();
// (a std::string with a short text points into itself - it must not be moved as bytes)
#include <string>
#include <iostream>
using namespace std;
struct Rec
{
   string s;
   int n;
   Rec () : n (0) { }
};
struct Wide
{
   string a;
   string b;
   Rec r;
};
Rec make (int n, const char * t)
{
   Rec r;
   r.s = t;
   r.n = n;
   return r;
}
string text (int n)
{
   string s;
   for (int i = 0; i < n; i ++) s += "abcdefghij";
   return s;
}
string small () { return "ab"; }
Wide wide (int n)
{
   Wide w;
   w.a = text (n);
   w.b = small ();
   w.r = make (n, "in");
   return w;
}
string pass (string s) { s += "!"; return s; }
struct Maker
{
   string base;
   string get (int n) const { string r = base; for (int i = 0; i < n; i ++) r += "."; return r; }
   Rec rec () const { return make (7, base.c_str ()); }
};
int main ()
{
   Rec a = make (3, "a long text that does not fit into the small buffer of the string");
   Rec b = make (4, "short");
   cout << a.s << " " << a.n << " " << b.s << " " << b.n << endl;
   string t = text (5);
   string u = small ();
   string v = (text (1));
   cout << t << " " << u << " " << v << " " << text (2).size () << endl;
   u += "cd";
   b.s += "er";
   cout << u << " " << b.s << endl;
   Wide w = wide (2);
   cout << w.a << " " << w.b << " " << w.r.s << " " << w.r.n << endl;
   string p = pass (small ());
   string q = pass (text (3));
   cout << p << " " << q << endl;
   Maker m; m.base = "base";
   string g = m.get (3);
   Rec r = m.rec ();
   cout << g << " " << r.s << " " << r.n << endl;
   for (int i = 0; i < 3; i ++)
   {
      string each = text (i);
      Rec one = make (i, "x");
      cout << each.size () << one.s << one.n << " ";
   }
   cout << endl;
   return 0;
}
