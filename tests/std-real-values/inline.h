// inline.h - for inline.cc: functions and methods whose code is made only where it is needed
#ifndef INLINE_H
#define INLINE_H
#include <string>
#include <cstdio>
using namespace std;
inline string num (int value) { char b [20]; snprintf (b, 20, "%d", value); return b; }
inline string num2 (int value) { char b [20]; snprintf (b, 20, "<%d>", value); return b; }
inline string num3 (int value) { char b [20]; snprintf (b, 20, "{%d}", value); return b; }
static inline string suffix (int inx) { return inx == 0 ? "" : "_" + num (inx); }
static inline string plain (int inx) { return num2 (inx); }
static inline string with_p (int inx) { return "p" + num3 (inx); }
class Ifc { public: virtual int getTree () = 0; virtual void addNote (int n) = 0; virtual bool wide () { return false; } virtual ~Ifc () { } };
class Win : public Ifc
{
public:
   int tree;
   Win ();
   void run ();
   int getTree () override { return tree; }
   void addNote (int n) override { tree += n; }
   bool wide () override { return tree > 5; }
};
#endif
