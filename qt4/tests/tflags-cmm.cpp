#include "tflags.h"
void FPriv::adjust (Qt::WindowFlags & flags, QObject * w)
{
    bool customize = (flags & (Qt::CustomizeWindowHint | Qt::FramelessWindowHint));
    uint type = (flags & Qt::WindowType_Mask);
    if ((type == Qt::Widget || type == Qt::SubWindow) && w && !w->parent()) {
        type = Qt::Window;
        flags |= Qt::Window;
    }
    if (customize)
        ;
    else if (type == Qt::Dialog || type == Qt::Sheet)
        flags |= Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowContextHelpButtonHint;
    else if (type == Qt::Tool)
        flags |= Qt::WindowTitleHint | Qt::WindowSystemMenuHint;
    else
        flags |= Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint;
}
void FPriv::init (QObject * parent, Qt::WindowFlags f)
{
    data.winid = 0;
    data.attrs = 0;
    data.window_flags = f;
    data.window_state = 0;
    data.focus_policy = 0;
    data.tail = 5;
    if ((f & Qt::WindowType_Mask) == Qt::Desktop) data.tail = 6;
    else if (parent) data.tail = 7;
    else adjust (data.window_flags, q);
}
bool FPriv::isWindow () const { return (type () & Qt::Window); }
int FPriv::type () const { return static_cast<Qt::WindowType>(int(data.window_flags & Qt::WindowType_Mask)); }
