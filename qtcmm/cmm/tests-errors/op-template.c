// error: No operator + for class Pt_int
template <class T> class Pt { public: T x; Pt (T a) : x (a) { } };
template <class T> Pt <T> operator+ (const Pt <T> & a, const Pt <T> & b) { return Pt <T> (a.x + b.x); }
int main () { Pt <int> a (2); Pt <int> c = a + a; return c.x; }
