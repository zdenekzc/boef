// error: Ambiguous partial specialization of Pair <int , int>
/* Pair <int, int> odpovida Pair <K, int> i Pair <K, K> (g++: ambiguous template instantiation) */
template <class K, class V> class Pair { public: int kind () { return 1; } };
template <class K> class Pair <K, int> { public: int kind () { return 2; } };
template <class K> class Pair <K, K> { public: int kind () { return 3; } };
int main () { Pair <int, int> p; return p.kind (); }
