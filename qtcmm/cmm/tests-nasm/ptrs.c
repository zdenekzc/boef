/* ptrs.c - ukazatele, reference, pole, retezce, znaky, switch, do, break, continue */
#include <stdio.h>

int table [10];
int matrix [3][4];
int primes [5] = { 2, 3, 5, 7, 11 };
const char * names [3] = { "nula", "jedna", "dva" };
char text [] = "Hello";

void swap (int * a, int * b) { int t = * a; * a = * b; * b = t; }
void inc (int & x, int d) { x += d; }
int sum (int * a, int n) { int s = 0; for (int i = 0; i < n; i++) s += a [i]; return s; }
int length (const char * s) { int n = 0; while (s [n] != 0) n ++; return n; }
void upper (char * s) { for (int i = 0; s [i] != 0; i++) if (s [i] >= 'a' && s [i] <= 'z') s [i] = s [i] - 32; }

const char * kind (int n)
{
   switch (n % 4)
   {
      case 0: return "nula";
      case 1:
      case 2: return "malo";
      default: break;
   }
   return "hodne";
}

int main ()
{
   int x = 1, y = 2;
   swap (&x, &y);
   inc (x, 10);
   int * p = &y;
   * p += 5;
   printf ("swap %d %d %d\n", x, y, * p);
   for (int i = 0; i < 10; i++) table [i] = i * i;
   printf ("sum %d %d\n", sum (table, 10), sum (primes, 5));
   for (int i = 0; i < 3; i++)
      for (int j = 0; j < 4; j++)
         matrix [i][j] = i * 10 + j;
   printf ("matrix %d %d %d\n", matrix [1][2], matrix [2][3], sum (matrix [1], 4));
   int local [6] = { 5, 4, 3, 2, 1, 0 };
   int * q = local + 2;
   printf ("local %d %d %d\n", local [0], q [1], * (q + 2));
   printf ("names %s %s %d\n", names [1], names [2], length (names [1]));
   upper (text);
   printf ("text %s %c %d\n", text, text [1], length ("abcdef"));
   int n = 0, s = 0;
   do { n ++; if (n % 3 == 0) continue; if (n > 10) break; s += n; } while (n < 20);
   printf ("do %d %d\n", n, s);
   for (int i = 0; i < 7; i++) printf ("%s ", kind (i));
   printf ("\n");
   char c = 'A';
   c += 2;
   printf ("char %c %d %c\n", c, c, '\n' + 55);
   return 0;
}
