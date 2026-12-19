// tables of instances of function templates and of explicit specializations (qdrawhelper.cpp),
// reinterpret_cast of a constant pointer to a function in a global table (qguivariant.cpp)
#include <stdio.h>
enum Format { Mono, Gray, Rgb };
typedef int (* FetchProc) (int x);
template <Format f> static int fetch (int x);
template <> int fetch <Mono> (int x) { return x & 1; }
template <> int fetch <Gray> (int x) { return x * 2; }
template <> int fetch <Rgb> (int x) { return x + 100; }
template <class T> static int twice (int x) { return 2 * x + (int) sizeof (T); }
static const FetchProc procs [] = { 0, fetch <Mono>, fetch <Gray>, fetch <Rgb>, twice <char>, twice <int> };
typedef int (* Plain) (int);
typedef void (* Generic) ();
static const Plain helper = twice <short>;
static const Generic table [] = { reinterpret_cast <Generic> (helper), reinterpret_cast <Generic> (fetch <Gray>) };
int main ()
{
    int s = 0;
    for (int i = 1; i < 6; i ++) s = s * 10 + procs [i] (3) % 10;
    printf ("%d %d %d\n", s, reinterpret_cast <Plain> (table [0]) (5), reinterpret_cast <Plain> (table [1]) (5));
    return 0;
}
