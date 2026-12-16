// levels.cc - classes of the source over a class of a header (levels.h): one and two levels
// (class Printer : public ToLowered, class ToLowered : public ToCpp - as in cmm/dump.cc)
#include "levels.h"

void Out::style_new_line () { printf ("|\n"); col = 0; }
void Out::send (const char * s) { printf ("%s ", s); col ++; }
void Product::send_stat (int n) { send ("stat"); }
void ToCpp::send_stat (int n) { send ("cpp"); style_new_line (); }

class ToLowered : public ToCpp
{
public:
   int marks;
   ToLowered () : marks (1) { }
   ~ToLowered () { printf ("~ToLowered %d\n", marks); }
   void send_stat (int n) override
   {
      send ("lowered");
      if (n > 0) ToCpp::send_stat (n - 1);
      style_new_line ();
   }
   void mark () { marks ++; send ("mark"); }
   // a call of a virtual method the class itself overrides: by the table (the method of Printer)
   void again (ToLowered * other) { send ("again"); send_stat (0); other->send_stat (0); this->send_stat (0); }
};

class Printer : public ToLowered
{
public:
   int depth;
   Printer () : depth (2) { }
   ~Printer () { printf ("~Printer %d\n", depth); }
   void send_stat (int n) override
   {
      send ("printer");
      for (int i = 0; i < depth; i ++) send (".");
      mark ();
      style_new_line ();
      if (n > 0) ToLowered::send_stat (n - 1);
   }
};

class Quiet : public Printer        // the third level, no constructor of its own
{
public:
   void send_stat (int n) override { send ("quiet"); Printer::send_stat (n); }
};

// no constructors written: members with a constructor and with a value (TplPrinter of dump.cc)
class Plain : public ToCpp
{
public:
   Name title;
   void send_stat (int n) override { send ("plain"); send (title.text); if (n > 0) ToCpp::send_stat (n); }
};

class Deep : public Plain
{
public:
   Name alias;
   bool pattern = false;
   int count = 3;
   void send_stat (int n) override
   {
      send (pattern ? "pattern" : "deep");
      send (alias.text);
      printf ("%d ", count);
      Plain::send_stat (n);
   }
};

void plain ()
{
   Deep d;
   d.pattern = true;
   Product * p = & d;
   p->send_stat (1);
   Plain q;
   p = & q;
   p->send_stat (0);
   printf ("\n");
}

int main ()
{
   plain ();
   ToLowered t;
   Product * p = & t;
   p->send_stat (1);
   Printer q;
   p = & q;
   p->send_stat (2);
   q.again (& t);
   t.again (& q);
   ToLowered * tq = & q;
   tq->send_stat (0);
   tq->again (tq);
   printf ("%d %d %d\n", q.col, q.marks, q.depth);
   Product * h = new Printer;
   h->send_stat (0);
   delete h;
   Out * o = new Quiet;
   Product * hq = (Product *) o;
   hq->send_stat (1);
   delete o;
   return 0;
}
