/* stdio.h - C-- */
#ifndef CMM_STDIO_H
#define CMM_STDIO_H
#include <stddef.h>
#include <stdarg.h>
class FILE;
extern FILE * stdin;
extern FILE * stdout;
extern FILE * stderr;
int printf (const char * fmt, ...);
int fprintf (FILE * f, const char * fmt, ...);
int sprintf (char * buf, const char * fmt, ...);
int sscanf (const char * s, const char * fmt, ...);
int snprintf (char * buf, size_t n, const char * fmt, ...);
int puts (const char * s);
int putchar (int c);
int getchar ();
FILE * fopen (const char * name, const char * mode);
int fclose (FILE * f);
FILE * popen (const char * command, const char * mode);
long getline (char ** lineptr, size_t * n, FILE * stream);   /* POSIX (ssize_t) */
int pclose (FILE * f);
int fgetc (FILE * f);
int getc (FILE * f);
int ungetc (int c, FILE * f);
int fputc (int c, FILE * f);
char * fgets (char * buf, int n, FILE * f);
int fputs (const char * s, FILE * f);
size_t fread (void * adr, size_t size, size_t count, FILE * f);
size_t fwrite (const void * adr, size_t size, size_t count, FILE * f);
int fflush (FILE * f);
int feof (FILE * f);
int ferror (FILE * f);
int fseek (FILE * f, long offset, int whence);
long ftell (FILE * f);
int fileno (FILE * f);
int vsnprintf (char * buf, size_t n, const char * fmt, va_list ap);
int vfprintf (FILE * f, const char * fmt, va_list ap);
int remove (const char * name);
enum { SEEK_SET = 0, SEEK_CUR = 1, SEEK_END = 2 };   /* v C makra (stejne hodnoty) */
enum { EOF = -1 };
#endif
