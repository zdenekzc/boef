/* glibc-shim.c - cmm in ToaruOS: the compiler is compiled by g++ of the host (with the headers
 * of glibc and libstdc++) and linked statically with libstdc++.a and the libc.a of ToaruOS.
 * This file gives the code of the host what it asks from glibc and the libc of ToaruOS does
 * not have, or has with another layout (build-cmm.sh renames those to gl_...: glibc-rename.txt).
 * It is compiled for ToaruOS (cmm, the headers of ToaruOS).
 *
 * One thread, the locale "C", characters of one byte; no dlopen, no libffi, no iconv.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <poll.h>
#include <sys/stat.h>
#include <sys/sysfunc.h>

#include "gl-ctype.h"      /* gl_ctype_b, gl_ctype_tolower, gl_ctype_toupper (gen-ctype.c) */

typedef int gl_wchar;      /* wchar_t of glibc: 32 bits */

/* ---------------------------------------------------------------- start: the thread pointer */

/* The code of libstdc++ keeps its data of exceptions in variables of the thread (%fs:offset
 * below the thread pointer, the segment PT_TLS of the program). The libc of ToaruOS gives the
 * thread a page without them: a block with the image of PT_TLS and the pointer to itself. */
extern char __ehdr_start [];

static void gl_init_tls (void)
{
	unsigned char * eh = (unsigned char *) __ehdr_start;
	uint64_t phoff = * (uint64_t *) (eh + 32);
	int phentsize = * (uint16_t *) (eh + 54);
	int phnum = * (uint16_t *) (eh + 56);
	uint64_t vaddr = 0, filesz = 0, memsz = 0, align = 16;
	for (int i = 0; i < phnum; i ++) {
		unsigned char * ph = eh + phoff + (uint64_t) i * phentsize;
		if (* (uint32_t *) ph == 7) {   /* PT_TLS */
			vaddr = * (uint64_t *) (ph + 16);
			filesz = * (uint64_t *) (ph + 32);
			memsz = * (uint64_t *) (ph + 40);
			align = * (uint64_t *) (ph + 48);
		}
	}
	if (align < 16) align = 16;
	uint64_t size = (memsz + align - 1) / align * align;
	char * block = valloc (size + 4096);
	memset (block, 0, size + 4096);
#ifdef __aarch64__
	/* aarch64 (variant I): the thread pointer (TPIDR_EL0) points to a block of 16 bytes, the
	 * variables follow it (at tp + 16 rounded up to their alignment) */
	char * tp = block;
	uint64_t start = (16 + align - 1) / align * align;
	if (filesz > 0) memcpy (tp + start, (char *) vaddr, filesz);
#else
	char * tp = block + size;            /* the thread pointer: the variables end here */
	if (filesz > 0) memcpy (tp - size, (char *) vaddr, filesz);
	* (char * *) tp = tp;
#endif
	char * args [1];
	args [0] = tp;
	sysfunc (TOARU_SYS_FUNC_SETGSBASE, args);
}

__attribute__((constructor))
static void gl_init (void)
{
	gl_init_tls ();
}

/* ---------------------------------------------------------------- small things of glibc */

char __libc_single_threaded = 1;

/* aarch64: libgcc asks whether the processor has the atomic instructions of LSE (AT_HWCAP) -
   no: the loops of exclusive loads and stores */
unsigned long __getauxval (unsigned long type) { (void) type; return 0; }
void * __dso_handle = 0;

int * __errno_location (void)
{
	return & errno;
}

void __assert_fail (const char * expr, const char * file, unsigned int line, const char * func)
{
	fprintf (stderr, "%s:%u: %s: Assertion `%s' failed.\n", file, line, func ? func : "?", expr);
	abort ();
}

int mallopt (int param, int value)
{
	(void) param; (void) value;
	return 1;
}

long __attribute__((weak)) syscall (long number)
{
	(void) number;
	errno = ENOSYS;
	return -1;
}

int getentropy (void * buffer, size_t length)
{
	static unsigned long state = 88172645463325252UL;
	unsigned char * p = buffer;
	state ^= (unsigned long) time (NULL);
	for (size_t i = 0; i < length; i ++) {
		state ^= state << 13; state ^= state >> 7; state ^= state << 17;
		p [i] = (unsigned char) state;
	}
	return 0;
}

unsigned int arc4random (void)
{
	unsigned int v;
	getentropy (& v, sizeof (v));
	return v;
}

