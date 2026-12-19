// global-init.cc - global values: ("text") in a list, static_cast of a constant, a value that is
// a call (made when the program starts)
#include <QString>
#include <stdio.h>
#define NOOP(scope, x) (x)
static const struct { int key; const char * name; } keyname [] = {
    { 1, NOOP ("Q", "Space") },
    { 2, NOOP ("Q", "Esc") },
};
enum NameChar { NameBeginning, NameNotBeginning, NotName };
static const char NtBg = static_cast <char> (NameNotBeginning);
static int counter = 10;
static int force () { counter ++; return counter * 2; }
static int forced = force ();
static const char * text = qVersion ();
int main ()
{
    printf ("%s %s %d %d %d %d\n", keyname [0].name, keyname [1].name, (int) NtBg, forced, counter, text != 0 && text [0] == '4');
    return 0;
}
