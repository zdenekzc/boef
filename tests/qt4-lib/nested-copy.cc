// user copy constructors of nested classes: of a class of a header defined in the source
// (QTextFrame::iterator::iterator (const iterator &) of qtextobject.cpp) and of a class of the
// source with the body in the class (QtFontStyle::Key of qfontdatabase.cpp, with bit fields)
#include <nested-copy.h>
#include <stdio.h>
NFrame::iterator::iterator () { a = 1; }
NFrame::iterator::iterator (const iterator & o) { a = o.a + 10; }
NFrame::iterator & NFrame::iterator::operator= (const iterator & o) { a = o.a + 100; return * this; }
NFrame::iterator NFrame::begin () const { iterator i; i.a = 5; return i; }
struct Style
{
    struct Key
    {
        Key () : style (1), weight (50), stretch (0) { }
        Key (const Key & o) : style (o.style), weight (o.weight + 1), stretch (o.stretch) { }
        unsigned style : 2;
        signed int weight : 8;
        signed int stretch : 12;
    };
    Style (const Key & k) : key (k) { }
    Key key;
};
static int weight_of (Style::Key k) { return k.weight; }
int main ()
{
    NFrame f;
    NFrame::iterator i = f.begin ();
    NFrame::iterator j (i);
    Style::Key k;
    Style s (k);
    Style::Key k2 (s.key);
    printf ("%d %d %d %d\n", i.value () > 0, j.value () - i.value (), s.key.weight, weight_of (k2));
    return 0;
}
