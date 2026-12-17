#ifndef PASCAL_COMPLETION_CONTEXT_H
#define PASCAL_COMPLETION_CONTEXT_H

#include <language/codecompletion/codecompletioncontext.h>

namespace Pascal
{

class PascalCompletionWorker;

class PascalCompletionContext : public KDevelop::CodeCompletionContext
{
public:
   PascalCompletionContext (KDevelop::DUContextPointer context, const QString & text,
                            const KDevelop::CursorInRevision & position, int depth,
                            const PascalCompletionWorker * parent);

   QList<KDevelop::CompletionTreeItemPointer> completionItems (
      bool & abort, bool fullCompletion = true) override;
};

} // namespace Pascal

#endif // PASCAL_COMPLETION_CONTEXT_H
