// virt.cc - an object returned by a virtual method and returned on (return t->type_name ();): made
// in the place of the caller, not moved as bytes (a short std::string points into itself)
#include "virt.h"
string Node::type_name () { return "Node"; }
string Leaf::type_name () { return "Leaf"; }
string name_of (Node * n) { if (n == nullptr) return ""; return n->type_name (); }
string long_of (Node * n) { return n->long_name (); }
string twice (Node * n) { return name_of (n) + "+" + n->type_name (); }
int main ()
{
   Node a; Leaf b;
   Node * p = & b;
   string s1 = name_of (& a), s2 = name_of (p), s3 = long_of (p), s4 = twice (p), s5 = name_of (nullptr);
   string all;
   for (int i = 0; i < 3; i ++) all += name_of (p);
   string d1 = p->type_name (), d2 = a.type_name ();
   string d3; d3 = p->type_name (); d3 += p->type_name ();
   int len = (int) name_of (p).size () + (int) p->type_name ().size ();
   printf ("[%s] [%s] [%s] %d\n", d1.c_str (), d2.c_str (), d3.c_str (), len);
   printf ("[%s] [%s] [%s] [%s] [%s] [%s]\n", s1.c_str (), s2.c_str (), s3.c_str (), s4.c_str (), s5.c_str (), all.c_str ());
   return 0;
}
