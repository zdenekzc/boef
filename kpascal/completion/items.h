#ifndef PASCAL_COMPLETION_ITEM_H
#define PASCAL_COMPLETION_ITEM_H

#include <language/codecompletion/codecompletionitem.h>

namespace Pascal
{

class PascalCompletionItem : public KDevelop::CompletionTreeItem
{
public:
   explicit PascalCompletionItem (const QString & text);
   QVariant data (const QModelIndex & index, int role,
                  const KDevelop::CodeCompletionModel * model) const override;

private:
   QString m_text;
};

} // namespace Pascal

#endif // PASCAL_COMPLETION_ITEM_H
