#include "context.h"

#include <QSet>

#include <language/codecompletion/normaldeclarationcompletionitem.h>
#include <language/duchain/declaration.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/ducontext.h>

#include "items.h"

namespace Pascal
{

PascalCompletionContext::PascalCompletionContext (
   KDevelop::DUContextPointer context, const QString & text,
   const KDevelop::CursorInRevision & position, int depth,
   const PascalCompletionWorker *) :
   KDevelop::CodeCompletionContext (context, text, position, depth)
{
}

QList<KDevelop::CompletionTreeItemPointer> PascalCompletionContext::completionItems (
   bool & abort, bool fullCompletion)
{
   Q_UNUSED (abort)
   Q_UNUSED (fullCompletion)
   QList<KDevelop::CompletionTreeItemPointer> result;
   KDevelop::DUChainReadLocker lock;
   QSet<KDevelop::Declaration *> seen;

   const auto declarations = duContext ()->allDeclarations (m_position, duContext ()->topContext ());
   for (const auto & entry : declarations)
   {
      KDevelop::Declaration * declaration = entry.first;
      if (declaration == nullptr || seen.contains (declaration)) continue;
      seen.insert (declaration);
      result << KDevelop::CompletionTreeItemPointer (
         new KDevelop::NormalDeclarationCompletionItem (
            KDevelop::DeclarationPointer (declaration),
            KDevelop::CodeCompletionContext::Ptr (this), entry.second));
   }

   static const QStringList keywords = {
      "and", "begin", "class", "const", "div", "do", "downto", "else",
      "end", "false", "finalization", "for", "forward", "function", "if",
      "implementation", "in", "initialization", "interface", "library",
      "mod", "nil", "not", "or", "out", "private", "procedure", "program",
      "protected", "public", "published", "then", "to", "true", "type",
      "unit", "until", "uses", "var", "while"
   };
   for (const QString & keyword : keywords)
      result << KDevelop::CompletionTreeItemPointer (new PascalCompletionItem (keyword));
   return result;
}

} // namespace Pascal
