#include <string>
#include <iostream>
using namespace std;
struct Base
{
   string s;
   int a;
};
struct Derived : Base
{
   int b;
};
void set (Base & r, const Base & v) { r = v; }
struct VBase
{
   string s;
   int a;
   virtual void show () { cout << "VBase " << s << " " << a << endl; }
   virtual ~ VBase () { }
};
struct VDerived : VBase
{
   int b;
   virtual void show () { cout << "VDerived " << s << " " << a << " " << b << endl; }
};
void vset (VBase & r, const VBase & v) { r = v; }
int main ()
{
   Derived d; d.s = "derived"; d.a = 1; d.b = 2;
   Base x; x.s = "base"; x.a = 7;
   set (d, x);
   cout << d.s << " " << d.a << " " << d.b << endl;
   cout << sizeof (Base) << " " << sizeof (Derived) << endl;
   VDerived vd; vd.s = "derived"; vd.a = 1; vd.b = 2;
   VBase vx; vx.s = "base"; vx.a = 7;
   vset (vd, vx);
   VBase * p = & vd;
   p->show ();
   return 0;
}
