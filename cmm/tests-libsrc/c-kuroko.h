/* c-kuroko.h - a header of c-kuroko.c: the layout of a class of a header is the one of gcc
   (char_t of bim.h: packed bit fields) */
#include <stdint.h>
typedef struct { uint32_t w:4; uint32_t f:7; uint32_t c:21; } __attribute__((packed)) ch_t;
