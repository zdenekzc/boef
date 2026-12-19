/* _cheader.h of ToaruOS for cmm (found before the one of base/usr/include). The original
   gives a function another symbol of the linker with an extension of gcc,
      #define __redirect(symbol,truename) __typeof__(symbol) symbol __asm__(#truename)
   (stat is __statns, readdir is readdir64 - the old names are kept for the programs
   compiled before); cmm reads __cm_redirect__ (symbol, truename) (comp.cc raw_token). */
#pragma once

#ifdef __cplusplus
#   define _Begin_C_Header extern "C" {
#   define _End_C_Header }
#   define __restrict
#else
#   define _Begin_C_Header
#   define _End_C_Header
#   define __restrict restrict
#endif

#define __redirect(symbol,truename) __cm_redirect__ (symbol, truename)
