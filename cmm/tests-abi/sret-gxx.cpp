// the part of tests-abi/sret.cc compiled by g++ (test-arm64.sh: aarch64-linux-gnu-g++)
#include "sret.h"
static long live = 0;
S::S () : a (0), b (0), c (0) { live ++; }
S::S (const S & o) : a (o.a), b (o.b), c (o.c) { live ++; }
S::~S () { live --; }
S make (long x, long y) { S s; s.a = x; s.b = y; s.c = x * y; return s; }
S make8 (long p1, long p2, long p3, long p4, long p5, long p6, long p7, long p8) { S s; s.a = p1 + p2 + p3; s.b = p4 + p5 + p6; s.c = p7 * 10 + p8; return s; }
S T::get (long k) const { S s; s.a = base; s.b = k; s.c = base + k; return s; }
long total () { S s = cmm_make (1, 2, 3, 4, 5, 6, 7); return s.a * 1000000 + s.b * 1000 + s.c + live * 100000000; }
S make10 (long p1, long p2, long p3, long p4, long p5, long p6, long p7, long p8, long p9, long p10) { S s; s.a = p1 + p2 + p3; s.b = p4 * p5 + p6; s.c = p7 * 1000 + p8 * 100 + p9 * 10 + p10; return s; }
long total10 () { S s = cmm_make10 (1, 2, 3, 4, 5, 6, 7, 8, 9, 10); return s.a * 1000000 + s.b * 1000 + s.c; }
A::~A () { }
long A::fa () { return a; }
I::~I () { }
S I::get2 (long k) { S s; s.a = -1; s.b = k; s.c = 0; return s; }
long call_get2 (I * p, long k) { S s = p->get2 (k); return s.a * 1000 + s.b * 100 + s.c; }
