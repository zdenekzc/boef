// the part of tests-abi/varargs.cc compiled by g++
#include <stdarg.h>
extern "C" double cmm_vsum (int n, va_list ap);
extern "C" double gcc_sum (int n, ...) { va_list ap; va_start (ap, n); double r = cmm_vsum (n, ap); va_end (ap); return r; }
