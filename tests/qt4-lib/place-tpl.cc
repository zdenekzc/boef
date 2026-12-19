#include <place-tpl.h>
#include <stdio.h>
static void fill (PlaceData * x, const void * copy, int type)
{
    switch (type)
    {
        case 1: place_construct <QString> (x, copy); break;
        case 2: place_construct <int> (x, copy); break;
    }
}
int main ()
{
    QString src = QString::fromLatin1 ("abc");
    int isrc = 7;
    PlaceData a, b, c;
    fill (& a, & src, 1);
    fill (& b, & isrc, 2);
    fill (& c, 0, 1);
    printf ("%d %d %d\n", place_cast <QString> (& a)->length (), * place_cast <int> (& b),
            place_cast <QString> (& c)->isEmpty () ? 1 : 0);
    place_clear <QString> (& a);
    place_clear <int> (& b);
    place_clear <QString> (& c);
    return 0;
}
