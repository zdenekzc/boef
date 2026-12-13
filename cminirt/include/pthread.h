/* pthread.h - C-- (Linux x86-64, glibc: sizes of the opaque types) */
#ifndef CMM_PTHREAD_H
#define CMM_PTHREAD_H
#include <time.h>
typedef unsigned long pthread_t;
typedef unsigned int pthread_key_t;
typedef int pthread_once_t;
struct pthread_mutex_t { long __data [5]; };
struct pthread_cond_t { long __data [6]; };
struct pthread_attr_t { long __data [7]; };
struct pthread_mutexattr_t { int __data; };
struct pthread_condattr_t { int __data; };
#define PTHREAD_ONCE_INIT 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1
#define PTHREAD_CANCEL_ENABLE 0
#define PTHREAD_CANCEL_DISABLE 1
#define PTHREAD_INHERIT_SCHED 0
#define PTHREAD_EXPLICIT_SCHED 1
pthread_t pthread_self ();
int pthread_equal (pthread_t a, pthread_t b);
int pthread_create (pthread_t * thread, const pthread_attr_t * attr, void * (* start) (void *), void * arg);
int pthread_join (pthread_t thread, void * * result);
int pthread_detach (pthread_t thread);
void pthread_exit (void * result);
int pthread_cancel (pthread_t thread);
void pthread_testcancel ();
int pthread_setcancelstate (int state, int * old);
int pthread_attr_init (pthread_attr_t * attr);
int pthread_attr_destroy (pthread_attr_t * attr);
int pthread_attr_setdetachstate (pthread_attr_t * attr, int state);
int pthread_attr_setinheritsched (pthread_attr_t * attr, int inherit);
int pthread_attr_setstacksize (pthread_attr_t * attr, size_t size);
int pthread_mutex_init (pthread_mutex_t * mutex, const pthread_mutexattr_t * attr);
int pthread_mutex_destroy (pthread_mutex_t * mutex);
int pthread_mutex_lock (pthread_mutex_t * mutex);
int pthread_mutex_trylock (pthread_mutex_t * mutex);
int pthread_mutex_unlock (pthread_mutex_t * mutex);
int pthread_mutexattr_init (pthread_mutexattr_t * attr);
int pthread_mutexattr_destroy (pthread_mutexattr_t * attr);
int pthread_mutexattr_settype (pthread_mutexattr_t * attr, int type);
int pthread_cond_init (pthread_cond_t * cond, const pthread_condattr_t * attr);
int pthread_cond_destroy (pthread_cond_t * cond);
int pthread_cond_signal (pthread_cond_t * cond);
int pthread_cond_broadcast (pthread_cond_t * cond);
int pthread_cond_wait (pthread_cond_t * cond, pthread_mutex_t * mutex);
int pthread_cond_timedwait (pthread_cond_t * cond, pthread_mutex_t * mutex, const timespec * abstime);
int pthread_key_create (pthread_key_t * key, void (* destructor) (void *));
int pthread_key_delete (pthread_key_t key);
void * pthread_getspecific (pthread_key_t key);
int pthread_setspecific (pthread_key_t key, const void * value);
int pthread_once (pthread_once_t * once, void (* init) ());
#endif
