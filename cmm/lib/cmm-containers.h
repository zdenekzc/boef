/* lib/cmm-containers.h - Sequence <T> a Dictionary <K, V> jako bezne sablony trid C--
   (vzdy od 2026-12-03; s --plain-string i string, cmm-string.h).  Sablony rozvine cmm-classes.cc tpl_expand (predehra -
   tato hlavicka se do vystupu nevypise, instance Sequence_int se vlozi do hlavniho
   souboru); obycejne funkce zde prelozi parser jako kazdou hlavicku.

   Prvky jsou v uzlech (Seq_node <T>, Dict_node <K, V>) - retezce a objekty v nich
   obslouzi bezna pravidla polozek trid (kopie, uvolneni, destruktor). */

#ifndef CMM_CONTAINERS_H
#define CMM_CONTAINERS_H

#include <string.h>
#if defined (__CMM_REAL_STD__)
/* the real libstdc++ (cmm.bin -imacros ... --lib-headers): string is std::string of the header
   <string> that the source includes itself - no class of C-- and nothing of this file */
#elif defined (__CMM_RC_STRING__)   /* string jako trida nad cm_string (lib/cmm-string-rc.h) */
#include "cmm-string-rc.h"
#else   /* --plain-string: string s vlastnim polem znaku (lib/cmm-string.h) */
#include "cmm-string.h"
#endif

#ifndef __CMM_REAL_STD__
using namespace std;

/* hash klice Dictionary - pretizeni podle typu klice */
static inline long cm_hash_key (const string & s)
{
   unsigned long h = 5381;
   int n = (int) s.length ();
   for (int i = 0; i < n; i ++)
      h = h * 33 + (unsigned char) s [i];
   return (long) (h & 0x3fffffffffffffffUL);
}

static inline long cm_hash_key (long v)
{
   unsigned long h = (unsigned long) v * 2654435761UL;
   return (long) (h & 0x3fffffffffffffffUL);
}

static inline long cm_hash_key (const void * p)
{
   unsigned long h = ((unsigned long) p >> 3) * 2654435761UL;
   return (long) (h & 0x3fffffffffffffffUL);
}

#endif /* __CMM_REAL_STD__ */

/* --lib-headers (the source is compiled together with code of g++): Sequence and Dictionary are
   the classes of the headers of the program (utils/containers.h: over std::deque and std::map),
   with the layout and the symbols of g++ - not these templates */
#ifndef __CMM_LIB_CONTAINERS__

template <class T>
class Seq_node
{
public:
   T value;
};

template <class T>
class Sequence
{
public:
   Seq_node <T> ** items;
   int count;
   int cap;

   Sequence () : items (nullptr), count (0), cap (0) { }

   Sequence (const Sequence <T> & other) : items (nullptr), count (0), cap (0)
   {
      copy_from (other);
   }

   ~Sequence ()
   {
      clear ();
      if (items != nullptr) delete [] items;
   }

   Sequence <T> & operator = (const Sequence <T> & other)
   {
      if (this != & other)
      {
         clear ();
         copy_from (other);
      }
      return * this;
   }

   void copy_from (const Sequence <T> & other)
   {
      for (int i = 0; i < other.count; i ++)
         add (other.items [i]->value);
   }

   void grow ()
   {
      if (count < cap) return;
      int n = cap == 0 ? 8 : cap * 2;
      Seq_node <T> ** a = new Seq_node <T> * [n];
      for (int i = 0; i < count; i ++)
         a [i] = items [i];
      if (items != nullptr) delete [] items;
      items = a;
      cap = n;
   }

   void add (const T & x)
   {
      grow ();
      Seq_node <T> * n = new Seq_node <T>;
      n->value = x;
      items [count] = n;
      count ++;
   }

   void push (const T & x) { add (x); }

   void insertFirst (const T & x)
   {
      grow ();
      for (int i = count; i > 0; i --)
         items [i] = items [i - 1];
      Seq_node <T> * n = new Seq_node <T>;
      n->value = x;
      items [0] = n;
      count ++;
   }

   T get (int i) { return items [i]->value; }

