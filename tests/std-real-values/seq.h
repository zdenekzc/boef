// seq.h - for seq.cc: containers of ../../utils/containers.h with enums
#ifndef SEQ_H
#define SEQ_H
#include <cstdio>
#include <string>
using namespace std;
#include "containers.h"
enum Style { plain, bold, italic };
class Out
{
public:
   enum Access { open, hidden };
   Sequence <Style> styles;
   Sequence <Access> access;
   Dictionary <string, Sequence <int> *> lists;
   int n;
   Out () : n (0) { }
   void run ();
};
#endif
