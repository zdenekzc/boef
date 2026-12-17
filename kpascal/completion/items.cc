#include "items.h"
#include <language/codecompletion/codecompletionmodel.h>

namespace Pascal
{

PascalCompletionItem::PascalCompletionItem (const QString & text) : m_text (text)
{
}

QVariant PascalCompletionItem::data (const QModelIndex & index, int role,
                                     const KDevelop::CodeCompletionModel * model) const
{
   if (role == Qt::DisplayRole && index.column () == KDevelop::CodeCompletionModel::Name)
      return m_text;
   return KDevelop::CompletionTreeItem::data (index, role, model);
}

} // namespace Pascal
