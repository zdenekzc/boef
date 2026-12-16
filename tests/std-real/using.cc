// string without a qualifier (using namespace std;) is the real std::string of libstdc++: with
// the real library (cmm.bin -imacros ... --lib-headers) there is no string class of C--
// (cmm/lib/cmm-containers.h) - one string type in the program (cmm/test-libstdcxx.sh, part 4)

#include <string>
#include <stdio.h>
using namespace std;

string twice (const string & s)
{
   string r = s;
   r += s;
   return r;
}

struct Named
{
   string name;
   int value;
};

int main ()
{
   string a = "abc";
   string b = twice (a) + "!";
   printf ("%d %s %d\n", (int) b.length (), b.c_str (), (int) (a == b));
   Named n;
   n.name = b;
   n.value = 7;
   Named m = n;
   m.name += " copy";
   printf ("%s / %s / %d %d\n", n.name.c_str (), m.name.c_str (), (int) sizeof (string), (int) sizeof (Named));
   return 0;
}
