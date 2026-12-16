/* containers.h - Sequence <T> a Dictionary <K, V> pro g++

   cparser ma oba typy vestavene (CHANGELOG.txt, kapitola 22) - tento soubor
   pouziva jen g++ (testy, vypis -p); chovani je stejne:
     - hodnotova semantika (prirazeni a predani hodnotou = kopie),
     - index mimo rozsah:  "Assertion failed in function Sequence (index out
       of range)" na stderr a abort,
     - Dictionary::get vraci pro chybejici klic V () (0, nullptr, ""),
       dict [k] chybejici klic vlozi */

#ifndef __CPARSER__
#ifndef CPARSER_CONTAINERS_H
#define CPARSER_CONTAINERS_H

#include <cstdio>
#include <cstdlib>
#include <new>

inline void cparser_range_error (const char * what)
{
   fflush (stdout);
   fprintf (stderr, "Assertion failed in function %s\n", what);
   abort ();
}

/* Sequence <T>: the elements are in blocks that never move - a reference to an element
   (operator []) stays valid after add (), as with the std::deque used before. Block k has
   (4 << k) elements, a table of pointers to the blocks grows as needed. An empty sequence
   has nothing on the heap and a sequence of a few elements about 80 bytes; a std::deque of
   libstdc++ takes 600 bytes of the heap even when empty (its map and the first block of 512
   bytes) and most sequences of the tree of the compiler are empty or short - that was a third
   of the memory of cmm.bin reading the headers of Qt (2026-12-14).
   The blocks are plain memory (malloc); an element is made by new (p) T (x) and destroyed by
   p->~T () - the forms of the containers of Qt, which cmm compiles for this header too
   (--lib-headers; new T [n] in an instance of a template did not construct std::string). */

template <typename T>
class Sequence
{
   private:
      T * * blocks;   /* table of blocks, nullptr: nothing allocated */
      int cnt;        /* number of elements */
      int nblocks;    /* number of allocated blocks (the table has room for the next power of two) */

      static int block_of (int i)
      {
         unsigned int j = ((unsigned int) i + 4) >> 2;
         #if defined (__GNUC__) && ! defined (__CMM__)
            return 31 - __builtin_clz (j);
         #else
            int k = 0;
            while (j > 1) { j = j >> 1; k ++; }
            return k;
         #endif
      }

      T & at (int i) const
      {
         int k = block_of (i);
         return blocks [k] [i + 4 - (4 << k)];
      }

      void check (long i) const
      {
         if (i < 0 || i >= (long) cnt)
            cparser_range_error ("Sequence (index out of range)");
      }

      void grow ()   /* one more block */
      {
         if (nblocks == 0 || (nblocks & (nblocks - 1)) == 0)   /* the table is full: 0, 1, 2, 4, 8 ... */
         {
            T * * table = new T * [nblocks == 0 ? 1 : 2 * nblocks];
            for (int k = 0; k < nblocks; k ++) table [k] = blocks [k];
            if (blocks != nullptr) delete [] blocks;
            blocks = table;
         }
         blocks [nblocks] = (T *) malloc ((size_t) (4 << nblocks) * sizeof (T));
         nblocks ++;
      }

      void copy_from (const Sequence <T> & other)
      {
         for (int i = 0; i < other.cnt; i ++) add (other.at (i));
      }

   public:
      Sequence () : blocks (nullptr), cnt (0), nblocks (0) { }
      Sequence (const Sequence <T> & other) : blocks (nullptr), cnt (0), nblocks (0) { copy_from (other); }
      Sequence <T> & operator = (const Sequence <T> & other)
      {
         if (this != & other)
         {
            clear ();
            copy_from (other);
         }
         return * this;
      }
      ~Sequence () { clear (); }

      void add (T x)
      {
         if (cnt == (4 << nblocks) - 4) grow ();
         T * p = & at (cnt);
         new (p) T (x);
         cnt ++;
      }
      void push (T x)           { add (x); }
      void push_back (T x)      { add (x); }   /* (the name of std::vector: string_list of qview/opt.h) */
      void insertFirst (T x)
      {
         add (x);
         for (int i = cnt - 1; i > 0; i --) at (i) = at (i - 1);
         at (0) = x;
      }
      T    get (int i) const    { check (i); return at (i); }
      void change (int i, T x)  { check (i); at (i) = x; }
      int  size () const        { return cnt; }
      bool empty () const       { return cnt == 0; }
      void clear ()
      {
         for (int i = 0; i < cnt; i ++)
         {
            T * p = & at (i);
            p->~T ();
         }
         for (int k = 0; k < nblocks; k ++) free (blocks [k]);
         if (blocks != nullptr) delete [] blocks;
         blocks = nullptr;
         cnt = 0;
         nblocks = 0;
      }
      T    last () const        { check ((long) cnt - 1); return at (cnt - 1); }
      T    top () const         { return last (); }
      void pop ()
      {
         check ((long) cnt - 1);
         cnt --;
         T * p = & at (cnt);
         p->~T ();
      }
      T &  operator [] (int i)  { check (i); return at (i); }

      bool contains (T x) const
      {
         for (int i = 0; i < cnt; i ++)
            if (at (i) == x) return true;
         return false;
      }

