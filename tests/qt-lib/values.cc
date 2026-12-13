// values.cc - Qt 5 program for cmm/test-qt-lib.sh (cmm --lib-headers): QVariant::value <T>, operators
// of QString declared as friends, QStringList::join of a full specialization
#include <QVariant>
#include <QColor>
#include <QStringList>
#include <stdio.h>

int main ()
{
   QVariant v = QColor (10, 20, 30);
   QColor c = v.value <QColor> ();
   printf ("color %d %d %d\n", c.red (), c.green (), c.blue ());
   QVariant n = 42;
   printf ("int %d\n", n.value <int> ());
   QString a = "abc";
   QString b = "abd";
   printf ("eq %d ne %d lt %d\n", (int) (a == b), (int) (a != b), (int) (a < b));
   QStringList list;
   list << a << b << "x";
   QString j = list.join (", ");
   printf ("join %s (%d)\n", j.toUtf8 ().constData (), list.size ());
   return 0;
}
