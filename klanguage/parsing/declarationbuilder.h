#ifndef EASY_DECLARATION_BUILDER_H
#define EASY_DECLARATION_BUILDER_H

#include "typebuilder.h"

#include <language/duchain/builders/abstractdeclarationbuilder.h>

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

      virtual void visitVar (TVar * item);
      virtual void visitFunc (TFunc * item);
      virtual void visitParamDecl (TParamDecl * item);

   protected:
      virtual void closeDeclaration ();
      virtual void updateCurrentType ();
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // EASY_DECLARATION_BUILDER_H
