// error: Specialization of Info after its instantiation
/* specializace az po pouziti Info <char> (g++: specialization of 'Info<char>' after instantiation) */
template <class T> class Info { public: int id () { return 1; } };
Info <char> a;
template <> class Info <char> { public: int id () { return 2; } };
int main () { return a.id (); }