      /* for (T x : seq) */
      class iterator
      {
         private:
            const Sequence <T> * seq;
            int inx;
         public:
            iterator (const Sequence <T> * s, int i) : seq (s), inx (i) { }
            T & operator * () const { return seq->at (inx); }
            iterator & operator ++ () { inx ++; return * this; }
            bool operator != (const iterator & other) const { return inx != other.inx; }
            bool operator == (const iterator & other) const { return inx == other.inx; }
      };
      typedef iterator const_iterator;

      iterator begin () const { return iterator (this, 0); }
      iterator end () const   { return iterator (this, cnt); }
};

/* Dictionary <K, V>: a balanced binary tree (AVL) ordered by operator < of the keys, as the
   std::map used before; the keys are never removed one by one (only clear ()). Written out here,
   without std::map: for a program compiled by cmm --lib-headers every method of an instance of
   std::map / std::_Rb_tree had to be made by g++ (lib-support.py; 420 of the 500 functions of
   the support code of qview, docs/gcc-in-qview-build.md part 4) - this code cmm compiles itself.
   The nodes are plain memory (malloc), the key and the value are made by new (p) T (x) and
   destroyed by p->~T (), as the elements of Sequence. */

template <typename K, typename V>
class Dictionary
{
   private:
      struct Node
      {
         Node * left;
         Node * right;
         int height;
         K key;
         V value;
      };

      Node * root;
      int cnt;

      static int height_of (Node * n) { return n == nullptr ? 0 : n->height; }

      static void update (Node * n)
      {
         int a = height_of (n->left);
         int b = height_of (n->right);
         n->height = (a > b ? a : b) + 1;
      }

      static Node * rotate_right (Node * n)
      {
         Node * l = n->left;
         n->left = l->right;
         l->right = n;
         update (n);
         update (l);
         return l;
      }

      static Node * rotate_left (Node * n)
      {
         Node * r = n->right;
         n->right = r->left;
         r->left = n;
         update (n);
         update (r);
         return r;
      }

      static Node * balance (Node * n)
      {
         update (n);
         int d = height_of (n->left) - height_of (n->right);
         if (d > 1)
         {
            if (height_of (n->left->left) < height_of (n->left->right)) n->left = rotate_left (n->left);
            return rotate_right (n);
         }
         if (d < -1)
         {
            if (height_of (n->right->right) < height_of (n->right->left)) n->right = rotate_right (n->right);
            return rotate_left (n);
         }
         return n;
      }

      Node * find (const K & k) const
      {
         Node * n = root;
         while (n != nullptr)
         {
            if (k < n->key) n = n->left;
            else if (n->key < k) n = n->right;
            else return n;
         }
         return nullptr;
      }

      /* the node of the key, a new one (with the value V ()) when it is missing; the path from
         the root is kept and balanced on the way back (no recursion) */
      Node * obtain (const K & k)
      {
         Node * * path [64];   /* the places that point to the nodes of the path (height < 48) */
         int depth = 0;
         Node * * place = & root;
         while (* place != nullptr)
         {
            Node * n = * place;
            path [depth] = place;
            depth ++;
            if (k < n->key) place = & n->left;
            else if (n->key < k) place = & n->right;
            else return n;
         }
         Node * result = (Node *) malloc (sizeof (Node));
         result->left = nullptr;
         result->right = nullptr;
         result->height = 1;
         new (& result->key) K (k);
         new (& result->value) V (V ());
         * place = result;
         cnt ++;
         while (depth > 0)
         {
            depth --;
            * path [depth] = balance (* path [depth]);
         }
         return result;
      }

      static void destroy (Node * n)
      {
         while (n != nullptr)
         {
            destroy (n->left);
            Node * next = n->right;
            K * pk = & n->key;
            V * pv = & n->value;
            pk->~K ();
            pv->~V ();
            free (n);
            n = next;
         }
      }

      static Node * copy_of (Node * n)
      {
         if (n == nullptr) return nullptr;
         Node * result = (Node *) malloc (sizeof (Node));
         result->height = n->height;
         new (& result->key) K (n->key);
         new (& result->value) V (n->value);
         result->left = copy_of (n->left);
         result->right = copy_of (n->right);
         return result;
      }

   public:
      Dictionary () : root (nullptr), cnt (0) { }
      Dictionary (const Dictionary <K, V> & other) : root (copy_of (other.root)), cnt (other.cnt) { }
      Dictionary <K, V> & operator = (const Dictionary <K, V> & other)
      {
         if (this != & other)
         {
            clear ();
            root = copy_of (other.root);
            cnt = other.cnt;
         }
         return * this;
      }
      ~Dictionary () { clear (); }

      void store (K k, V x)        { obtain (k)->value = x; }
      bool contains (K k) const    { return find (k) != nullptr; }
      void clear ()                { destroy (root); root = nullptr; cnt = 0; }
      int  size () const           { return cnt; }
      bool empty () const          { return cnt == 0; }
      V &  operator [] (K k)       { return obtain (k)->value; }

      V get (K k) const
      {
         Node * n = find (k);
         if (n == nullptr) return V ();
         return n->value;
      }
};

#endif /* CPARSER_CONTAINERS_H */
#endif /* __CPARSER__ */
