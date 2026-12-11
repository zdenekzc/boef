/* cmm.h - deklarace behove knihovny pro C-- (cmm.bin ho vlozi pred kazdy vstup);
   Sequence <T>, Dictionary <K, V> jsou bezne sablony z ../../cmm/lib/cmm-containers.h */

#ifndef CMM_BUILTIN_H
#define CMM_BUILTIN_H

/* try / catch / throw (cmm-classes.cc exc_lower => setjmp / longjmp; ../../cmini/cminirt.h) */
extern "C" int _setjmp (void * env);
extern "C" void * cm_try_push (const char * catches);
extern "C" void cm_try_pop ();
extern "C" void cm_throw (const char * types, void * data, int size, void (* drop) (void *));
extern "C" void cm_rethrow ();
extern "C" void cm_exc_resume ();
extern "C" int cm_catch (const char * type);
extern "C" int cm_exc_begin ();
extern "C" void * cm_exc_data ();
extern "C" void cm_exc_end (int escaped);

/* for (x : s) (cmm-classes.cc range_lower): { __cm_auto & cm_r1 = s; ... } - parser dosadi tridu
   podle typu s (comp.cc on_simple_item) */
typedef void __cm_auto;

/* dynamic_cast <T &> u trid prevedenych na struktury (cmm-classes.cc cls_lower, --plain-classes) */
extern "C" void cm_bad_cast ();

#endif
