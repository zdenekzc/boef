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
#include "contextbuilder.h"

#include <language/duchain/duchain.h>
#include <language/duchain/topducontext.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/declaration.h>
#include <language/duchain/classdeclaration.h>

#include <interfaces/icore.h>
#include <interfaces/ilanguagecontroller.h>
#include <interfaces/icompletionsettings.h>

#include <klocalizedstring.h>

#include "node.h"
#include "cmm_ast_utils.h"
#include "editorintegrator.h"

#include "ducontext.h"

#include "note.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyContextBuilder::EasyContextBuilder() :
   m_reportErrors (true)
{
}

EasyContextBuilder::~EasyContextBuilder()
{
}

EasyEditorIntegrator * EasyContextBuilder::editor() const
{
    return m_editor;
}

void EasyContextBuilder::setEditor (EasyEditorIntegrator * editor)
{
   m_editor = editor;
}

KDevelop::ReferencedTopDUContext EasyContextBuilder::build (const KDevelop::IndexedString& url,
                                                        Node * node,
                                                        KDevelop::ReferencedTopDUContext updateContext)
{
   if (KDevelop::ICore::self())
      m_reportErrors = KDevelop::ICore::self()->languageController()->completionSettings()->highlightSemanticProblems();

   return ContextBuilderBase::build (url, node, updateContext);
}

KDevelop::DUContext* EasyContextBuilder::newContext(const KDevelop::RangeInRevision& range)
{
   return new EasyNormalDUContext (range, currentContext());
}

KDevelop::TopDUContext* EasyContextBuilder::newTopContext (const KDevelop::RangeInRevision& range, KDevelop::ParsingEnvironmentFile* file)
{
   if (! file)
   {
      file = new KDevelop::ParsingEnvironmentFile (editor()->currentDocument());
      file->setLanguage (KDevelop::IndexedString ("Easy"));
   }
   return new EasyTopDUContext (editor()->currentDocument(), range, file);
}

void EasyContextBuilder::setContextOnNode (Node * item, KDevelop::DUContext * context)
{
   m_nodeContext.insert (std::make_pair (item, context));
}

KDevelop::DUContext* EasyContextBuilder::contextFromNode (Node * item)
{
   std::map < Node * , KDevelop::DUContext * >::iterator it = m_nodeContext.find (item);
   if (it == m_nodeContext.end ())
      return NULL;
   else
      return it->second;
}

KDevelop::RangeInRevision EasyContextBuilder::editorFindRange (Node * fromRange, Node * toRange)
{
   return editor()->findRange (fromRange, toRange);
}

KDevelop::QualifiedIdentifier EasyContextBuilder::identifierForNode (Node * item)
{
   if (item == NULL)
      return KDevelop::QualifiedIdentifier ();

   CmmItem * decl = item->toItem ();
   QString name = QString::fromStdString (cmm_item_name (decl));
   if (name.isEmpty()) name = "???";
   return KDevelop::QualifiedIdentifier (name);
}

/* --------------------------------------------------------------------- */

void EasyContextBuilder::startVisiting (Node * item)
{
   TDeclList * decl_list = dynamic_cast <TDeclList *> (item);
   if (decl_list != NULL)
      visitProject (decl_list);
}

void EasyContextBuilder::visitModule (TModule * item)
{
   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Class, item);
    EasyVisitor::visitModule (item);
   closeContext ();
}

void EasyContextBuilder::visitClass (TClass * item)
{
   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Class, item);
    EasyVisitor::visitClass (item);
   closeContext ();
}

void EasyContextBuilder::visitEnumType (TEnumType * item)
{
   if (item == nullptr) return;

   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Other, item);
   EasyVisitor::visitEnumType (item);
   closeContext ();
}

void EasyContextBuilder::visitVar (TVar * item)
{
   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Other, item);
    EasyVisitor::visitVar (item);
   closeContext ();
}

void EasyContextBuilder::visitFunc (TFunc * item)
{
   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Function, item);
    EasyVisitor::visitFunc (item);
   closeContext ();
}

void EasyContextBuilder::visitCompound (CmmCompoundStat * item)
{
   if (item == nullptr) return;

   openContext (item, editorFindRange (item, item), KDevelop::DUContext::Other, nullptr);
   EasyVisitor::visitCompound (item);
   closeContext ();
}

/* --------------------------------------------------------------------- */

} // end of namespace
