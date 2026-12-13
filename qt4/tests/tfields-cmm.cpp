#include "tfields.h"
#include <string.h>
void * * D1::append () { return d->array + d->end++; }
void * * D1::at (int i) { return d->array + d->begin + i; }
int D1::index (void * * xi) { int i = xi - (d->array + d->begin); return i; }
void D1::move (int n) { ::memcpy (d->array + n, d->array + d->begin, n * sizeof (void *)); }
int D2::last () { return tail; }
long D2::size () { return sizeof (D2); }
long U1::get () const { return data.i + simple.state * 10 + tail * 100 + (shared ? shared->ref : 0) * 1000; }
void U1::set (long v) { data.argb.a = (unsigned short) v; data.argb.g = 2; simple.window = 5; simple.state = 7; tail = 9; kind = 1; }
long off (U1 * p) { return ((char *) & p->tail - (char *) p) * 100 + sizeof (U1); }
int tf_pick (int r, int g, int b, int a, int c) { return TF_PICK (r, g, b) + 1000 * TF_PICK (b, a, c) + 1000000 * TF_MAX_3 (r, g, b); }
