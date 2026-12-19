// a function known only as a friend declared in a class (as qt_qwidget_data of QWidget)
#include <QRect>
struct FData { int a; QRect wrect; };
class FOwner
{
public:
    FOwner () { d.a = 7; d.wrect = QRect (3, 4, 10, 20); }
private:
    FData d;
    friend FData * f_owner_data (FOwner * w);
    friend int f_owner_sum (const FOwner & w, int n);
};
