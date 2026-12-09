/* cmmfeat.c - konstrukce ze zdroju cmm, ktere c-mini umi kvuli bootstrapu cmm bez g++
   (README.txt, kapitola 54): deklarace v podmince (if, else if, while, switch),
   long long a pripony LL / ULL, inicializace polozek ve tride, prostory jmen
   (X::jmeno), Sequence / Dictionary struktur, string + pole znaku, extern "C" { },
   metoda skryvajici virtualni metodu baze (jine parametry), polozka se stejnym jmenem
   jako v bazi, typedef ve tride */

#include <stdio.h>
#include <string.h>
#include <string>
using namespace std;

extern "C" {
   int helper_c (int x);
}

int helper_c (int x) { return x * 3; }

namespace Geo
{
   enum Kind { Point = 1, Line = 2 };
   const int Scale = 10;
   int area (int a, int b) { return a * b * Scale; }
}

namespace Outer { namespace Inner { const long long Big = 0x100000000LL; } }

class Shape
{
public:
   int id = 0;
   string name = "shape";
   Shape * next = nullptr;
   virtual ~Shape () { }
   virtual int size () { return 1; }
   virtual Shape * asShape () { return this; }
   virtual int describe (int k) { return k; }
};

class Box : public Shape
{
public:
   typedef Shape super;
   int w = 2;
   int h = 3;
   Box * next = nullptr;          // skryva Shape::next
   Box (int width) : w (width) { id = 7; }
   int size () { return w * h; }
   int describe (int k, bool twice) { return twice ? 2 * k : k; }   // skryva Shape::describe
   int base_size () { super * s = this; return super::size () + s->id; }
};

class Circle : public Shape
{
public:
   typedef Shape super;           // stejne jmeno typedef v jine tride
   int r = 5;
   int size () { return 3 * r * r; }
   int base_size () { return super::size () * 10; }
};

struct Loc
{
   long off;
   int base;
   bool in_this;
};

struct Var
{
   Loc loc;
   const char * name;
   int kind;
};

Shape * pick (Shape * a, Shape * b, int i)
{
   if (i % 3 == 0) return nullptr;
   return i % 3 == 1 ? a : b;
}

int countdown (int & n) { n --; return n; }

int main ()
{
   /* deklarace v podminkach */
   Box & box = * new Box (4);
   Circle circle;
   for (int i = 0; i < 4; i ++)
   {
      if (Shape * s = pick (&box, &circle, i))
         printf ("if %d %d %s\n", i, s->size (), s->name.c_str ());
      else if (int z = i * 10)
         printf ("else if %d\n", z);
      else
         printf ("none %d\n", i);
   }
   int n = 5;
   while (int v = countdown (n))
   {
      if (v == 3) continue;
      printf ("while %d\n", v);
   }
   switch (int q = n + 2)
   {
      case 2:  printf ("switch %d\n", q); break;
      default: printf ("switch default\n");
   }

   /* long long, pripony */
   long long big = 0x7fffffffLL + 1;
   unsigned long long umax = 18446744073709551615ULL;
   printf ("long long %lld %llu %lld\n", big, umax, Outer::Inner::Big);

   /* inicializace polozek ve tride */
   Shape plain;
   printf ("init %d %s %d | %d %d %d %s\n", plain.id, plain.name.c_str (), plain.next == nullptr ? 1 : 0,
           box.id, box.w, box.h, box.name.c_str ());

   /* prostory jmen */
   Geo::Kind k = Geo::Line;
   printf ("namespace %d %d %d\n", (int) k, Geo::area (2, 3), Geo::Point + Geo::Scale);

   /* Sequence a Dictionary struktur */
   Sequence <Var> vars;
   for (int i = 0; i < 5; i ++)
   {
      Var v;
      v.loc.off = 8 * i;
      v.loc.base = -i;
      v.loc.in_this = i % 2 == 0;
      v.name = "v";
      v.kind = i;
      vars.add (v);
   }
   Var first;
   first.loc.off = 1000;
   first.loc.base = 0;
   first.loc.in_this = false;
   first.name = "first";
   first.kind = 99;
   vars.insertFirst (first);
   vars [2].loc.off = 222;
   vars.change (3, first);
   vars [3].kind = 33;
   Var last = vars.last ();
   vars.pop ();
   long sum = 0;
   for (Var & r : vars) sum += r.loc.off;
   int kinds = 0;
   for (Var c : vars) kinds += c.kind;
   Var g = vars.get (1);
   printf ("seq %d %ld %d %ld %s %d %ld\n", vars.size (), sum, kinds, last.loc.off, g.name, first.kind, vars.get (3).loc.off);
   Dictionary <int, Var> byk;
   byk [5] = g;
   byk [5].kind = 55;
   byk.store (6, first);
   Var miss = byk.get (8);
   printf ("dict %d %d %d %ld %d\n", byk [5].kind, byk.get (6).kind, miss.kind, miss.loc.off, byk.size ());

   /* string + pole znaku */
   char buf [16];
   strcpy (buf, "abc");
   string s = string ("x") + buf;
   s += buf;
   printf ("char array %s %d\n", s.c_str (), s == "xabcabc" ? 1 : 0);

   /* extern "C", skryti metody, polozka se stejnym jmenem jako v bazi, typedef ve tride */
   box.next = &box;
   Shape * sp = &box;
   sp->next = &circle;            // Shape::next (box.next je Box::next)
   printf ("misc %d %d %d %d %d\n", helper_c (4), box.describe (5, true), sp->describe (5),
           box.next->w, sp->next->size ());
   printf ("typedef %d %d\n", box.base_size (), circle.base_size ());
   return 0;
}
