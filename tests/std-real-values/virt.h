// virt.h - for virt.cc: virtual methods that return a std::string
#include <cstdio>
#include <string>
using namespace std;
class Node
{
public:
   virtual ~Node () { }
   virtual string type_name ();
   virtual string long_name () { return "a name that is longer than the local buffer of a string"; }
};
class Leaf : public Node
{
public:
   string type_name () override;
};
