/* cmfb-qws.h - Qt 4.4.3 (QWS) over cmfb.h (cmfb-qws.cpp) */

#ifndef CMFB_QWS_H
#define CMFB_QWS_H

/* call before the QApplication is created (QApplication::GuiServer): selects the screen
   driver "cmfb" and turns the keyboard and mouse drivers of Linux off */
void cmfb_qt_init ();

#endif