char * strerror_r (int code, char * buffer, size_t size)   /* the one of GNU: the text */
{
	(void) buffer; (void) size;
	return strerror (code);
}

FILE * __attribute__((weak)) open_memstream (char * * ptr, size_t * size)   /* (weak: toaru-ffi-stub.c of qview) */
{
	(void) ptr; (void) size;
	errno = ENOSYS;
	return NULL;
}

/* ---------------------------------------------------------------- files: layouts of glibc */

int gl_open (const char * path, int flags, int mode)
{
	int f = flags & 3;                    /* O_RDONLY, O_WRONLY, O_RDWR */
	if (flags & 0x40) f |= O_CREAT;
	if (flags & 0x80) f |= O_EXCL;
	if (flags & 0x200) f |= O_TRUNC;
	if (flags & 0x400) f |= O_APPEND;
	return open (path, f, mode);
}

int gl_fstat (int fd, unsigned char * out)   /* struct stat of glibc, x86-64: 144 bytes */
{
	struct stat st;
	int r = fstat (fd, & st);
	if (r != 0) return r;
#ifdef __aarch64__
	/* the generic struct stat of glibc (aarch64): 128 bytes */
	memset (out, 0, 128);
	* (uint64_t *) (out + 0) = (uint64_t) st.st_dev;
	* (uint64_t *) (out + 8) = (uint64_t) st.st_ino;
	* (uint32_t *) (out + 16) = (uint32_t) st.st_mode;
	* (uint32_t *) (out + 20) = (uint32_t) st.st_nlink;
	* (uint32_t *) (out + 24) = (uint32_t) st.st_uid;
	* (uint32_t *) (out + 28) = (uint32_t) st.st_gid;
	* (uint64_t *) (out + 32) = (uint64_t) st.st_rdev;
	* (int64_t *) (out + 48) = (int64_t) st.st_size;
	* (int32_t *) (out + 56) = 4096;
	* (int64_t *) (out + 64) = ((int64_t) st.st_size + 511) / 512;
	* (int64_t *) (out + 72) = (int64_t) st.st_atim.tv_sec;
	* (int64_t *) (out + 88) = (int64_t) st.st_mtim.tv_sec;
	* (int64_t *) (out + 104) = (int64_t) st.st_ctim.tv_sec;
	return 0;
#endif
	memset (out, 0, 144);
	* (uint64_t *) (out + 0) = (uint64_t) st.st_dev;
	* (uint64_t *) (out + 8) = (uint64_t) st.st_ino;
	* (uint64_t *) (out + 16) = (uint64_t) st.st_nlink;
	* (uint32_t *) (out + 24) = (uint32_t) st.st_mode;
	* (uint32_t *) (out + 28) = (uint32_t) st.st_uid;
	* (uint32_t *) (out + 32) = (uint32_t) st.st_gid;
	* (uint64_t *) (out + 40) = (uint64_t) st.st_rdev;
	* (int64_t *) (out + 48) = (int64_t) st.st_size;
	* (int64_t *) (out + 56) = 4096;
	* (int64_t *) (out + 64) = ((int64_t) st.st_size + 511) / 512;
	* (int64_t *) (out + 72) = (int64_t) st.st_atim.tv_sec;
	* (int64_t *) (out + 88) = (int64_t) st.st_mtim.tv_sec;
	* (int64_t *) (out + 104) = (int64_t) st.st_ctim.tv_sec;
	return 0;
}

int gl_ioctl (int fd, unsigned long request, void * arg)
{
	(void) fd; (void) request; (void) arg;   /* (the numbers of the requests differ) */
	errno = EINVAL;
	return -1;
}

int gl_poll (struct pollfd * fds, unsigned long count, int timeout)
{
	return poll (fds, (nfds_t) count, timeout);
}

struct gl_iovec { void * base; size_t length; };

long writev (int fd, const struct gl_iovec * v, int count)
{
	long total = 0;
	for (int i = 0; i < count; i ++) {
		if (v [i].length == 0) continue;
		long n = write (fd, v [i].base, v [i].length);
		if (n < 0) return total > 0 ? total : n;
		total += n;
		if ((size_t) n < v [i].length) break;
	}
	return total;
}

int gl_fork (void)
{
	return fork ();
}

/* ---------------------------------------------------------------- threads: there is one */
/* (weak: the port of Qt, ../../qt4-toaru/compat/toaru-compat.c, has its own of some of them) */

void * gl_call_on_stack (void * (* fn) (void *), void * arg, void * stack_top);   /* glibc-rt.asm */

