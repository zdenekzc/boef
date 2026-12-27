// cmm-options: -I ../toaru-compile/include
/* c-kuroko.c - the forms of C of the sources of Kuroko, bim and calculator (ToaruOS) that cmm
   reads: compound literals with .name = value (also nested, in a branch of ?:, with the type
   defined inside), sizeof of a string literal, ## with a function-like macro, and/or/xor as
   names, U"..." strings, packed bit fields, parameters of the type of a function or written as
   an array, p->x with a typedef of an array, {0} with a structure as the first member,
   __builtin_floor, va_list given on */
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>

typedef union { uint64_t val; double dbl; } U;
#define AS_D(v) (((U){.val = (v)}).dbl)
#define D_VAL(d) (((U){.dbl = (d)}).val)
typedef struct { const char * start; int len; int line; } Tok;

static Tok mk (const char * s, int n) { return (Tok){ .start = s, .len = n, .line = 7 }; }

#define IS_T(value) ((value) > 0)
#define IS_tuple(o) IS_T(o)
#define CHECK(type, x) (IS_ ## type (x))

#define CM(a, b) M_ ## a,
#define TRIO(name) CM(name, "__" #name "__") CM(R ## name, "__r" #name "__")
typedef enum { CM(INIT, "__init__") TRIO(add) TRIO(or) TRIO(and) M_MAX } Methods;
static struct { const char * s; size_t len; } names [] = {
   [M_INIT] = { "__init__", sizeof ("__init__") - 1 },
   [M_or] = { "__" "or" "__", sizeof ("__" "or" "__") - 1 },
};

#include "c-kuroko.h"   /* ch_t: packed bit fields (char_t of bim.h) */

static int each (void * ctx, int callback (void *, int)) { int s = 0; for (int i = 1; i <= 3; i++) s += callback (ctx, i); return s; }
static int sq (void * c, int x) { return x * x + *(int *) c; }

static long skip (int argc, const long argv []) { argv++; argc--; long s = 0; for (int i = 0; i < argc; i++) s = s * 10 + argv [i]; return s; }

struct KI { long width; };
typedef struct KI kl [1];
static long width_of (kl val) { return val->width < 0 ? -val->width : val->width; }

struct Slice { long * keys; long * values; };
struct SliceAndPower { struct Slice begin; long power; };

static int sum (int n, ...) { va_list ap; va_start (ap, n); int s = 0; for (int i = 0; i < n; i++) s += va_arg (ap, int); va_end (ap); return s; }

int main ()
{
   int n = 2;
   uint64_t x = D_VAL (2.5);
   Tok t = mk ("abc", 3);
   printf ("%.2f %s %d %d\n", AS_D (x) * 2, t.start, t.len, t.line);
   printf ("%llx\n", (unsigned long long) D_VAL ((double) n + AS_D (x)));
   unsigned u = (n > 0 ? AS_D (x) : 0) * 10;
   U w = { .dbl = AS_D (x) * 2 };
   printf ("%u %llx\n", u, (unsigned long long) w.val);
   uint64_t f = ((union Float { double d; uint64_t i; }){ .d = 0.5 }).i;
   printf ("%llx\n", (unsigned long long) f);
   printf ("%d %d %d\n", CHECK (tuple, 5), M_Ror, M_MAX);
   printf ("%s %d %s %d\n", names [M_INIT].s, (int) names [M_INIT].len, names [M_or].s, (int) names [M_or].len);
   uint32_t pairs [] = U"()[]";
   printf ("%d %d\n", (int) sizeof (pairs), (int) pairs [1]);
   ch_t c [2]; c [1].c = 0x1fffff; c [1].w = 3; c [1].f = 0x7f;
   printf ("%d %x %d %x\n", (int) sizeof (ch_t), c [1].c, c [1].w, *(uint32_t *) &c [1]);
   int k = 10;
   printf ("%d\n", each (&k, sq));
   long a [] = { 1, 2, 3, 4 };
   printf ("%ld\n", skip (4, a));
   kl v; v->width = -5;
   printf ("%ld\n", width_of (v));
   struct SliceAndPower stack [4] = {0};
   stack [1].power = 3;
   printf ("%ld %d\n", stack [1].power, stack [3].begin.keys == NULL);
   printf ("%g %g\n", __builtin_floor (3.5), __builtin_floor (-3.5));
   printf ("%d\n", sum (3, 1, 2, 3));
   return 0;
}
