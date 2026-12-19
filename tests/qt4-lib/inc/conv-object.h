// a class of a library header with a conversion operator to a class of Qt (as QPainterPath::Element)
#include <QPointF>
struct El { double x; double y; int t; operator QPointF () const { return QPointF (x, y); } };
