// error: operator|| cannot be overloaded in C--
class B { public: bool v; };
bool operator|| (const B & a, const B & b) { return a.v || b.v; }
int main () { return 0; }
