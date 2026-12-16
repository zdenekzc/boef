// table.cc - C in a program with a header: a constant table of structs with texts (KeyTable of
// ../../asm/key.c), a value of an enum for a parameter of its typedef (typedef enum E E;)
#include <stdio.h>
#include "table.h"
const KeyRec KeyTable [3 + 1] =
{
   { 7, "" },
   { 1, "$" },
   { 2, ".186" },
   { 3, "abcdefghij" }
};
void Abort (ErrTyp msg) { printf ("abort %d\n", (int) msg); }
int main ()
{
   ErrTyp e = Bug;
   Abort (ObjFault);
   Abort (e);
   for (int i = 0; i < 4; i ++) printf ("%d [%s] ", KeyTable [i].k, KeyTable [i].n);
   printf ("%d\n", (int) sizeof (KeyTable));
   return 0;
}
