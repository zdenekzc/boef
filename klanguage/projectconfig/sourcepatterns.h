#ifndef EASY_SOURCE_PATTERNS_H
#define EASY_SOURCE_PATTERNS_H

#include <QStringList>

namespace Easy
{

// Vyhodnoti masky vuci ceste relativni ke koreni projektu. Vyhovujici pravidlo
// s nejdelsi literalni casti rozhoduje; pri remize rozhoduje vylouceni (!).
bool matchCmmSourcePatterns (const QString & relativePath, const QStringList & patterns);

} // namespace Easy

#endif // EASY_SOURCE_PATTERNS_H
