// a class of the source with a std::string member and a base class, or with an array of
// objects, copied and returned by value (cmm/test-libstdcxx.sh, part 4): the copy is made member
// by member, and the result of a call is not moved as bytes to its variable - the text of the
// moved std::string pointed into the local buffer of the result

#include <string>
#include <stdio.h>
using namespace std;

struct Base { int id; string tag; };
struct Named : Base { string name; int n; };
struct Row { string cell [3]; int n; };
struct Outer { Named in; Row row; };

Named change (Named v) { v.name += "+"; v.tag += "-"; return v; }
Named pass (Named v) { return change (v); }

struct Item
{
   string text;
   Item (string t) : text (t) { }
};

Item item (string s) { return Item (s + "!"); }

int main ()
{
   Named a;
   a.id = 1; a.tag = "tag"; a.name = "abc"; a.n = 7;
   Named b = a;                 // a copy in a declaration
   Named c;
   c = a;                       // an assignment
   a.name = "changed"; a.tag = "T2";
   printf ("%s %s %d | %s %s %d | %s %s\n", a.name.c_str (), a.tag.c_str (), a.n,
           b.name.c_str (), b.tag.c_str (), b.n, c.name.c_str (), c.tag.c_str ());
   Named d = change (b);
   printf ("%s %s | %s %s\n", d.name.c_str (), d.tag.c_str (), b.name.c_str (), b.tag.c_str ());

   c = pass (d);                // the result assigned
   pass (c);                    // the result not used
   printf ("%s %s %d\n", c.name.c_str (), c.tag.c_str (), (int) pass (c).name.length ());
   Item i = item ("it");
   Item j = item ("an item with a text longer than the local buffer");
   i = j;
   j = item ("j");
   printf ("%s %s\n", i.text.c_str (), j.text.c_str ());

   Row r;
   r.cell [0] = "one"; r.cell [1] = "two"; r.cell [2] = "a text longer than the local buffer"; r.n = 3;
   Row s = r;
   Row t;
   t = r;
   r.cell [0] = "ONE"; r.cell [2] = "short";
   printf ("%s %s %s | %s %s %s | %s %s %s\n", r.cell [0].c_str (), r.cell [1].c_str (), r.cell [2].c_str (),
           s.cell [0].c_str (), s.cell [1].c_str (), s.cell [2].c_str (),
           t.cell [0].c_str (), t.cell [1].c_str (), t.cell [2].c_str ());

   Outer o;
   o.in = b; o.row = s;
   Outer q = o;
   o.in.name = "x"; o.row.cell [1] = "y";
   printf ("%s %s | %s %s\n", o.in.name.c_str (), o.row.cell [1].c_str (), q.in.name.c_str (), q.row.cell [1].c_str ());
   return 0;
}
