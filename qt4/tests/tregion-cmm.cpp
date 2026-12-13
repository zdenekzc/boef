#include "tregion.h"
QRegion R5::base (const QRect & rect, int which)
{
    QStyleOptionTitleBar opt;
    opt.rect = rect;
    QRegion region;
    switch (which)
    {
    case 1: region = rect; break;
    default: region = R4::base (rect, which);
    }
    QStyleHintReturnMask mask;
    hint (which, &opt, 0, &mask);
    return (mask.region.isEmpty () ? region : (region & mask.region));
}
