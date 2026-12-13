// QTypeInfo <T> of Qt (how a container stores items of the type T): the values cmm computes by
// the rules of Qt against the values of g++; lists of scalar items whose methods cmm compiles
// (--lib-inline: append, size, at of QList <int> and QList <QObject *>)
// cmm-inline-only: without --lib-inline the methods of the lists would have to come from g++

#include <QString>
#include <QObject>
#include <QPointF>
#include <QRect>
#include <QVariant>
#include <QByteArray>
#include <QModelIndex>
#include <QList>
#include <QTextEdit>
#include <stdio.h>

struct Plain { int a; int b; };

#define SHOW(T) printf ("%-14s complex %d large %d static %d\n", #T, (int) QTypeInfo <T>::isComplex, (int) QTypeInfo <T>::isLarge, (int) QTypeInfo <T>::isStatic)

int main ()
{
   SHOW (int);
   SHOW (unsigned int);
   SHOW (bool);
   SHOW (double);
   SHOW (qint64);
   SHOW (QObject *);
   SHOW (QString);
   SHOW (QByteArray);
   SHOW (QChar);
   SHOW (QPointF);
   SHOW (QRect);
   SHOW (QVariant);
   SHOW (QModelIndex);
   SHOW (Qt::Orientation);
   SHOW (Plain);

   QList <int> numbers;
   for (int i = 1; i <= 20; i ++) numbers.append (i * i);
   int sum = 0;
   for (int i = 0; i < numbers.size (); i ++) sum += numbers.at (i);
   printf ("numbers %d %d %d\n", numbers.size (), numbers.at (19), sum);

   QObject a, b;
   QList <QObject *> objects;
   objects.append (& a);
   objects.append (& b);
   printf ("objects %d %d\n", objects.count (), (int) (objects.at (1) == & b));

   // a list of objects of a class (copies, reference counts, destructors of the items)
   QList <QString> words;
   words.append (QString ("alpha"));
   words.append (QString ("beta"));
   QList <QString> more (words);
   more += words;
   more.append (QString ("gamma"));
   int letters = 0;
   for (int i = 0; i < more.size (); i ++) letters += more.at (i).length ();
   printf ("words %d %d %d\n", words.size (), more.size (), letters);
   words.clear ();
   printf ("after clear %d %d %s\n", words.size (), more.size (), more.at (4).toLatin1 ().constData ());

   // a class of a header without a declared operator = (a cursor and a format: the operator of
   // every member), assigned directly and as an item of a list
   QTextEdit::ExtraSelection s1, s2;
   s1.format.setFontWeight (75);
   s1.format.setFontItalic (true);
   s2 = s1;
   s1.format.setFontWeight (50);
   QList <QTextEdit::ExtraSelection> selections;
   selections.append (s1);
   selections.append (s2);
   selections [0] = selections [1];
   selections [1] = s1;
   printf ("selections %d %d %d %d %d\n", selections.size (), s2.format.fontWeight (), (int) s2.format.fontItalic (),
           selections.at (0).format.fontWeight (), selections.at (1).format.fontWeight ());
   return 0;
}
