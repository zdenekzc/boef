// setjmp and longjmp of glibc (cmm/test-libstdcxx.sh, part 4): jmp_buf is a typedef of an array
// of one struct, the parameter of longjmp is written as an array - a pointer, not an object by
// value (raise_error of ../../utils/inf.cc); a list of a struct of the source in a container of
// the library is not here (Qt)

#include <csetjmp>
#include <string>
#include <stdio.h>
using namespace std;

jmp_buf error_jump;
string last_message;

void raise (string msg)
{
   last_message = msg;
   longjmp (error_jump, 1);
}

int work (int n)
{
   if (n > 2) raise ("too deep");
   return work (n + 1) + 1;
}

int main ()
{
   if (setjmp (error_jump) == 0)
   {
      printf ("start %d\n", (int) sizeof (error_jump));
      work (0);
      printf ("not reached\n");
   }
   else printf ("caught: %s\n", last_message.c_str ());
   return 0;
}
