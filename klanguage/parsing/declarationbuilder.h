#ifndef EASY_DECLARATION_BUILDER_H
#define EASY_DECLARATION_BUILDER_H

#include "typebuilder.h"

#include <language/duchain/builders/abstractdeclarationbuilder.h>
#include <language/duchain/declaration.h>

/* --------------------------------------------------------------------- */

namespace KDevelop
{
   class Declaration;
}

namespace Easy {

typedef KDevelop::AbstractDeclarationBuilder <Node, Node, EasyTypeBuilder> DeclarationBuilderBase;

/* --------------------------------------------------------------------- */

class EasyDeclarationBuilder : public DeclarationBuilderBase
{

   public:
      EasyDeclarationBuilder (EasyEditorIntegrator * editor);

   public:
      virtual void visitModule (TModule * item);
      virtual void visitClass (TClass * item);
      virtual void visitEnumType (TEnumType * item);
      virtual void visitEnumItem (TEnumItem * item);
      virtual void visitTypedef (CmmTypedef * item);
      virtual void visitUsing (CmmUsing * item);

      virtual void visitVar (TVar * item);
      virtual void visitFunc (TFunc * item);
      virtual void visitParamDecl (TParamDecl * item);
      virtual void visitVisibility (CmmMemberVisibility * item);

   protected:
      virtual void closeDeclaration ();
      virtual void updateCurrentType ();

   private:
      KDevelop::Declaration::AccessPolicy m_currentAccess;
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // EASY_DECLARATION_BUILDER_H
