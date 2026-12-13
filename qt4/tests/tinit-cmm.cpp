// compiled by cmm: global objects of a unit without main are constructed at the start (init array)
#include <QtGui/QtGui>
#include "tinit.h"
static QColor lighter2 (const QColor & c, int f) { return c.light (f); }
static QString g_name ("global");
static QStringList g_list;
QString g_other = QString ("abc") + QString ("def");
const QColor g_colors [4] = { lighter2 (QColor (Qt::yellow), 160), QColor (Qt::green), lighter2 (QColor (Qt::blue), 160) };
static int g_n = 5;
int GI::count () { g_list << g_name << g_other; return g_list.size () * 10 + g_n; }
QString GI::text (int i) { return i == 0 ? g_name : g_other; }
int GI::color (int i) { return g_colors [i].isValid () ? g_colors [i].red () * 1000000 + g_colors [i].green () * 1000 + g_colors [i].blue () : -1; }
