/* lib/cmm-string-rc.h - std::string jako trida C-- nad cm_string z behove knihovny
   (../../cminirt/cminirt.c): jedina polozka p = znaky ukoncene nulou s pocitanim referenci,
   nullptr (vynulovana pamet) = prazdny retezec.  Kopie zvysi pocet (cm_retain), destruktor
   ho snizi (cm_release); text je sdileny, zapis s [i] napred udela vlastni kopii
   (cm_str_unique, jen sdileny text); delka v hlavicce runtime (length () bez strlen).  Stejna reprezentace jako vestaveny string (rychla kopie ukazatele).
   The only string of cmm.bin (docs/refactoring.md R9 step 3); the class with its own array of
   characters (--plain-string, lib/cmm-string.h) was removed on 2026-12-24. */

#ifndef CMM_RC_STRING_H
#define CMM_RC_STRING_H

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern "C" char * cm_str_new (const char * p, long n);   // 1 reference volajicimu
extern "C" char * cm_str_unique (char * * s);            // pred zapisem: vlastni kopie
extern "C" char * cm_retain (char * s);
extern "C" void cm_release (char * s);

namespace std
{

class string
{
public:
   char * p;
   static const long npos = -1;

   string () { p = nullptr; }
   string (const char * s) { p = s == nullptr ? nullptr : cm_str_new (s, (long) strlen (s)); }
   string (const char * s, int n) { p = cm_str_new (s, n); }
   string (int n, char c)
   {
      p = cm_str_new (nullptr, n);
      for (int i = 0; i < n; i ++) p [i] = c;
   }
   string (const string & o) { p = cm_retain (o.p); }
   ~string () { cm_release (p); }

   string & operator = (const string & o)
   {
      char * old = p;
      p = cm_retain (o.p);
      cm_release (old);
      return * this;
   }

   string & operator = (char c)
   {
      char * old = p;
      p = cm_str_new (& c, 1);
      cm_release (old);
      return * this;
   }

   string & operator = (const char * s)
   {
      char * old = p;   // s muze ukazovat do p
      p = s == nullptr ? nullptr : cm_str_new (s, (long) strlen (s));
      cm_release (old);
      return * this;
   }

   // hlavicka retezce cminirt (cm_strhdr): delka [p - 16], magic [p - 8], pocet referenci [p - 4];
   // p je vzdy z cm_str_new (i kopie cm_retain), takze delka plati
   const char * c_str () const { return p != nullptr ? p : ""; }
   int length () const { return p != nullptr ? (int) ((long *) p) [-2] : 0; }
   int size () const { return p != nullptr ? (int) ((long *) p) [-2] : 0; }
   bool empty () const { return p == nullptr || p [0] == 0; }
   void clear () { char * old = p; p = nullptr; cm_release (old); }
   void reserve (int n) { }
   // zapis do sdileneho textu: napred vlastni kopie (jen kdyz pocet referenci neni 1)
   char & operator [] (int i) { if (((int *) p) [-1] != 1) cm_str_unique (& p); return p [i]; }

   string substr (long pos, long n = -1) const
   {
      long len = length ();
      if (pos > len) pos = len;
      if (n < 0 || pos + n > len) n = len - pos;
      return string (c_str () + pos, (int) n);
   }

   long find (const char * s, long pos = 0) const
   {
      const char * t = c_str ();
      if (pos > length ()) return -1;
      const char * f = strstr (t + pos, s);
      return f == nullptr ? -1 : (long) (f - t);
   }
   long find (const string & s, long pos = 0) const { return find (s.c_str (), pos); }
   long find (char c, long pos = 0) const
   {
      const char * t = c_str ();
      long len = length ();
      for (long i = pos; i < len; i ++)
         if (t [i] == c) return i;
      return -1;
   }

