/* cminirt-host.cc - vyhledani symbolu behove knihovny cminirt (cminirt.c, linkovana
   do cmm.bin) pro basic.cc (libffi) a instr-asm.cc (relokace).
   cmm.bin je linkovan s -rdynamic, takze dlsym vidi jeho symboly.

   Soubor je C i C++: pri samoprekladu (cmm-self.sh) ho gcc preklada jako C (gcc -x c);
   behovou knihovnu ../cminirt/cminirt.c tam cmm-self.sh preklada zvlast. */

#include <dlfcn.h>
#include <time.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>     /* fork, _exit, dup2 (cmm --dcl) */
#include <fcntl.h>
#include <sys/wait.h>
#ifdef __GLIBC__
   #include <malloc.h>   /* mallopt (cm_host_big_stack) */
#endif

#ifndef __cplusplus
/* samopreklad pasm / llvm: FFI_FN je v C makro <ffi.h>, cmm/include/ffi.h
   ho deklaruje jako funkci (basic.cc) */
void * FFI_FN (void * f)
{
   return f;
}
#endif

#ifdef __cplusplus
extern "C"
#endif
void * cm_host_symbol (const char * name)
{
   return dlsym (RTLD_DEFAULT, name);
}

/* monotonni cas v sekundach (CMM_TIME, cmm-passes.cc cmm_time - hlavicky C-- nemaji clock_gettime) */
#ifdef __cplusplus
extern "C"
#endif
double cm_host_now (void)
{
   struct timespec ts;
   clock_gettime (CLOCK_MONOTONIC, & ts);
   return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* beh prekladace ve vlakne s velkym zasobnikem: generatory a parser jsou rekurzivni nad
   stromem (generator C bez -O asi 12 KB na uroven vyrazu - s 8 MB jen hloubka ~700) */
struct cm_host_run
{
   int (* func) (int, char * *);
   int argc;
   char * * argv;
   int result;
};

static void * cm_host_thread (void * p)
{
   struct cm_host_run * r = (struct cm_host_run *) p;
   r->result = r->func (r->argc, r->argv);
   return 0;
}

#ifdef __cplusplus
extern "C"
#endif
int cm_host_big_stack (int (* func) (int, char * *), int argc, char * * argv, long size)
{
   struct cm_host_run r;
   r.func = func;
   r.argc = argc;
   r.argv = argv;
   r.result = 1;
#ifdef __GLIBC__
   /* vlakno jinak dostane vlastni arenu, ktera roste po malych krocich (mprotect, sysmalloc -
      asi 20 % casu prekladu velkeho zdroje); s jednou arenou roste hlavni halda (2026-12-09) */
   mallopt (M_ARENA_MAX, 1);
#endif
   pthread_attr_t attr;
   pthread_t t;
   if (pthread_attr_init (& attr) != 0 || pthread_attr_setstacksize (& attr, (size_t) size) != 0 ||
       pthread_create (& t, & attr, cm_host_thread, & r) != 0)
      return func (argc, argv);   /* bez vlakna: puvodni zasobnik */
   pthread_join (t, 0);
   pthread_attr_destroy (& attr);
   return r.result;
}

/* cmm --dcl (cmm-app.cc): one process reads the headers of an application, a copy of it is made
   for every source (fork: the copy has the declarations, nothing is read again). The compiler
   runs in a thread (cm_host_big_stack): a copy has only that thread and ends by cm_host_exit. */

/* a copy of the process: 0 in the copy, its number in the original, -1 = no copy */
#ifdef __cplusplus
extern "C"
#endif
int cm_host_fork (void)
{
   fflush (stdout);
   fflush (stderr);
   return (int) fork ();
}

/* waits for the copy: its exit code, 255 when it was stopped by a signal */
#ifdef __cplusplus
extern "C"
#endif
int cm_host_wait (int pid)
{
   int status = 0;
   if (waitpid ((pid_t) pid, & status, 0) < 0) return 255;
   if (WIFEXITED (status)) return WEXITSTATUS (status);
   return 255;
}

/* waits for any copy: its number (-1: there is none), * code as cm_host_wait */
#ifdef __cplusplus
extern "C"
#endif
int cm_host_wait_any (int * code)
{
   int status = 0;
   pid_t pid = waitpid ((pid_t) -1, & status, 0);
   if (pid < 0) return -1;
   * code = WIFEXITED (status) ? WEXITSTATUS (status) : 255;
   return (int) pid;
}

/* the end of the process without the destructors of the global objects */
#ifdef __cplusplus
extern "C"
#endif
void cm_host_exit (int code)
{
   fflush (stdout);
   fflush (stderr);
   _exit (code);
}

/* messages of the process (standard output and error output) go to a file; keep: the error
   output of now stays open for cm_host_note */
static int cm_host_note_fd = -1;

#ifdef __cplusplus
extern "C"
#endif
int cm_host_redirect (const char * name, int keep)
{
   int fd;
   fflush (stdout);
   fflush (stderr);
   fd = open (name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
   if (fd < 0) return 0;
   if (cm_host_note_fd >= 0) close (cm_host_note_fd);
   cm_host_note_fd = keep ? dup (2) : -1;
   dup2 (fd, 1);
   dup2 (fd, 2);
   close (fd);
   return 1;
}

/* a line for the user of the program (not for the file of cm_host_redirect) */
#ifdef __cplusplus
extern "C"
#endif
void cm_host_note (const char * text)
{
   long n = (long) strlen (text);
   fflush (stderr);
   if (write (cm_host_note_fd >= 0 ? cm_host_note_fd : 2, text, n) != n) { }
}
