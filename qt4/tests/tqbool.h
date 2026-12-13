#include <QtCore/qstringlist.h>
struct Eff { static int count; static void setEnabled (int which, bool enable = true); static int test (const QStringList & l); static bool has (const QString & s, const char * part); };