   long rfind (const char * s, long pos = -1) const
   {
      const char * t = c_str ();
      long len = length ();
      long n = (long) strlen (s);
      long start = pos < 0 || pos > len - n ? len - n : pos;
      for (long i = start; i >= 0; i --)
         if (strncmp (t + i, s, n) == 0) return i;
      return -1;
   }
   long rfind (const string & s, long pos = -1) const { return rfind (s.c_str (), pos); }
   long rfind (char c, long pos = -1) const
   {
      const char * t = c_str ();
      long len = length ();
      long start = pos < 0 || pos >= len ? len - 1 : pos;
      for (long i = start; i >= 0; i --)
         if (t [i] == c) return i;
      return -1;
   }

   void append_chars (const char * s, int n)
   {
      int len = length ();
      char * t = cm_str_new (nullptr, len + n);
      if (len > 0) memcpy (t, p, len);
      if (n > 0) memcpy (t + len, s, n);
      char * old = p;   // s muze ukazovat do p
      p = t;
      cm_release (old);
   }

   string & operator += (const string & s) { append_chars (s.c_str (), s.length ()); return * this; }
   string & operator += (const char * s) { append_chars (s, (int) strlen (s)); return * this; }
   string & operator += (char c) { append_chars (& c, 1); return * this; }
   string & append (const string & s) { append_chars (s.c_str (), s.length ()); return * this; }
   string & append (const char * s, long n) { append_chars (s, (int) n); return * this; }
   void push_back (char c) { append_chars (& c, 1); }
   int compare (const string & s) const { return strcmp (c_str (), s.c_str ()); }
};

static inline string cm_str_cat (const char * a, int na, const char * b, int nb)
{
   string r;
   r.p = cm_str_new (nullptr, na + nb);
   if (na > 0) memcpy (r.p, a, na);
   if (nb > 0) memcpy (r.p + na, b, nb);
   return r;
}

static inline string operator + (const string & a, const string & b) { return cm_str_cat (a.c_str (), a.length (), b.c_str (), b.length ()); }
static inline string operator + (const string & a, const char * b) { return cm_str_cat (a.c_str (), a.length (), b, (int) strlen (b)); }
static inline string operator + (const char * a, const string & b) { return cm_str_cat (a, (int) strlen (a), b.c_str (), b.length ()); }
static inline string operator + (const string & a, char c) { return cm_str_cat (a.c_str (), a.length (), & c, 1); }
static inline string operator + (char c, const string & b) { return cm_str_cat (& c, 1, b.c_str (), b.length ()); }

static inline bool operator == (const string & a, const string & b) { return a.p == b.p || strcmp (a.c_str (), b.c_str ()) == 0; }
static inline bool operator == (const string & a, const char * b) { return strcmp (a.c_str (), b) == 0; }
static inline bool operator == (const char * a, const string & b) { return strcmp (a, b.c_str ()) == 0; }
static inline bool operator != (const string & a, const string & b) { return ! (a == b); }
static inline bool operator != (const string & a, const char * b) { return strcmp (a.c_str (), b) != 0; }
static inline bool operator != (const char * a, const string & b) { return strcmp (a, b.c_str ()) != 0; }
static inline bool operator < (const string & a, const string & b) { return strcmp (a.c_str (), b.c_str ()) < 0; }
static inline bool operator > (const string & a, const string & b) { return strcmp (a.c_str (), b.c_str ()) > 0; }
static inline bool operator <= (const string & a, const string & b) { return strcmp (a.c_str (), b.c_str ()) <= 0; }
static inline bool operator >= (const string & a, const string & b) { return strcmp (a.c_str (), b.c_str ()) >= 0; }

static inline string to_string (int v) { char b [32]; snprintf (b, sizeof (b), "%d", v); return string (b); }
static inline string to_string (long v) { char b [32]; snprintf (b, sizeof (b), "%ld", v); return string (b); }
static inline string to_string (unsigned v) { char b [32]; snprintf (b, sizeof (b), "%u", v); return string (b); }
static inline string to_string (unsigned long v) { char b [32]; snprintf (b, sizeof (b), "%lu", v); return string (b); }
static inline string to_string (double v) { char b [64]; snprintf (b, sizeof (b), "%f", v); return string (b); }

}

using namespace std;

#endif
