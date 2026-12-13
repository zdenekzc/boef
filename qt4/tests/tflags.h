#include <QtCore/qnamespace.h>
#include <QtCore/qobject.h>
struct FData { int winid; uint attrs; Qt::WindowFlags window_flags; uint window_state : 4; uint focus_policy : 4; int tail; };
class FPriv
{
public:
    FData data;
    QObject * q;
    static void adjust (Qt::WindowFlags & flags, QObject * w);
    void init (QObject * parent, Qt::WindowFlags f);
    bool isWindow () const;
    int type () const;
};
