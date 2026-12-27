/* abi-stdarg.h - va_list over the builtins of cmm (a copy of ../toaru-compile/include/stdarg.h) for tests-abi */
/* stdarg.h for the sources of ToaruOS compiled by cmm (ToaruOS has none: gcc brings its own).
   The builtins are macros of cmm --lib-headers (cmm-front.cc): the va_list is a pointer to the
   va_list of the ABI kept in the frame of the function with ... - the same value that a
   function compiled by gcc or TinyCC gets for a parameter of the type va_list. */
#ifndef TOARU_CMM_STDARG_H
#define TOARU_CMM_STDARG_H
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start (ap, last)
#define va_end(ap) __builtin_va_end (ap)
#define va_arg(ap, type) __builtin_va_arg (ap, type)
#define va_copy(dest, src) __builtin_va_copy (dest, src)
#endif
