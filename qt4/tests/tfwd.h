#include <QtCore/qlist.h>
template <typename T1, typename T2> struct QPair;
struct Disp
{
    typedef QPair<int, int> TimerInfo;   // the template is only declared here (qabstracteventdispatcher.h)
    QList<TimerInfo> timers () const;
    TimerInfo first () const;
};
#include <QtCore/qpair.h>
int fwd_test (Disp * d);
