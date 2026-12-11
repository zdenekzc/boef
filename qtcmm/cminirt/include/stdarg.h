/* stdarg.h - C-- (v C <stdarg.h>; va_list je v C typ prekladace, va_start, va_end makra) */
#ifndef CMM_STDARG_H
#define CMM_STDARG_H
typedef int va_list;
void va_start (va_list ap, ...);
void va_end (va_list ap);
#endif
