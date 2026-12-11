/* cminirt-host.cc - vyhledani symbolu behove knihovny cminirt (cminirt.c, linkovana
   do cmm.bin) pro basic.cc (libffi) a instr-asm.cc (relokace).
   cmm.bin je linkovan s -rdynamic, takze dlsym vidi jeho symboly.

   Soubor je C i C++: pri samoprekladu (cmm-self.sh) ho gcc preklada jako C (gcc -x c);
   behovou knihovnu ../cminirt/cminirt.c tam cmm-self.sh preklada zvlast. */

#include <dlfcn.h>
#include <time.h>
#include <pthread.h>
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
