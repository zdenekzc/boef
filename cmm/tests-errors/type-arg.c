// error: Incompatible argument 2 of f: parameter s: string <- int
#include <string>
using namespace std;
int f (int a, string s) { return a; }
int main () { return f (1, 2); }
