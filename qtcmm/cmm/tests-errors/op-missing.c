// error: No operator * for class V
class V { public: int x; V (int a) : x (a) { } V operator+ (const V & o) const { return V (x + o.x); } };
int main () { V a (1); V b (2); V c = a * b; return c.x; }
