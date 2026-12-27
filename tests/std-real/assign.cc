// the assignment of an object of a class of the source with members of classes of C++ and
// members of classes of the source that have their own operator = (cmm/test-libstdcxx.sh,
// part 4): each such member, base and element of an array is assigned by its operator - the
// operator of a class of the source was left out, the member was copied as bytes
#include <string>
#include <stdio.h>
using namespace std;
struct Inner
{
   int id;
   Inner () : id (1) { }
   Inner & operator = (const Inner & o) { id = o.id + 1000; return * this; }
};
struct IBase { Inner bi; int k; };
struct Outer : IBase { string s; Inner in; Inner arr [2]; int n; };
int main ()
{
   Outer a, b;
   a.s = "a text longer than the local buffer of a string"; a.n = 5; a.k = 6;
   b = a;
   a.s = "x";
   printf ("%s %d %d %d %d %d %d\n", b.s.c_str (), b.in.id, b.arr [0].id, b.arr [1].id, b.n, b.bi.id, b.k);
   return 0;
}
