#ifndef EASY_CMM_FILES_H
#define EASY_CMM_FILES_H

#include <QUrl>

namespace KDevelop { class IProject; }

namespace Easy
{

// Globalni C-- pripony, pripadne .cc povolene pravidly otevreneho projektu.
bool isCmmSourceUrl (const QUrl & url);
void reparseCmmProject (KDevelop::IProject * project);
bool cmmRoutingDebug ();

} // namespace Easy

#endif // EASY_CMM_FILES_H
