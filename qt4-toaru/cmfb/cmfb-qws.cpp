/* cmfb-qws.cpp - Qt 4.4.3 for Embedded Linux (QWS) over cmfb.h: screen, keyboard and mouse

   CmFbScreen      QScreen whose frame buffer is the memory returned by cmfb_open (32 bits per
                   pixel); Qt draws with its raster engine, setDirty reports changed rectangles
   CmFbInput       polls cmfb_poll from a timer and passes key and mouse events to the QWS server
   CmFbPlugin      static screen driver plugin "cmfb" (moc: cmfb-qws.moc)

   Application:
      cmfb_qt_init ();                                       // before QApplication
      QApplication app (argc, argv, QApplication::GuiServer);

   Environment: CMFB_SIZE=WIDTHxHEIGHT (default 640x480). */

#define QT_STATICPLUGIN   /* the plugin is compiled into the application */

#include <QtGui/QApplication>
#include <QtGui/QScreen>
#include <QtGui/QScreenDriverPlugin>
#include <QtGui/QWSServer>
#include <QtGui/QWSKeyboardHandler>
#include <QtGui/QWSMouseHandler>
#include <QtCore/QObject>
#include <QtCore/QStringList>
#include <QtCore/QTimerEvent>
#include <QtCore/qplugin.h>
#include <stdlib.h>
#include <stdio.h>

#include "cmfb.h"
#include "cmfb-qws.h"

class CmFbMouse : public QWSMouseHandler
{
public:
    CmFbMouse () : QWSMouseHandler (QLatin1String ("cmfb"), QString ()) { }
    void resume () { }
    void suspend () { }
};

class CmFbInput : public QObject
{
public:
    CmFbInput () : keyboard (0), mouse (0) { startTimer (10); }
protected:
    void timerEvent (QTimerEvent *)
    {
        if (keyboard == 0) keyboard = new QWSKeyboardHandler;
        if (mouse == 0) mouse = new CmFbMouse;
        CmFbEvent e;
        for (int count = 0; count < 32 && cmfb_poll (& e); count ++)
        {
            if (e.kind == CMFB_KEY)
            {
                Qt::KeyboardModifiers m = Qt::NoModifier;
                if (e.modifiers & CMFB_SHIFT) m |= Qt::ShiftModifier;
                if (e.modifiers & CMFB_CTRL) m |= Qt::ControlModifier;
                if (e.modifiers & CMFB_ALT) m |= Qt::AltModifier;
                keyboard->processKeyEvent (e.unicode != 0 ? e.unicode : 0xffff, e.key, m, e.press != 0, false);
            }
            else if (e.kind == CMFB_MOUSE)
            {
                int b = 0;
                if (e.buttons & CMFB_LEFT) b |= Qt::LeftButton;
                if (e.buttons & CMFB_RIGHT) b |= Qt::RightButton;
                if (e.buttons & CMFB_MIDDLE) b |= Qt::MidButton;
                mouse->mouseChanged (QPoint (e.x, e.y), b);
            }
            else if (e.kind == CMFB_QUIT)
                QApplication::quit ();
        }
    }
private:
    QWSKeyboardHandler * keyboard;
    QWSMouseHandler * mouse;
};

class CmFbScreen : public QScreen
{
public:
    CmFbScreen (int displayId) : QScreen (displayId), input (0) { }
    ~CmFbScreen () { }

    bool connect (const QString &)
    {
        int width = 640;
        int height = 480;
        if (const char * env_size = getenv ("CMFB_SIZE")) sscanf (env_size, "%dx%d", & width, & height);   // (not "size": cmm keeps the name of a condition after its statement, and size is a member)
        unsigned int * pixels = cmfb_open (width, height);
        if (pixels == 0) return false;
        data = (uchar *) pixels;
        w = dw = width;
        h = dh = height;
        d = 32;
        lstep = width * 4;
        size = lstep * height;
        mapsize = size;
        screencols = 0;
        setPixelFormat (QImage::Format_ARGB32_Premultiplied);
        const int dpi = 72;
        physWidth = qRound (dw * 25.4 / dpi);
        physHeight = qRound (dh * 25.4 / dpi);
        return true;
    }

    void disconnect () { cmfb_close (); }

    bool initDevice ()
    {
        // the server process: software cursor, events
        QScreenCursor::initSoftwareCursor ();
        input = new CmFbInput;
        return true;
    }

    void shutdownDevice ()
    {
        delete input;
        input = 0;
        QScreen::shutdownDevice ();
    }

    void setMode (int, int, int) { }

    void setDirty (const QRect & r)
    {
        QRect c = r & QRect (0, 0, dw, dh);
        if (! c.isEmpty ()) cmfb_flush (c.x (), c.y (), c.width (), c.height ());
    }

private:
    CmFbInput * input;
};

class CmFbPlugin : public QScreenDriverPlugin
{
    Q_OBJECT
public:
    CmFbPlugin () : QScreenDriverPlugin () { }
    QStringList keys () const { return QStringList () << QLatin1String ("cmfb"); }
    QScreen * create (const QString & driver, int displayId)
    {
        if (driver.toLower () == QLatin1String ("cmfb")) return new CmFbScreen (displayId);
        return 0;
    }
};

Q_EXPORT_PLUGIN2 (cmfb, CmFbPlugin)
Q_IMPORT_PLUGIN (cmfb)

void cmfb_qt_init ()
{
    // our screen driver; no keyboard and mouse drivers of Linux (tty, /dev/input)
    if (getenv ("QWS_DISPLAY") == 0) setenv ("QWS_DISPLAY", "cmfb", 1);
    setenv ("QWS_KEYBOARD", "none", 1);
    setenv ("QWS_MOUSE_PROTO", "none", 1);
}

#include "cmfb-qws.moc"
