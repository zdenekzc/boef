// forms the sources of utils use with the real std::string (cmm/test-libstdcxx.sh, part 4):
// a character and a text added to a string from both sides, c ? "text" : "other" as a string,
// assert of glibc, NULL, string::npos in a global constant, an array member written as buf (),
// a string passed through a pointer to a function; std::deque <string> (the layout: 80 bytes,
// __ptr_rebind is an alias template)
// cmm-support: template class std::deque <std::string>; void cm_support_1 () { std::deque <std::string> d; }

#include <string>
#include <deque>
#include <cassert>
#include <stdio.h>
using namespace std;

const string::size_type none = string::npos;

struct Block
{
   int len;
   char buf [16];
   Block * next;
   Block () : len (0), buf (), next (NULL) { }
};

void show (int level, string msg, string file) { printf ("%d %s %s\n", level, msg.c_str (), file.c_str ()); }
void (* hook) (int, string, string) = NULL;

string quote (const string value, char q) { return q + value + q; }
string dir (string s) { return s + '/'; }

int main ()
{
   bool inv = true;
   string a = quote ("abc", '"');
   string b = dir ("usr") + "lib";
   string c = inv ? "ifndef" : "ifdef";
   assert (a.length () == 5);
   printf ("%s %s %s %d\n", a.c_str (), b.c_str (), c.c_str (), (int) (a.find ("zz") == none));
   Block blk;
   printf ("%d %d %d %d\n", blk.len, blk.buf [0], blk.buf [15], (int) (blk.next == NULL));
   hook = show;
   if (hook != NULL) hook (3, a, b);
   deque <string> d;
   d.push_back (a);
   d.push_back (b);
   d.push_back (c);
   printf ("%d %s %s\n", (int) d.size (), d [1].c_str (), d.back ().c_str ());
   return 0;
}
