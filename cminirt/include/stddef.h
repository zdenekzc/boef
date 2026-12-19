/* stddef.h - C-- */
#ifndef CMM_STDDEF_H
#define CMM_STDDEF_H
typedef unsigned long size_t;
typedef long ptrdiff_t;
#ifndef offsetof
#define offsetof(T, m) ((unsigned long) & ((T *) 0)->m)
#endif
#endif
