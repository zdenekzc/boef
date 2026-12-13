// cmm-options: -isystem tests-libsrc/sys
// source compiled by cmm --lib-headers: placement new and an explicit call of a destructor in a
// method of a class template (with a class and with int), a base that is an instance of a template

#include "tpl-forms.h"
int main ()
{
   Str s (1);
   Slot <Str> slot;
   slot.put (s);
   printf ("in slot %d\n", slot.get ()->n);
   slot.drop ();
   Slot <int> si;
   si.put (7);
   si.drop ();
   Derived d (4);
   printf ("int %d key %d\n", * si.get (), d.key);
   return 0;
}
