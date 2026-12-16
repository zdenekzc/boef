// the sources of ../../utils compiled by cmm with the real libstdc++ (cmm/test-libstdcxx.sh,
// part 5): str.cc, conv.cc, inf.cc, textio.cc, envio.cc and this program, linked with one
// file of support code made by g++ (cmm/lib-support.py: methods of instances of the templates
// of libstdc++ - std::deque, std::map of utils/containers.h); the output of the same sources
// compiled by g++

#include "str.h"
#include "conv.h"
#include <stdio.h>
#include "expr.h"

// c ? a : b and a + b with objects that are temporaries, and with a text in one branch
static void put (const string & s) { printf ("[%s]\n", s.c_str ()); }
static string range_text (int req, int cnt) { return "x" + (req == cnt ? "" : " to " + IntToStr (cnt)); }
static string expected_text (int a, int b) { return ", expected " + (a == b ? string ("") : string ("at least ")) + IntToStr (a); }
static string sign_text (bool u) { return u ? string ("unsigned") : string ("int"); }
static string mangled_text (bool k, string p) { string r = "r"; r = r + "N" + (k ? string ("K") : string ("")) + p + "E"; return r; }
static bool same_text (string a) { return a == "int" || a == IntToStr (0) || IntToStr (1) == a; }

// a struct of the source in a container of a header of the program: results by value
#include "containers.h"
struct Group { const char * label; int first; int count; };
struct Big { long a, b, c; };
struct Small { int a; };

static void containers ()
{
   Sequence <Group> groups;
   for (int i = 0; i < 3; i ++) { Group g; g.label = "L"; g.first = i; g.count = 10 * i; groups.add (g); }
   Group g = groups.last ();
   printf ("%s %d %d\n", g.label, g.first, g.count);
   Group h = groups.get (1);
   printf ("%s %d %d %d\n", h.label, h.first, h.count, groups.size ());
   Sequence <Big> bigs; Big b; b.a = 1; b.b = 2; b.c = 3; bigs.add (b); b.c = 4; bigs.add (b);
   Big c = bigs.last (); printf ("%ld %ld %ld\n", c.a, c.b, c.c);
   Sequence <Small> smalls; Small s; s.a = 5; smalls.add (s);
   Small s2 = smalls.last (); printf ("%d %d\n", s2.a, smalls.get (0).a);
}

static void expressions ()
{
   const char * names [] = { "a", "b" };
   put (range_text (1, 1)); put (range_text (1, 0));
   put (expected_text (1, 1)); put (expected_text (0, 1));
   put ("  " + string (names [1]));
   string x = "  " + string ("q"); put (x);
   put (sign_text (true)); put (sign_text (false));
   put (mangled_text (true, "p")); put (mangled_text (false, "q"));
   put (string (names [0] != nullptr ? "" : "static ") + "void");
   printf ("%d %d %d\n", (int) same_text ("int"), (int) same_text ("0"), (int) same_text ("q"));
   ExprDecl d; d.item_name = "int8_t"; d.dtor = false;
   put (slot_name (& d)); printf ("%d\n", (int) known_name (& d));
   d.dtor = true; d.item_name = "q";
   put (slot_name (& d)); printf ("%d\n", (int) known_name (& d));
   put (ctor_suffix (0)); put (ctor_suffix (2));
   put (cut_text ("abc", "def"));
}

/* an array of char where a text is needed: string key = buf; (it was a number for the choice of
   the constructor - basic_string (const allocator &), an empty text) */
void arrays ()
{
   char buf [20]; snprintf (buf, sizeof (buf), "k%d", 7);
   string a = buf;
   string b (buf);
   string c; c = buf;
   string e = string (buf);
   string f; f = f + buf;
   string g = buf + string ("x");
   put (a); put (b); put (c); put (e); put (f); put (g); put (buf);
   printf ("%d %d ", (int) (g == buf), (int) (a == buf));
   char two [2] [8]; snprintf (two [1], 8, "row"); string h = two [1]; put (h); put (two [1]);
   printf ("\n");
}

/* Dictionary of ../../utils/containers.h: a tree written there, compiled by cmm for every
   instance (no std::map) */
void dictionary ()
{
   Dictionary <string, int> d;
   Dictionary <int, string> e;
   unsigned s = 1;
   long sum = 0;
   for (int i = 0; i < 20000; i ++)
   {
      s = s * 1103515245 + 12345; int k = (s >> 8) % 5000;
      char buf [20]; snprintf (buf, sizeof (buf), "k%d", k); string key = buf;
      if (i % 3 == 0) d.store (key, i);
      else if (i % 3 == 1) d [key] += 2;
      else sum += d.get (key) + (d.contains (key) ? 1 : 0);
      e [k] = key;
      if (i == 10000) { Dictionary <string, int> c (d); d = c; Dictionary <int, string> g; g = e; e.clear (); e = g; }
   }
   for (int i = 0; i < 5000; i ++) sum += e.get (i).length ();
   printf ("%ld %d %d %d [%s]\n", sum, d.size (), e.size (), d.get ("none"), e.get (-5).c_str ());
   Dictionary <int, int *> p;
   int * q = p [4];
   printf ("%d %d %d %d\n", (int) (p.get (3) == nullptr), (int) (q == nullptr), p.size (), (int) p.empty ());
   p.clear ();
   printf ("%d %d\n", p.size (), (int) p.contains (4));
}

int main ()
{
   string a = "Hello World";
   printf ("%s|%s|%s\n", Head (a, 5).c_str (), Tail (a, 6).c_str (), quoteStr (a, '"').c_str ());
   printf ("%s|%s|%s\n", IntToStr (12345).c_str (), LongToStr (-7).c_str (), addSlash ("usr/lib").c_str ());
   int n = 0;
   bool ok = StrToIntOk ("678", n);
   printf ("%d %d\n", (int) ok, n);
   ok = StrToIntOk ("6x8", n);
   printf ("%d\n", (int) ok);
   string b = Left (a, 4) + Right (a, 3);
   printf ("%s %d %d\n", b.c_str (), (int) b.length (), (int) (b == "Hellrld"));
   expressions ();
   containers ();
   arrays ();
   dictionary ();
   return 0;
}
