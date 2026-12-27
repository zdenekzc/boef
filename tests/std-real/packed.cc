// __attribute__ ((packed)) and ((aligned (N))) of a class of the compiled source, read by cmm
// itself with --lib-headers (they were left out by the preprocessor: struct { char c; int i;
// short s; } __attribute__ ((packed)) was 12 bytes, 7 in g++) - docs/options-and-classes-plan.md B2
#include <cstdio>
#include <cstddef>
#include <string>
using namespace std;

struct P1 { char c; int i; short s; } __attribute__ ((packed));
struct P2 { char c; long l; } __attribute__ ((packed));
struct A16 { char c; } __attribute__ ((aligned (16)));
struct HoldP { char t; P1 p; char u; };
struct HoldA { char t; A16 a; char u; };
struct DerP : P1 { char d; };
struct Both { char c; int i; } __attribute__ ((packed, aligned (8)));
struct Named { string name; P1 p; char z; };
union U1 { char c; double d; int a [3]; };
struct HoldU { char t; U1 u; char v; };

A16 gx;
char between;
A16 gy;
P1 global = { 'g', 0x01020304, 0x0506 };

int sum (const P1 & p) { return p.c + p.i + p.s; }

int main ()
{
   printf ("P1 %d %d %d\n", (int) sizeof (P1), (int) offsetof (P1, i), (int) offsetof (P1, s));
   printf ("P2 %d %d\n", (int) sizeof (P2), (int) offsetof (P2, l));
   printf ("A16 %d %d\n", (int) sizeof (A16), (int) alignof (A16));
   printf ("HoldP %d %d %d\n", (int) sizeof (HoldP), (int) offsetof (HoldP, p), (int) offsetof (HoldP, u));
   printf ("HoldA %d %d %d\n", (int) sizeof (HoldA), (int) offsetof (HoldA, a), (int) offsetof (HoldA, u));
   printf ("DerP %d\n", (int) sizeof (DerP));
   printf ("Both %d %d\n", (int) sizeof (Both), (int) offsetof (Both, i));
   printf ("U1 %d HoldU %d %d %d\n", (int) sizeof (U1), (int) sizeof (HoldU), (int) offsetof (HoldU, u), (int) offsetof (HoldU, v));

   P1 a = { 'a', 100000, 7 };
   P1 b = a;
   b.i = b.i + 1;
   b.s = (short) (b.s * 2);
   printf ("%c %d %d, %c %d %d, %d %d\n", a.c, a.i, a.s, b.c, b.i, b.s, sum (a), sum (b));
   printf ("%c %x %x\n", global.c, global.i, global.s);
   unsigned char * bytes = (unsigned char *) & global;
   printf ("%02x %02x %02x %02x %02x %02x %02x\n", bytes [0], bytes [1], bytes [2], bytes [3], bytes [4], bytes [5], bytes [6]);

   HoldP h;
   h.t = 't'; h.p = a; h.u = 'u';
   printf ("%c %d %c\n", h.t, h.p.i, h.u);

   // (a global variable: a local one with an alignment over 8 bytes is an error of cmm)
   printf ("%d %d\n", (int) ((size_t) & gx % 16), (int) ((size_t) & gy % 16));

   Named n;
   n.name = "packed"; n.p = b; n.z = 'z';
   Named m = n;
   printf ("%s %d %c %d\n", m.name.c_str (), m.p.i, m.z, (int) ((char *) & m.z - (char *) & m.p));
   return 0;
}
