// values.h - classes of a header with values of members written in the class
// (cmm/test-libstdcxx.sh, step 6)
struct Node { int v; };

class Plain            // no declared constructor: the implicit one stores the values
{
public:
   Node * p = nullptr;
   int n = -1;
   bool b = true;
   double d = 2.5;
   long k;
};

class Base { public: virtual bool is (Node * e) { return false; } virtual void on (Node * e) { } };

class Derived : public Base
{
public:
   long a [4];
   bool is (Node * e) override;
   Node * get ();
   Node * first = nullptr;
   void on (Node * item) override;
   int count = -1;
   Node * last = 0;
   unsigned char c = 'x';
   Derived ();
   Derived (int x) : count (x) { a [0] = 2; }   // the value of the list, not of the class
};

class More : public Plain
{
public:
   int m = 7;
   More ();
};
