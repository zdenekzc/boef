/* containers_ref.cpp - vzor pro tests-basic/containers.c (g++: map a vector misto Dictionary a Sequence) */

#include <stdio.h>
#include <string>
#include <map>
#include <vector>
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

   map <Node *, int> by_ptr;
   by_ptr [a] = 10;
   by_ptr [b] = 20;
   printf ("ptr %d %d %d\n", by_ptr [a], by_ptr [b], (int) (by_ptr.count (a) > 0));

   map <string, Node *> by_name;
   by_name ["a"] = a;
   by_name ["b"] = b;
   printf ("name %d %d %d\n", by_name ["a"]->id, by_name ["b"]->id, (int) (by_name.count ("c") > 0));

   map <int, string> by_int;
   by_int [7] = "seven";
   by_int [8] = "eight";
   printf ("int %s %s\n", by_int [7].c_str (), by_int [8].c_str ());

   map <Color, int> by_color;
   by_color [green] = 5;
   by_color [blue] = 6;
   printf ("enum %d %d\n", by_color [green], by_color [blue]);

   vector <Node *> seq;
   seq.push_back (a);
   seq.push_back (b);
   int sum = 0;
   for (Node * n : seq) sum += n->id;
   printf ("seq %d %d\n", (int) seq.size (), sum);

   vector <string> words;
   words.push_back ("x");
   words.push_back ("yz");
   printf ("words %d %s\n", (int) words.size (), words [1].c_str ());

   delete a;
   delete b;
   return 0;
}
