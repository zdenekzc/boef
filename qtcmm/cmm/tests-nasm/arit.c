/* arit.c - aritmetika: deleni, modulo, posuny, porovnani, bitove operace,
   prirazeni s operaci, ++ / --, podmineny vyraz, logicke operatory jako hodnoty */
#include <stdio.h>

int g = 100;

int main ()
{
   int a = 17, b = 5, c = -23;
   printf ("div %d %d %d %d\n", a / b, a % b, c / b, c % b);
   printf ("shift %d %d %d %d\n", a << 3, c >> 2, 1 << b, (a + 3) >> (b - 3));
   printf ("cmp %d %d %d %d %d %d\n", a < b, a <= 17, a > c, b >= 6, a == 17, a != 17);
   printf ("bit %d %d %d %d\n", a & 12, a | 12, a ^ 12, ~a);
   printf ("log %d %d %d %d\n", a && b, a && 0, 0 || c, !a);
   printf ("cond %d %d\n", a > b ? a - b : b - a, c > 0 ? 1 : c < -20 ? 2 : 3);
   int x = 7;
   x += 3; x -= 1; x *= 4; x /= 3; x %= 7; x <<= 4; x >>= 1; x |= 1; x &= 13; x ^= 6;
   printf ("assign %d\n", x);
   int i = 5;
   int p = i++;
   int q = ++i;
   int r = i--;
   int s = --i;
   printf ("incdec %d %d %d %d %d\n", p, q, r, s, i);
   g /= 7; g++;
   printf ("global %d\n", g);
   int d = (a * b - c) / (b + 1) % 7 + (a - c) * (b + c) / 3;
   printf ("expr %d\n", d);
   return 0;
}
