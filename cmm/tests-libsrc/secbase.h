struct A { long a; virtual ~A (); virtual long fa (); };
struct I { long i; virtual ~I (); virtual long get (); };
struct D : public A, public I { long d; D (); long get (); };
