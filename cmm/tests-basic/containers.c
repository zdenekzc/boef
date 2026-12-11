/* containers.c - Sequence a Dictionary s klici a prvky ruznych typu (ukazatel na tridu,
   string, int, vycet): vyber pretizeni cm_hash_key (const void *, long, const string &)
   v cmm-containers.h - drive to odhalil jen samopreklad (2026-12-04). Vzor: containers_ref.cpp. */

#include <stdio.h>
#include <string>
using namespace std;

class Node
{
   public:
      int id;
      Node (int k) : id (k) { }
};

enum Color { red, green, blue };

int main ()
{
   Node * a = new Node (1);
   Node * b = new Node (2);

   Dictionary <Node *, int> by_ptr;
   by_ptr [a] = 10;
   by_ptr [b] = 20;
   printf ("ptr %d %d %d\n", by_ptr [a], by_ptr [b], (int) by_ptr.contains (a));

   Dictionary <string, Node *> by_name;
   by_name ["a"] = a;
   by_name ["b"] = b;
   printf ("name %d %d %d\n", by_name ["a"]->id, by_name ["b"]->id, (int) by_name.contains ("c"));

   Dictionary <int, string> by_int;
   by_int [7] = "seven";
   by_int [8] = "eight";
   printf ("int %s %s\n", by_int [7].c_str (), by_int [8].c_str ());

   Dictionary <Color, int> by_color;
   by_color [green] = 5;
   by_color [blue] = 6;
   printf ("enum %d %d\n", by_color [green], by_color [blue]);

   Sequence <Node *> seq;
   seq.add (a);
   seq.add (b);
   int sum = 0;
   for (Node * n : seq) sum += n->id;
   printf ("seq %d %d\n", seq.size (), sum);

   Sequence <string> words;
   words.add ("x");
   words.add ("yz");
   printf ("words %d %s\n", words.size (), words.get (1).c_str ());

   delete a;
   delete b;
   return 0;
}
