// return r; with a local object of a class of the source that has members of classes of C++:
// the variable is made in the place of the result when every return of the function gives it
// (nrvo_decl of pasm, src_result_var), otherwise it is copied and destroyed
#include <string>
#include <vector>
#include <iostream>
// cmm-support: template class std::vector <int>; void cm_support_1 () { std::vector <int> x; }
using namespace std;
int made = 0, copied = 0, ended = 0;
struct Rec
{
   string s;
   int n;
   Rec () : n (0) { }
};
struct Plain
{
   string a;
   vector <int> v;
};
struct Count
{
   string s;
   Count () { made ++; }
   Count (const char * t) : s (t) { made ++; }
   Count (const Count & o) : s (o.s) { copied ++; }
   ~ Count () { ended ++; }
};
struct Wide
{
   string a;
   Rec r;
   Count c;
   int tail [3];
};
Rec make (int n, const char * t) { Rec r; r.s = t; r.n = n; return r; }
Rec early (int n)
{
   Rec r;
   r.s = "start";
   string other = "another text, long enough to be on the heap";
   if (n < 0) return r;
   for (int i = 0; i < n; i ++)
   {
      Rec step = make (i, "st");
      r.s += step.s;
      r.n += step.n;
      if (r.s.size () > 12) return r;
   }
   return r;
}
Rec mixed (int n)
{
   Rec r;
   r.s = "mixed";
   if (n == 0) return make (0, "zero");
   if (n == 1) { Rec q; q.s = r.s + "+one"; q.n = 1; return q; }
   r.n = n;
   return r;
}
Rec inner (int n)
{
   for (int i = 0; i < 5; i ++)
   {
      Rec r = make (i, "loop value that is long enough for the heap");
      if (i == n) return r;
   }
   Rec r;
   r.s = "none";
   return r;
}
Rec from_call (int n) { Rec r = make (n, "call"); r.s += "."; return r; }
Rec copy_of (const Rec & o) { Rec r = o; r.s += "?"; r.n ++; return r; }
Plain plain (int n)
{
   Plain p;
   for (int i = 0; i < n; i ++) { p.a += "xy"; p.v.push_back (i * i); }
   return p;
}
Count count (const char * t) { Count c (t); c.s += "#"; return c; }
Count count_two (bool f)
{
   Count a ("first");
   Count b ("second");
   if (f) return a;
   return b;
}
Wide wide (int n)
{
   Wide w;
   w.a = "wide";
   w.r = make (n, "inside");
   w.c.s = "counted";
   for (int i = 0; i < 3; i ++) w.tail [i] = n + i;
   return w;
}
Rec sw (int n)
{
   Rec r;
   switch (n)
   {
      case 0: r.s = "zero"; return r;
      case 1: r.s = "one"; break;
      default: r.s = "many";
   }
   r.n = n;
   return r;
}
int length (Rec r) { return (int) r.s.size () + r.n; }
Rec * address (Rec & r) { return & r; }
Rec uses (int n)
{
   Rec r;
   r.s = "uses";
   Rec * p = address (r);
   p->n = n;
   r.n += length (r);
   Rec other = r;
   other.s += "-other";
   r = other;
   return r;
}
struct Box
{
   string name;
   Rec get () const { Rec r; r.s = name; r.s += "#"; r.n = 1; return r; }
   Rec twice () const { Rec r = get (); Rec q = get (); r.s += q.s; r.n += q.n; return r; }
};
void show (const Rec & r) { cout << r.s << ":" << r.n << "|"; }
int main ()
{
   show (make (1, "a")); show (make (2, "a long text that does not fit into the small buffer")); cout << endl;
   show (early (-1)); show (early (2)); show (early (30)); cout << endl;
   show (mixed (0)); show (mixed (1)); show (mixed (2)); cout << endl;
   show (inner (2)); show (inner (9)); cout << endl;
   show (from_call (2)); show (copy_of (make (5, "orig"))); show (sw (0)); show (sw (1)); show (sw (2)); cout << endl;
   Plain p = plain (4);
   cout << p.a << " " << p.v.size () << " " << p.v [3] << endl;
   {
      Count c = count ("one");
      Count d = count_two (true);
      Count e = count_two (false);
      cout << c.s << " " << d.s << " " << e.s << endl;
      Wide w = wide (5);
      Wide x;
      x = wide (7);
      cout << w.a << " " << w.r.s << w.r.n << " " << w.c.s << " " << w.tail [2] << " " << x.r.n << x.tail [0] << endl;
   }
   cout << "made " << made << " ended " << ended << " balance " << (made + copied - ended) << endl;
   show (uses (3));
   Box b; b.name = "box";
   Rec t = b.twice ();
   Rec u = make (9, "u");
   u = from_call (1);
   show (t); show (u); cout << endl;
   return 0;
}
