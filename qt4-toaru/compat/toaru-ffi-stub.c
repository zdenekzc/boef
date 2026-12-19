/* toaru-ffi-stub.c - qview on ToaruOS: the interpreter of the compiler (cmm --basic, the menu
 * Run) calls functions of libraries through libffi, and reads the output of a program through
 * open_memstream; ToaruOS has neither. The interpreter reports that a call cannot be prepared;
 * the compiler itself (the menu Project) does not need them. */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

char ffi_type_void [32], ffi_type_pointer [32], ffi_type_double [32], ffi_type_float [32];
char ffi_type_sint8 [32], ffi_type_uint8 [32], ffi_type_sint16 [32], ffi_type_uint16 [32];
char ffi_type_sint32 [32], ffi_type_uint32 [32], ffi_type_sint64 [32], ffi_type_uint64 [32];
int ffi_prep_cif (void) { return 1; }          /* FFI_BAD_TYPEDEF: not prepared */
int ffi_prep_cif_var (void) { return 1; }
int ffi_prep_closure_loc (void) { return 1; }
void * ffi_closure_alloc (void) { return NULL; }
void ffi_call (void) { fprintf (stderr, "cmm: no libffi in ToaruOS\n"); abort (); }

FILE * open_memstream (char * * ptr, size_t * size)
{
	(void) ptr; (void) size;
	errno = ENOSYS;
	return NULL;
}