int gl_pthread_attr_init (void * attr) { (void) attr; return 0; }
int gl_pthread_attr_destroy (void * attr) { (void) attr; return 0; }
int __attribute__((weak)) pthread_attr_setstacksize (void * attr, size_t size) { (void) attr; (void) size; return 0; }
int gl_pthread_mutex_lock (void * m) { (void) m; return 0; }
int gl_pthread_mutex_unlock (void * m) { (void) m; return 0; }
int __attribute__((weak)) pthread_cond_wait (void * c, void * m) { (void) c; (void) m; return 0; }
int __attribute__((weak)) pthread_cond_broadcast (void * c) { (void) c; return 0; }

int __attribute__((weak)) pthread_once (int * once, void (* fn) (void))
{
	if (* once == 0) { * once = 1; fn (); }
	return 0;
}

/* (the compiler runs its work in a thread with a large stack - cm_host_big_stack: here the
 *  function is called at once, on a stack from the heap; the stack of a program of ToaruOS
 *  has 512 KiB) */
#define GL_STACK_SIZE (48UL * 1024 * 1024)

int gl_pthread_create (unsigned long * thread, void * attr, void * (* fn) (void *), void * arg)
{
	(void) attr;
	char * stack = malloc (GL_STACK_SIZE);
	if (stack == NULL) return EAGAIN;
	gl_call_on_stack (fn, arg, stack + GL_STACK_SIZE - 64);
	free (stack);
	if (thread) * thread = 1;
	return 0;
}

int gl_pthread_join (unsigned long thread, void * * result)
{
	(void) thread;
	if (result) * result = NULL;
	return 0;
}

/* ---------------------------------------------------------------- no dlopen, libffi, iconv */

void * gl_dlopen (const char * name, int flags) { (void) name; (void) flags; return NULL; }
void * gl_dlsym (void * handle, const char * name) { (void) handle; (void) name; return NULL; }

/* (the interpreter of cmm - cmm --basic - calls functions of libraries through libffi;
 *  GL_NO_FFI: the program has its own stubs, qview of ../../qt4-toaru/compat/toaru-ffi-stub.c) */
#ifndef GL_NO_FFI
char ffi_type_void [32], ffi_type_pointer [32], ffi_type_double [32], ffi_type_float [32];
char ffi_type_sint8 [32], ffi_type_uint8 [32], ffi_type_sint16 [32], ffi_type_uint16 [32];
char ffi_type_sint32 [32], ffi_type_uint32 [32], ffi_type_sint64 [32], ffi_type_uint64 [32];
int ffi_prep_cif (void) { return 1; }       /* FFI_BAD_TYPEDEF: not prepared */
int ffi_prep_cif_var (void) { return 1; }
int ffi_prep_closure_loc (void) { return 1; }
void * ffi_closure_alloc (void) { return NULL; }
void ffi_call (void) { fprintf (stderr, "cmm: no libffi in ToaruOS\n"); abort (); }
#endif

void * gl_iconv_open (const char * to, const char * from) { (void) to; (void) from; errno = EINVAL; return (void *) -1; }
size_t gl_iconv (void * cd, char * * in, size_t * inleft, char * * out, size_t * outleft)
{
	(void) cd; (void) in; (void) inleft; (void) out; (void) outleft;
	errno = EINVAL;
	return (size_t) -1;
}
int gl_iconv_close (void * cd) { (void) cd; return 0; }

char * gl_gettext (const char * text) { return (char *) text; }
char * gl_dgettext (const char * domain, const char * text) { (void) domain; return (char *) text; }
char * bindtextdomain (const char * domain, const char * dir) { (void) domain; return (char *) dir; }
char * bind_textdomain_codeset (const char * domain, const char * codeset) { (void) domain; return (char *) codeset; }

/* ---------------------------------------------------------------- the locale "C" */

/* struct __locale_struct of glibc: libstdc++ reads the three tables from the object */
struct gl_locale {
	void * locales [13];
	const unsigned short * ctype_b;
	const int * ctype_tolower;
	const int * ctype_toupper;
	const char * names [13];
};

static struct gl_locale gl_c_locale;
static const unsigned short * gl_b_ptr;
static const int * gl_tolower_ptr;
static const int * gl_toupper_ptr;

