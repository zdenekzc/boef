// Qt 4 (cmm/test-qt4-lib.sh): the method template QVariant::value <T> ()
#include <QVariant>
#include <QColor>
#include <stdio.h>
void show (QVariant value)
{
   QColor c = value.value < QColor > ();
   printf ("%d %d %d\n", c.red (), c.green (), c.blue ());
}
void show2 (const QVariant & value)
{
   QColor c = value.value < QColor > ();
   printf ("%d %d %d\n", c.red (), c.green (), c.blue ());
}
int main ()
{
   QVariant v = QColor (10, 20, 30);
   show (v);
   show2 (v);
   return 0;
}
