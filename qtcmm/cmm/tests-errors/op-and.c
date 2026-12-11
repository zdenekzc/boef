// error: operator&& cannot be overloaded in C--
class B { public: bool v; bool operator&& (const B & o) const { return v && o.v; } };
int main () { return 0; }
