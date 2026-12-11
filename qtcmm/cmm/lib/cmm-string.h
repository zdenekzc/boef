/* lib/cmm-string.h - std::string jako bezna trida C-- (cmm.bin --plain-string nebo
   CMM_PLAIN_STRING=1; jinak vestaveny typ z include/string - cminirt.c cm_string
   s pocitanim referenci).  Vlastni pole znaku (bez pocitani referenci), kopie kopirovacim
   konstruktorem a operator = (cminirt CM_T_UOBJ), retezcovy literal => string pres
   prevodni konstruktor string (const char *) (comp.cc resolve_conversions). */

#ifndef CMM_PLAIN_STRING_H
#define CMM_PLAIN_STRING_H

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

namespace std
{

class string
{
public:
   char * text;
   int len;
   static const long npos = -1;

   void init (const char * p, int n)
   {
      len = n;
      text = (char *) malloc (n + 1);
      if (n > 0) memcpy (text, p, n);
      text [n] = 0;
   }

   string () { init ("", 0); }
   string (const char * p) { if (p == nullptr) init ("", 0); else init (p, (int) strlen (p)); }
   string (const char * p, int n) { init (p, n); }
   string (int n, char c)
   {
      init ("", 0);
      free (text);
      len = n;
      text = (char *) malloc (n + 1);
      for (int i = 0; i < n; i ++) text [i] = c;
      text [n] = 0;
   }
   string (const string & o) { init (o.text, o.len); }
   ~string () { free (text); }

   string & operator = (const string & o)
   {
      if (this != & o)
      {
         char * old = text;
         init (o.text, o.len);
         free (old);
      }
      return * this;
   }

   string & operator = (char c)
   {
      char * old = text;
      init (& c, 1);
      free (old);
      return * this;
   }

   string & operator = (const char * p)
   {
      char * old = text;   // p muze ukazovat do text
      if (p == nullptr) init ("", 0); else init (p, (int) strlen (p));
      free (old);
      return * this;
   }

   const char * c_str () const { return text; }
   int length () const { return len; }
   int size () const { return len; }
   bool empty () const { return len == 0; }
   void clear () { char * old = text; init ("", 0); free (old); }
   void reserve (int n) { }
   char & operator [] (int i) { return text [i]; }

   string substr (long pos, long n = -1) const
   {
      if (pos > len) pos = len;
      if (n < 0 || pos + n > len) n = len - pos;
      return string (text + pos, (int) n);
   }

   long find (const char * s, long pos = 0) const
   {
      if (pos > len) return -1;
      const char * f = strstr (text + pos, s);
      return f == nullptr ? -1 : (long) (f - text);
   }
   long find (const string & s, long pos = 0) const { return find (s.text, pos); }
   long find (char c, long pos = 0) const
   {
      for (long i = pos; i < len; i ++)
         if (text [i] == c) return i;
      return -1;
   }

   long rfind (const char * s, long pos = -1) const
   {
      long n = (long) strlen (s);
      long start = pos < 0 || pos > len - n ? len - n : pos;
      for (long i = start; i >= 0; i --)
         if (strncmp (text + i, s, n) == 0) return i;
      return -1;
   }
   long rfind (const string & s, long pos = -1) const { return rfind (s.text, pos); }
   long rfind (char c, long pos = -1) const
   {
      long start = pos < 0 || pos >= len ? len - 1 : pos;
      for (long i = start; i >= 0; i --)
         if (text [i] == c) return i;
      return -1;
   }

   void append_chars (const char * p, int n)
   {
      char * t = (char *) malloc (len + n + 1);
      if (len > 0) memcpy (t, text, len);
      if (n > 0) memcpy (t + len, p, n);
      t [len + n] = 0;
      free (text);
      text = t;
      len = len + n;
   }

   string & operator += (const string & s) { append_chars (s.text, s.len); return * this; }
   string & operator += (const char * p) { append_chars (p, (int) strlen (p)); return * this; }
   string & operator += (char c) { append_chars (& c, 1); return * this; }
   string & append (const string & s) { append_chars (s.text, s.len); return * this; }
   string & append (const char * p, long n) { append_chars (p, (int) n); return * this; }
   void push_back (char c) { append_chars (& c, 1); }
   int compare (const string & s) const { return strcmp (text, s.text); }
};

static inline string cm_str_cat (const char * a, int na, const char * b, int nb)
{
   string r;
   r.append_chars (a, na);
   r.append_chars (b, nb);
   return r;
}

static inline string operator + (const string & a, const string & b) { return cm_str_cat (a.text, a.len, b.text, b.len); }
static inline string operator + (const string & a, const char * b) { return cm_str_cat (a.text, a.len, b, (int) strlen (b)); }
static inline string operator + (const char * a, const string & b) { return cm_str_cat (a, (int) strlen (a), b.text, b.len); }
static inline string operator + (const string & a, char c) { return cm_str_cat (a.text, a.len, & c, 1); }
static inline string operator + (char c, const string & b) { return cm_str_cat (& c, 1, b.text, b.len); }

static inline bool operator == (const string & a, const string & b) { return strcmp (a.text, b.text) == 0; }
static inline bool operator == (const string & a, const char * b) { return strcmp (a.text, b) == 0; }
static inline bool operator == (const char * a, const string & b) { return strcmp (a, b.text) == 0; }
static inline bool operator != (const string & a, const string & b) { return strcmp (a.text, b.text) != 0; }
static inline bool operator != (const string & a, const char * b) { return strcmp (a.text, b) != 0; }
static inline bool operator != (const char * a, const string & b) { return strcmp (a, b.text) != 0; }
static inline bool operator < (const string & a, const string & b) { return strcmp (a.text, b.text) < 0; }
static inline bool operator > (const string & a, const string & b) { return strcmp (a.text, b.text) > 0; }
static inline bool operator <= (const string & a, const string & b) { return strcmp (a.text, b.text) <= 0; }
static inline bool operator >= (const string & a, const string & b) { return strcmp (a.text, b.text) >= 0; }

static inline string to_string (int v) { char b [32]; snprintf (b, sizeof (b), "%d", v); return string (b); }
static inline string to_string (long v) { char b [32]; snprintf (b, sizeof (b), "%ld", v); return string (b); }
static inline string to_string (unsigned v) { char b [32]; snprintf (b, sizeof (b), "%u", v); return string (b); }
static inline string to_string (unsigned long v) { char b [32]; snprintf (b, sizeof (b), "%lu", v); return string (b); }
static inline string to_string (double v) { char b [64]; snprintf (b, sizeof (b), "%f", v); return string (b); }

}

using namespace std;

#endif
