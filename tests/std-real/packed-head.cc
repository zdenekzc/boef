// class __attribute__ ((packed)) T { ... }: the attribute before the name (Q_PACKED of Qt 4)
// cmm-needs: one-class
#include <stdio.h>
#define PK __attribute__ ((__packed__))
class PK Head { public: unsigned char a; int b; short c; };
struct PK Two { char a; long b; } two;
struct __attribute__ ((aligned (32))) Al { int a; };
class Plain { public: unsigned char a; int b; };
int main () { two.b = 4; printf ("%d %d %d %d %d\n", (int) sizeof (Head), (int) sizeof (Two), (int) sizeof (Al), (int) sizeof (Plain), (int) two.b); return 0; }
