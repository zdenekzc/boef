// error: No partial specialization of Box matches this member definition
/* metoda castecne specializace mimo tridu bez odpovidajici specializace (g++: invalid use of incomplete type) */
template <class T> class Box { public: int kind (); };
template <class T> class Box <T *> { public: int kind (); };
template <class T> int Box <T>::kind () { return 1; }
template <class T> int Box <T * *>::kind () { return 2; }
int main () { Box <int *> b; return b.kind (); }
