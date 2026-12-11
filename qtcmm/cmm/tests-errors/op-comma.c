// error: operator, cannot be overloaded in C--
class B { public: int v; B & operator, (B & o) { return o; } };
int main () { return 0; }
