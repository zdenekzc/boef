// the streams of the real libstdc++ (cmm/test-libstdcxx.sh, part 4; run in ../cmm): classes with
// a virtual base (std::basic_ios: its place in the object is read from the virtual table),
// std::cout (_ZSt4cout), the member operators << for numbers (_ZNSolsEi: the abbreviation So),
// the operators << for texts, characters and strings, std::endl and std::getline (function
// templates of the headers: their instances of libstdc++.so, bits/cmm-streams.h); no code of g++

#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
using namespace std;

int main ()
{
   string name = "world";
   cout << "hello " << name << " " << 42 << ' ' << 2.5 << endl;
   stringstream buffer;
   buffer << "a" << 1 << name;
   string t = buffer.str ();
   cout << t << " " << (int) sizeof (stringstream) << " " << (int) sizeof (ifstream) << endl;
   ofstream out ("../_build/test/libstdcxx/streams.txt");
   out << "line one" << endl << "line two" << endl;
   out.close ();
   ifstream f ("../_build/test/libstdcxx/streams.txt");
   string line;
   int n = 0;
   while (std::getline (f, line)) { n ++; cout << n << ": " << line << endl; }
   ifstream none ("../_build/test/libstdcxx/no-such-file.txt");
   if (! none.is_open ()) cout << "not open" << endl;
   stringstream all;
   ifstream again ("../_build/test/libstdcxx/streams.txt");
   all << again.rdbuf ();
   cout << (int) all.str ().length () << endl;
   return 0;
}
