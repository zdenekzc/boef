// QStyleSheetStyle of qstylesheetstyle_p.h and QRenderRule of qstylesheetstyle.cpp: a method of
// a class of a header returns an object of a class that the header only declares
#include <QString>
class SRule;
class SWidget;
class SStyle
{
public:
    SStyle (int base);
    SRule rule (const SWidget * w, int element, unsigned long long state = 0) const;
    SRule rule (const SWidget * w, const QString * opt, int pseudo = 0) const;
    int metric (int m, const QString * opt, const SWidget * w) const;
    int m_base;
};
