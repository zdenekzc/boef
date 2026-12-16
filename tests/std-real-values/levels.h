// levels.h - classes of a header for levels.cc
#ifndef LEVELS_H
#define LEVELS_H
#include <stdio.h>
class Out { public: int col; Out () : col (0) { } void style_new_line (); void send (const char * s); virtual ~Out () { } };
class Product : public Out { public: virtual void send_stat (int n); };
class ToCpp : public Product { public: void send_stat (int n) override; };

class Name
{
public:
   const char * text;
   Name () : text ("name") { }
   ~Name () { printf ("~Name "); }
};

#endif