static struct gl_locale * gl_the_locale (void)
{
	if (gl_c_locale.ctype_b == NULL) {
		gl_c_locale.ctype_b = gl_ctype_b + 128;
		gl_c_locale.ctype_tolower = gl_ctype_tolower + 128;
		gl_c_locale.ctype_toupper = gl_ctype_toupper + 128;
		for (int i = 0; i < 13; i ++) gl_c_locale.names [i] = "C";
		gl_b_ptr = gl_ctype_b + 128;
		gl_tolower_ptr = gl_ctype_tolower + 128;
		gl_toupper_ptr = gl_ctype_toupper + 128;
	}
	return & gl_c_locale;
}

const unsigned short * * __ctype_b_loc (void) { gl_the_locale (); return & gl_b_ptr; }
const int * * __ctype_tolower_loc (void) { gl_the_locale (); return & gl_tolower_ptr; }
const int * * __ctype_toupper_loc (void) { gl_the_locale (); return & gl_toupper_ptr; }
size_t __ctype_get_mb_cur_max (void) { return 1; }

void * __newlocale (int mask, const char * name, void * base) { (void) mask; (void) name; (void) base; return gl_the_locale (); }
void * __duplocale (void * loc) { (void) loc; return gl_the_locale (); }
void __freelocale (void * loc) { (void) loc; }
void * __uselocale (void * loc) { (void) loc; return gl_the_locale (); }
char * gl_setlocale (int category, const char * name) { (void) category; (void) name; return "C"; }

char * __nl_langinfo_l (int item, void * loc)
{
	(void) loc;
	if (item == 14) return "ANSI_X3.4-1968";   /* CODESET */
	if (item == 0x10000) return ".";           /* RADIXCHAR */
	return "";
}

double __strtod_l (const char * s, char * * end, void * loc) { (void) loc; return strtod (s, end); }
float __strtof_l (const char * s, char * * end, void * loc) { (void) loc; return (float) strtod (s, end); }
int __strcoll_l (const char * a, const char * b, void * loc) { (void) loc; return strcmp (a, b); }

size_t __strxfrm_l (char * dst, const char * src, size_t n, void * loc)
{
	(void) loc;
	size_t len = strlen (src);
	if (n > 0) {
		size_t k = len < n - 1 ? len : n - 1;
		memcpy (dst, src, k);
		dst [k] = 0;
	}
	return len;
}

size_t __strftime_l (char * s, size_t max, const char * format, const struct tm * tm, void * loc)
{
	(void) loc;
	return strftime (s, max, format, tm);
}

/* ---------------------------------------------------------------- wide characters: one byte */

gl_wchar * wmemcpy (gl_wchar * d, const gl_wchar * s, size_t n) { memcpy (d, s, n * sizeof (gl_wchar)); return d; }
gl_wchar * wmemmove (gl_wchar * d, const gl_wchar * s, size_t n) { memmove (d, s, n * sizeof (gl_wchar)); return d; }
gl_wchar * wmemset (gl_wchar * d, gl_wchar c, size_t n) { for (size_t i = 0; i < n; i ++) d [i] = c; return d; }

gl_wchar * wmemchr (const gl_wchar * s, gl_wchar c, size_t n)
{
	for (size_t i = 0; i < n; i ++) if (s [i] == c) return (gl_wchar *) (s + i);
	return NULL;
}

int wmemcmp (const gl_wchar * a, const gl_wchar * b, size_t n)
{
	for (size_t i = 0; i < n; i ++) if (a [i] != b [i]) return a [i] < b [i] ? -1 : 1;
	return 0;
}

static size_t gl_wcslen (const gl_wchar * s) { size_t n = 0; while (s [n] != 0) n ++; return n; }

static int gl_wcscmp (const gl_wchar * a, const gl_wchar * b)
{
	while (* a != 0 && * a == * b) { a ++; b ++; }
	return * a == * b ? 0 : * a < * b ? -1 : 1;
}

int __wcscoll_l (const gl_wchar * a, const gl_wchar * b, void * loc) { (void) loc; return gl_wcscmp (a, b); }

size_t __wcsxfrm_l (gl_wchar * dst, const gl_wchar * src, size_t n, void * loc)
{
	(void) loc;
	size_t len = gl_wcslen (src);
	if (n > 0) {
		size_t k = len < n - 1 ? len : n - 1;
		memcpy (dst, src, k * sizeof (gl_wchar));
		dst [k] = 0;
	}
	return len;
}

size_t __wcsftime_l (gl_wchar * s, size_t max, const gl_wchar * format, const void * tm, void * loc)
{
	(void) format; (void) tm; (void) loc;
	if (max > 0) s [0] = 0;
	return 0;
}

