#ifndef EASY_VISITOR_H
#define EASY_VISITOR_H

#include "node.h"

namespace Easy {

/* --------------------------------------------------------------------- */

class EasyVisitor
{
   public:
      virtual ~ EasyVisitor () {}

      virtual void visitElement (TDecl * item);
      virtual void visitSubitems (TDeclList * item);

      virtual void visitProject (TProject * item);
      virtual void visitModule (TModule * item);
      virtual void visitEnumType (TEnumType * item);
      virtual void visitEnumItem (TEnumItem * item);
      virtual void visitTypedef (CmmTypedef * item);
      virtual void visitUsing (CmmUsing * item);
      virtual void visitClass (TClass * item);
      virtual void visitVisibility (CmmMemberVisibility * item);
      virtual void visitParamList (TParamList * item);
      virtual void visitParamDecl (TParamDecl * item);
      virtual void visitSimpleDecl (TSimpleDecl * item);
      virtual void visitVar (TVar * item);
      virtual void visitFunc (TFunc * item);
      virtual void visitCompound (CmmCompoundStat * item);
      virtual void visitStatement (CmmItem * item);

      virtual void visitAttr (TAttr * item);
      virtual void visitList (TList * item);
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
