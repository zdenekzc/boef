#include <QtGui/QtGui>
struct R4 { virtual int hint (int h, const QStyleOption * o = 0, const QWidget * w = 0, QStyleHintReturn * r = 0) const; QRegion test (const QRect & rect, int which); virtual QRegion base (const QRect & rect, int which); virtual ~R4 () {} };
struct R5 : R4 { QRegion base (const QRect & rect, int which); };
