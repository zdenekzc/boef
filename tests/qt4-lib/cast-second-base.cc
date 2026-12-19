// static_cast <const QWidget *> (pd) with a pointer to a base that is not the first one
// (QPaintDevice of QWidget : public QObject, public QPaintDevice - qt_x11Info of
// qpaintdevice_x11.cpp): the offset of the base is taken off. (The pointer was not changed:
// x11Info () of a wrong object, a segmentation fault in QFont::QFont (const QFont &, QPaintDevice *).)
#include <cast-second-base.h>
#include <QString>
#include <stdio.h>
CObject::~CObject () { }
CDevice::~CDevice () { }
int CDevice::devType () const { return 0; }
CWidget::CWidget (int screen) : widgetData (5) { objectData = 1; deviceData = 2; m_info.screen = screen; }
int CWidget::devType () const { return 1; }
const CInfo & CWidget::info () const { return m_info; }
const CInfo * c_info (const CDevice * pd)
{
    if (! pd) return 0;
    if (pd->devType () == 1)
        return & static_cast <const CWidget *> (pd)->info ();
    return 0;
}
static CDevice * asDevice (CWidget * w) { return w; }   // (a pointer to the base: the offset is added)
int main ()
{
    CWidget w (42);
    CDevice * pd = & w;
    CDevice plain;
    const CInfo * info = c_info (pd);
    const CWidget * back = static_cast <const CWidget *> (pd);
    const CWidget & rback = static_cast <const CWidget &> (* pd);
    CDevice * up = static_cast <CDevice *> (& w);
    CDevice * none = 0;
    printf ("%d %d %d %d %d %d %d\n", info ? info->screen : -1, (int) (c_info (& plain) == 0), back->widgetData, (int) (back == & w),
            rback.widgetData, up->deviceData, (int) (static_cast <CWidget *> (none) == 0));
    CDevice * q = 0;
    q = & w;
    CWidget * nw = 0;
    printf ("%d %d %d %d %d\n", q->deviceData, q->devType (), asDevice (& w)->deviceData, (int) (asDevice (nw) == 0), (int) (q == pd));
    return 0;
}
