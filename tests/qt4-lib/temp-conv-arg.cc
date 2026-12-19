// loadXlfds (family.toLatin1 (), -1) of qfontdatabase_x11.cpp: a temporary QByteArray given to a
// function of the source for a parameter const char * (its conversion operator) lives until the
// call returns. (It was destroyed before the call: the pattern of XListFonts had the bytes of a
// released array - no font of X11 was found, the texts of qedit were drawn as boxes.)
#include <QString>
#include <QByteArray>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int count (const char * family, int id)
{
    // (memory released just before is given out again and overwritten)
    char * other = (char *) malloc (32);
    memset (other, '#', 31);
    other [31] = 0;
    int n = (int) strlen (family) * 100 + (family [0] == 'l' ? 1 : 0) + id;
    QByteArray pattern ("-*-");
    pattern += family;
    pattern += "-*";
    printf ("%s\n", pattern.constData ());
    free (other);
    return n;
}
struct Loader
{
    int load (const char * family) { return count (family, 5); }
};
int main ()
{
    QString family ("liberation sans, 12345678");
    int a = count (family.toLatin1 (), 2);
    int b = count (family.left (10).toLatin1 (), 3);
    Loader l;
    int c = l.load (family.mid (11, 4).toLatin1 ());
    printf ("%d %d %d\n", a, b, c);
    return 0;
}