   void change (int i, const T & x) { items [i]->value = x; }

   bool contains (const T & x)
   {
      for (int i = 0; i < count; i ++)
         if (items [i]->value == x) return true;
      return false;
   }

   T last () { return items [count - 1]->value; }

   T top () { return items [count - 1]->value; }

   void pop ()
   {
      if (count > 0)
      {
         count --;
         delete items [count];
      }
   }

   void clear ()
   {
      for (int i = 0; i < count; i ++)
         delete items [i];
      count = 0;
   }

   int size () { return count; }

   bool empty () { return count == 0; }

   T & operator [] (int i) { return items [i]->value; }
};

template <class K, class V>
class Dict_node
{
public:
   K key;
   V value;
   Dict_node <K, V> * next;
};

template <class K, class V>
class Dictionary
{
public:
   Dict_node <K, V> ** table;
   int buckets;
   int count;
   V none;   // hodnota chybejiciho klice (nuly)

   Dictionary () : table (nullptr), buckets (0), count (0)
   {
      memset (& none, 0, sizeof (V));
   }

   Dictionary (const Dictionary <K, V> & other) : table (nullptr), buckets (0), count (0)
   {
      memset (& none, 0, sizeof (V));
      copy_from (other);
   }

   ~Dictionary ()
   {
      clear ();
      if (table != nullptr) delete [] table;
   }

   Dictionary <K, V> & operator = (const Dictionary <K, V> & other)
   {
      if (this != & other)
      {
         clear ();
         copy_from (other);
      }
      return * this;
   }

   void copy_from (const Dictionary <K, V> & other)
   {
      for (int b = 0; b < other.buckets; b ++)
         for (Dict_node <K, V> * n = other.table [b]; n != nullptr; n = n->next)
            store (n->key, n->value);
   }

   Dict_node <K, V> * find (K k)
   {
      if (buckets == 0) return nullptr;
      Dict_node <K, V> * n = table [cm_hash_key (k) % buckets];
      while (n != nullptr)
      {
         if (n->key == k) return n;
         n = n->next;
      }
      return nullptr;
   }

   void rehash (int size)
   {
      Dict_node <K, V> ** t = new Dict_node <K, V> * [size];
      for (int b = 0; b < size; b ++)
         t [b] = nullptr;
      for (int b = 0; b < buckets; b ++)
      {
         Dict_node <K, V> * n = table [b];
         while (n != nullptr)
         {
            Dict_node <K, V> * next = n->next;
            long h = cm_hash_key (n->key) % size;
            n->next = t [h];
            t [h] = n;
            n = next;
         }
      }
      if (table != nullptr) delete [] table;
      table = t;
      buckets = size;
   }

   void store (const K & k, const V & v)
   {
      Dict_node <K, V> * n = find (k);
      if (n != nullptr)
      {
         n->value = v;
         return;
      }
      if (count >= buckets) rehash (buckets == 0 ? 16 : buckets * 2);
      n = new Dict_node <K, V>;
      n->key = k;
      n->value = v;
      long h = cm_hash_key (k) % buckets;
      n->next = table [h];
      table [h] = n;
      count ++;
   }

   V get (K k)
   {
      Dict_node <K, V> * n = find (k);
      if (n == nullptr) return none;
      return n->value;
   }

   bool contains (K k) { return find (k) != nullptr; }

   V & operator [] (K k)   // d [k] - chybejici klic se vlozi s nulovou hodnotou
   {
      Dict_node <K, V> * n = find (k);
      if (n == nullptr)
      {
         store (k, none);
         n = find (k);
      }
      return n->value;
   }

   void clear ()
   {
      for (int b = 0; b < buckets; b ++)
      {
         Dict_node <K, V> * n = table [b];
         while (n != nullptr)
         {
            Dict_node <K, V> * next = n->next;
            delete n;
            n = next;
         }
         table [b] = nullptr;
      }
      count = 0;
   }

   int size () { return count; }

   bool empty () { return count == 0; }
};

#endif /* __CMM_LIB_CONTAINERS__ */

#endif
