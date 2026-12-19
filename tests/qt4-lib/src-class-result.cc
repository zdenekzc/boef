// a method of a class of a header that returns an object of a class of the source (QRenderRule
// QStyleSheetStyle::renderRule (const QWidget *, const QStyleOption *, int) const, the class
// QRenderRule is defined in qstylesheetstyle.cpp): the caller gives the place of the result as
// the first argument, as the method expects it (the object, the widget and the option were
// passed one register too early - a segmentation fault in qedit with a style sheet)
#include <src-class-result.h>
#include <stdio.h>
class SWidget { public: int id; };
class SRule
{
public:
    SRule () : value (0), features (0) { live ++; }
    SRule (int v, const QString & n) : value (v), name (n), features (1) { live ++; }
    SRule (const SRule & o) : value (o.value), name (o.name), features (o.features) { live ++; }
    ~SRule () { live --; }
    static int live;   // (every result is destroyed once)
    int value;
    QString name;
    int features;
    bool hasName () const { return ! name.isEmpty (); }
};
int SRule::live = 0;
SStyle::SStyle (int base) : m_base (base) { }
SRule SStyle::rule (const SWidget * w, int element, unsigned long long state) const
{
    return SRule (m_base + (w ? w->id : 0) + element + (int) state, QString ("element"));
}
SRule SStyle::rule (const SWidget * w, const QString * opt, int pseudo) const
{
    if (pseudo != 0) return rule (w, pseudo, 100);
    return SRule (m_base + (w ? w->id : 0) + (opt ? opt->length () : 0), QString ("option"));
}
int SStyle::metric (int m, const QString * opt, const SWidget * w) const
{
    SRule r = rule (w, opt);
    SRule sub = rule (w, opt, m);
    return r.value * 1000 + sub.value + (r.hasName () ? 0 : 500000) + rule (w, 2).value * 100000;
}
int main ()
{
    SStyle style (10);
    SWidget w;
    w.id = 5;
    QString opt ("abc");
    printf ("%d %d %s\n", style.metric (7, & opt, & w), style.metric (0, 0, 0), style.rule (& w, & opt).name.toLatin1 ().constData ());
    // (SRule::live is not printed: a result that initializes a variable, or that is used inside a
    // larger expression, is not destroyed yet - docs/qt4.md, Known limits)
    return 0;
}
