/* unistd.h - C-- (v C <unistd.h>) */
#ifndef CMM_UNISTD_H
#define CMM_UNISTD_H
#include <stddef.h>
enum { _SC_PAGESIZE = 30, _SC_NPROCESSORS_CONF = 83, _SC_NPROCESSORS_ONLN = 84 };   /* jako glibc */
long sysconf (int name);
int unlink (const char * name);
int access (const char * name, int mode);
typedef int  pid_t;
typedef long ssize_t;
pid_t fork ();
pid_t getpid ();
int pipe (int * fd);
int dup2 (int fd, int fd2);
int close (int fd);
ssize_t read (int fd, void * buf, size_t n);
ssize_t write (int fd, const void * buf, size_t n);
int execvp (const char * file, char * * argv);
void _exit (int code);
int chdir (const char * dir);
int rmdir (const char * name);
#endif
