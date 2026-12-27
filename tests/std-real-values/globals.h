// globals.h - see globals.cc
#include <string>
#include <stdio.h>
using namespace std;
#include "containers.h"

struct Item;

/* (as CmmSwitches of cmm/cmm-classes.h) */
struct Switches
{
   bool time = false;
   string lang = "";
   Sequence <string> includes;
   bool check = true;
   string load = "lib";
   int level = 3;
};
extern Switches sw;

extern Dictionary <Item *, Sequence <string> *> bodies;
extern Dictionary <Item *, bool> marks;
