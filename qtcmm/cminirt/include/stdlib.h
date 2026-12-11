/* stdlib.h - C-- */
#ifndef CMM_STDLIB_H
#define CMM_STDLIB_H
#include <stddef.h>
void * malloc (size_t size);
void * calloc (size_t n, size_t size);
void * realloc (void * p, size_t size);
void free (void * p);
void exit (int code);
void abort ();
int atoi (const char * s);
long atol (const char * s);
double atof (const char * s);
long strtol (const char * s, char * * end, int base);
long long strtoll (const char * s, char * * end, int base);
unsigned long long strtoull (const char * s, char * * end, int base);
double strtod (const char * s, char * * end);
int rand ();
void srand (unsigned int seed);
int abs (int x);
long labs (long x);
char * getenv (const char * name);
char * realpath (const char * path, char * resolved);   /* cmm --ti: absolutni jmena hlavicek */
void qsort (void * base, size_t n, size_t size, int (* cmp) (const void *, const void *));
#endif
