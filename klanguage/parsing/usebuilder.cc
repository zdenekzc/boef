#include "usebuilder.h"
#include "editorintegrator.h"
#include "parsesession.h"
#include "note.h"

using namespace KTextEditor;
using namespace KDevelop;

namespace Easy {

EasyUseBuilder::EasyUseBuilder (EasyEditorIntegrator* editor, KDevelop::ReferencedTopDUContext top) :
   UseBuilderBase (),
   m_top (top)
{
   setEditor (editor);
}

void EasyUseBuilder::visitNode (Node * item)
{
   // QString name = item->Name.c_str();
   // trace ("UseBuilder " + name);

   /*
   if (item->kind == ReferenceKind)
   {
       trace ("UseBuilder - Reference " + name);

       // if (item->ducontext != NULL)
       {
          // DUChainReadLocker lock (DUChain::lock());
          KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

          // KDevelop::QualifiedIdentifier id (KDevelop::Identifier (KDevelop::IndexedString (name)));
          KDevelop::QualifiedIdentifier id (name);
          QList< KDevelop::Declaration* > decls = m_top->findDeclarations(id);
          if(! decls.isEmpty())
          {
             trace ("UseBuilder - newUse " + name);
             const RangeInRevision range = KDevelop::RangeInRevision(item->start, item->end);
             const DeclarationPointer first_decl = DeclarationPointer (decls[0]);
             newUse (item, range, first_decl);
          }
       }
   }
   */

   // UseBuilderBase::visitNode (item);
}

} // end of namespace
