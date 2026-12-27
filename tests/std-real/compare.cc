// comparisons of std::string with a text, the object on either side (cmm/test-libstdcxx.sh,
// part 4): "text" == s is s == "text", "abb" < s is s > "abb" - the operators of libstdc++ are
// templates cmm does not read, the comparison is the method compare
#include <string>
#include <stdio.h>
using namespace std;
int main ()
{
   string s = "abc";
   string t = "abd";
   const char * p = "abc";
   printf ("%d %d %d %d\n", (int) ("abc" == s), (int) ("abd" == s), (int) ("abc" != s), (int) (p == s));
   printf ("%d %d %d %d\n", (int) (s == "abc"), (int) (s != "abc"), (int) (s == t), (int) (s != t));
   printf ("%d %d %d %d\n", (int) (s < t), (int) (t < s), (int) ("abb" < s), (int) (s <= "abc"));
   printf ("%d %d %d %d\n", (int) (s > "ab"), (int) ("b" > s), (int) (s >= t), (int) ("abc" >= s));
   string u = "x" + s;
   string v = 'y' + s + 'z';
   printf ("%s %s\n", u.c_str (), v.c_str ());
   return 0;
}
