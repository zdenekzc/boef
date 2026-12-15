#include "sourcepatterns.h"

#include <QDir>
#include <QRegularExpression>

namespace Easy {
namespace {

QString globExpression (const QString & pattern)
{
   QString result;
   result.reserve (pattern.size () * 2);

   for (int i = 0; i < pattern.size (); ++ i)
   {
      const QChar ch = pattern.at (i);
      if (ch == QLatin1Char ('*'))
      {
         const bool doubleStar = i + 1 < pattern.size () && pattern.at (i + 1) == QLatin1Char ('*');
         if (doubleStar)
         {
            ++ i;
            // "**/" zahrnuje i soubor v koreni bez dalsiho adresare.
            if (i + 1 < pattern.size () && pattern.at (i + 1) == QLatin1Char ('/'))
            {
               ++ i;
               result += QStringLiteral ("(?:.*/)?");
            }
            else
            {
               result += QStringLiteral (".*");
            }
         }
         else
         {
            result += QStringLiteral ("[^/]*");
         }
      }
      else if (ch == QLatin1Char ('?'))
      {
         result += QStringLiteral ("[^/]");
      }
      else
      {
         result += QRegularExpression::escape (QString (ch));
      }
   }

   return QStringLiteral ("\\A(?:") + result + QStringLiteral (")\\z");
}

int patternSpecificity (const QString & pattern)
{
   int result = 0;
   for (const QChar ch : pattern)
      if (ch != QLatin1Char ('*') && ch != QLatin1Char ('?'))
         ++ result;
   return result;
}

} // namespace

bool matchCmmSourcePatterns (const QString & relativePath, const QStringList & patterns)
{
   const QString path = QDir::cleanPath (relativePath);
   if (path.isEmpty () || path == QStringLiteral (".") || path.startsWith (QStringLiteral ("../")))
      return false;

   bool decision = false;
   int bestSpecificity = -1;

   for (QString pattern : patterns)
   {
      pattern = pattern.trimmed ();
      if (pattern.isEmpty ()) continue;

      bool exclude = false;
      if (pattern.startsWith (QLatin1Char ('!')))
      {
         exclude = true;
         pattern.remove (0, 1);
         pattern = pattern.trimmed ();
      }

      while (pattern.startsWith (QStringLiteral ("./"))) pattern.remove (0, 2);
      while (pattern.startsWith (QLatin1Char ('/'))) pattern.remove (0, 1);
      if (pattern.endsWith (QLatin1Char ('/'))) pattern += QStringLiteral ("**");
      if (pattern.isEmpty ()) continue;

      // Maska bez lomitka se vyhodnoti proti nazvu souboru v libovolnem adresari.
      const QString subject = pattern.contains (QLatin1Char ('/'))
                            ? path : path.section (QLatin1Char ('/'), -1);
      const QRegularExpression expression (globExpression (pattern));
      if (! expression.match (subject).hasMatch ()) continue;

      const int specificity = patternSpecificity (pattern);
      if (specificity > bestSpecificity ||
          (specificity == bestSpecificity && exclude))
      {
         bestSpecificity = specificity;
         decision = ! exclude;
      }
   }

   return decision;
}

} // namespace Easy
