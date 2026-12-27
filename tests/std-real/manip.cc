// manipulators of the streams of the real libstdc++ and stream >> char (cmm/test-libstdcxx.sh,
// part 4): std::hex, dec, fixed, boolalpha, left, right - names of functions given to the member
// operator << (_ZNSolsEPFRSt8ios_baseS0_E; a name was printed as a number); setw, setfill,
// setprecision, setbase - small classes of <iomanip> with operators << of libstdc++.so
// (bits/cmm-streams.h); stream >> c is a function template of the header (the member operator
// for a number stored more than one byte). The functions hex, setw ... themselves are inline
// functions of the headers: the code of g++ (the support file of the test).

#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
using namespace std;

int main ()
{
   cout << hex << 255 << " " << dec << 255 << " " << std::oct << 8 << std::dec << endl;
   cout << setw (6) << 42 << "|" << setfill ('*') << setw (6) << 7 << "|" << endl;
   cout << fixed << setprecision (2) << 3.14159 << " " << boolalpha << true << " " << noboolalpha << true << endl;
   cout << left << setw (6) << "ab" << "|" << right << setw (6) << "cd" << "|" << setfill (' ') << endl;
   cout << setbase (16) << 31 << setbase (10) << " " << showpos << 5 << noshowpos << endl;

   istringstream in ("12 3.5 word x ff");
   int n = 0; double d = 0; string w; char c = ' '; int h = 0;
   in >> n >> d >> w >> c >> hex >> h;
   cout << n << " " << d << " " << w << " " << c << " " << h << endl;

   ostringstream out;
   out << setw (4) << n << hex << h << c;
   cout << "[" << out.str () << "]" << endl;
   return 0;
}
