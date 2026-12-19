// QVector <void (*) (void *)>: a pointer to a function as a template argument (qthreadstorage.cpp)
#include <QVector>
#include <stdio.h>
static int hits = 0;
static void bump (void * p) { hits += * (int *) p; }
typedef QVector <void (*) (void *)> DestructorMap;
int main ()
{
    DestructorMap m;
    m.append (bump);
    m.append (bump);
    int k = 5;
    void (* destructor) (void *) = m.value (1);
    destructor (& k);
    printf ("%d %d\n", hits, m.size ());
    return 0;
}
