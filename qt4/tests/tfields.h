struct D1 { struct Data { int ref; int alloc, begin, end; unsigned int sharable : 1; void * array [1]; }; Data * d; void * * append (); void * * at (int i); int index (void * * xi); void move (int n); };
struct D2 { int a; enum { A0, A1, A2, NActs }; void * acts [NActs]; int tail; int last (); long size (); };
struct U1
{
    int kind;
    union { long i; void * ptr; struct { unsigned short a, r, g, b; } argb; } data;
    struct { int window; int state; } simple;
    struct Shared { int ref; } * shared;
    int tail;
    long get () const;
    void set (long v);
};
// (a macro whose arguments have the names of its other parameters: each is replaced once)
#define TF_PICK(a, b, c) ((a) * 100 + (b) * 10 + (c))
#define TF_MAX_3(a, b, c) ( ( a > b && a > c) ? a : (b > c ? b : c) )
int tf_pick (int r, int g, int b, int a, int c);
