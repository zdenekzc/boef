/*
* This file is part of KDevelop
*
* Copyright 2010 Niko Sams <niko.sams@gmail.com>
* Copyright 2010 Alexander Dymo <adymo@kdevelop.org>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU Library General Public License as
* published by the Free Software Foundation; either version 2 of the
* License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public
* License along with this program; if not, write to the
* Free Software Foundation, Inc.,
* 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/
#ifndef EASY_CONTEXT_BUILDER_H
#define EASY_CONTEXT_BUILDER_H

#include <language/duchain/builders/abstractcontextbuilder.h>
#include <ktexteditor/range.h>

#include "visitor.h"

namespace Easy {

/* --------------------------------------------------------------------- */

class EasyEditorIntegrator;

typedef KDevelop::AbstractContextBuilder <Node, Node> ContextBuilderBase;

/* --------------------------------------------------------------------- */

class EasyContextBuilder: public ContextBuilderBase, public EasyVisitor
{
   public:
      EasyContextBuilder ();
      virtual ~ EasyContextBuilder ();

      EasyEditorIntegrator * editor () const;
      void setEditor (EasyEditorIntegrator* editor);

      virtual KDevelop::ReferencedTopDUContext build
              (const KDevelop::IndexedString& url,
               Node * node,
               KDevelop::ReferencedTopDUContext updateContext = KDevelop::ReferencedTopDUContext());

   protected:
      EasyEditorIntegrator * m_editor;

      virtual KDevelop::DUContext* newContext (const KDevelop::RangeInRevision& range);
      virtual KDevelop::TopDUContext* newTopContext (const KDevelop::RangeInRevision& range, KDevelop::ParsingEnvironmentFile* file = 0);

      virtual void startVisiting (Node * node);

      virtual void setContextOnNode (Node * node, KDevelop::DUContext * ctx);
      virtual KDevelop::DUContext * contextFromNode (Node * node);

      virtual KDevelop::RangeInRevision editorFindRange (Node * fromRange, Node * toRange);

      virtual KDevelop::QualifiedIdentifier identifierForNode (Node * item);

   public:
      virtual void visitModule (TModule * item);
      virtual void visitClass (TClass * item);
      virtual void visitEnumType (TEnumType * item);

      virtual void visitVar (TVar * item);
      virtual void visitFunc (TFunc * item);
      virtual void visitCompound (CmmCompoundStat * item);

   protected:
      bool m_mapAst;

   private:
      std::map < Node * , KDevelop::DUContext * > m_nodeContext;

      bool m_reportErrors;
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // EASY_CONTEXT_BUILDER_H