int btowc (int c) { return c == -1 || c > 255 ? -1 : c; }
int wctob (int c) { return c >= 0 && c < 256 ? c : -1; }

size_t mbrtowc (gl_wchar * pwc, const char * s, size_t n, void * state)
{
	(void) state;
	if (s == NULL) return 0;
	if (n == 0) return (size_t) -2;
	if (pwc) * pwc = (unsigned char) * s;
	return * s != 0 ? 1 : 0;
}

size_t wcrtomb (char * s, gl_wchar wc, void * state)
{
	(void) state;
	if (s == NULL) return 1;
	if (wc < 0 || wc > 255) { errno = EILSEQ; return (size_t) -1; }
	* s = (char) wc;
	return 1;
}

size_t mbsnrtowcs (gl_wchar * dst, const char * * src, size_t nms, size_t len, void * state)
{
	(void) state;
	const char * s = * src;
	size_t n = 0;
	while (nms > 0 && (dst == NULL || n < len)) {
		if (dst) dst [n] = (unsigned char) * s;
		if (* s == 0) { if (dst) * src = NULL; return n; }
		s ++; n ++; nms --;
	}
	if (dst) * src = s;
	return n;
}

size_t mbsrtowcs (gl_wchar * dst, const char * * src, size_t len, void * state)
{
	return mbsnrtowcs (dst, src, (size_t) -1, len, state);
}

size_t wcsnrtombs (char * dst, const gl_wchar * * src, size_t nwc, size_t len, void * state)
{
	(void) state;
	const gl_wchar * s = * src;
	size_t n = 0;
	while (nwc > 0 && (dst == NULL || n < len)) {
		if (* s < 0 || * s > 255) { errno = EILSEQ; return (size_t) -1; }
		if (dst) dst [n] = (char) * s;
		if (* s == 0) { if (dst) * src = NULL; return n; }
		s ++; n ++; nwc --;
	}
	if (dst) * src = s;
	return n;
}

unsigned int getwc (FILE * f) { int c = getc (f); return c == EOF ? 0xFFFFFFFFu : (unsigned int) c; }
unsigned int putwc (gl_wchar c, FILE * f) { return c < 0 || c > 255 || putc (c, f) == EOF ? 0xFFFFFFFFu : (unsigned int) c; }
unsigned int ungetwc (unsigned int c, FILE * f) { return c > 255 || ungetc ((int) c, f) == EOF ? 0xFFFFFFFFu : c; }

unsigned long __wctype_l (const char * name, void * loc)   /* the mask of the class in gl_ctype_b */
{
	(void) loc;
	static const char * const names [12] = { "upper", "lower", "alpha", "digit", "xdigit", "space",
	                                          "print", "graph", "blank", "cntrl", "punct", "alnum" };
	static const unsigned short masks [12] = { 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000,
	                                           0x4000, 0x8000, 0x1, 0x2, 0x4, 0x8 };
	for (int i = 0; i < 12; i ++)
		if (strcmp (name, names [i]) == 0) return masks [i];
	return 0;
}

int __iswctype_l (unsigned int c, unsigned long desc, void * loc)
{
	(void) loc;
	return c < 256 && (gl_ctype_b [c + 128] & desc) != 0;
}

unsigned int __towupper_l (unsigned int c, void * loc) { (void) loc; return c < 256 ? (unsigned int) gl_ctype_toupper [c + 128] : c; }
unsigned int __towlower_l (unsigned int c, void * loc) { (void) loc; return c < 256 ? (unsigned int) gl_ctype_tolower [c + 128] : c; }

/* ---------------------------------------------------------------- exceptions: the unwinder */

/* _dl_find_object of glibc 2.35: libgcc asks for the table of the frames (.eh_frame_hdr) of
 * the object with the address pc - the program is the only one */
struct gl_find_object {
	unsigned long long flags;
	void * map_start;
	void * map_end;
	void * link_map;
	void * eh_frame;
	unsigned long long reserved [7];
};

extern char __executable_start [];
extern char _end [];
extern char __GNU_EH_FRAME_HDR [];

int _dl_find_object (void * pc, struct gl_find_object * result)
{
	if ((char *) pc < __executable_start || (char *) pc >= _end) return -1;
	result->flags = 0;
	result->map_start = __executable_start;
	result->map_end = _end;
	result->link_map = NULL;
	result->eh_frame = __GNU_EH_FRAME_HDR;
	return 0;
}
