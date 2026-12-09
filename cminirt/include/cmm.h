/* cmm.h - vestavene typy C-- (cmm.bin ho vlozi pred kazdy vstup)
   Sequence <T>, Dictionary <K, V> - jako v cparseru (README.txt, kapitola 22);
   v behove knihovne cm_Seq, cm_Dict (../cminirt.h) */

#ifndef CMM_BUILTIN_H
#define CMM_BUILTIN_H

#ifndef __CMM_PLAIN_CONTAINERS__   /* --plain-containers: lib/cmm-containers.h */
template <class T>
class Sequence
{
   public:
      void add (T x);
      void push (T x);
      void insertFirst (T x);
      T get (int i);
      void change (int i, T x);
      bool contains (T x);
      T last ();
      T top ();
      void pop ();
      void clear ();
      int size ();
      bool empty ();
};

template <class K, class V>
class Dictionary
{
   public:
      void store (K k, V v);
      V get (K k);
      bool contains (K k);
      void clear ();
      int size ();
      bool empty ();
};
#endif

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
extern "C" void cm_exc_keep (void * p);

/* dynamic_cast <T &> u trid prevedenych na struktury (cmm-classes.cc cls_lower, --plain-classes) */
extern "C" void cm_bad_cast ();

#endif
