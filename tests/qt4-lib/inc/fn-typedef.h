// a typedef of a pointer to a function in a header (QtPluginInstanceFunction of qplugin.h)
#include <QObject>
typedef QObject * (* PluginFn) ();
void regPluginFn (PluginFn function);
