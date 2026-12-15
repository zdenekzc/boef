#include "editorintegrator.h"

#include <ktexteditor/document.h>
// #include <ktexteditor/smartrange.h>
// #include <ktexteditor/smartinterface.h>

#include <language/editor/documentrange.h>

#include "node.h"
// #include "textio.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyEditorIntegrator::EasyEditorIntegrator (EasyParseSession * session) :
   m_session (session),
   m_currentDocument ()
{
}

EasyParseSession * EasyEditorIntegrator::parseSession() const
{
   return m_session;
}

KDevelop::IndexedString EasyEditorIntegrator::currentDocument ()
{
   return m_currentDocument;
}

void EasyEditorIntegrator::setCurrentDocument (KDevelop::IndexedString name)
{
   m_currentDocument = name;
}

void EasyEditorIntegrator::setContextOnNode (Node * node, KDevelop::DUContext * context)
{
   m_nodeContext [node] = context;
}

KDevelop::DUContext * EasyEditorIntegrator::contextFromNode (Node * node) const
{
   std::map <Node *, KDevelop::DUContext *>::const_iterator it = m_nodeContext.find (node);
   return it == m_nodeContext.end () ? nullptr : it->second;
}

/* --------------------------------------------------------------------- */

KDevelop::CursorInRevision EasyEditorIntegrator::findPosition (Node * node, Edge edge) const
{
   if (edge == BackEdge)
   {
      // Apparently KTE expects a range to go until _after_ the last character that should be included
      // however the parser calculates endCol as the index _before_ the last included character, so adjust here
      return KDevelop::CursorInRevision (node->src_line+1, node->src_col+1); // !?
   }
   else
   {
      return KDevelop::CursorInRevision (node->src_line, node->src_col+1);
   }
}

KDevelop::RangeInRevision EasyEditorIntegrator::findRange (Node * from, Node * to)
{
   return KDevelop::RangeInRevision (findPosition (from, FrontEdge), findPosition (to, BackEdge));
}

KDevelop::RangeInRevision EasyEditorIntegrator::findRange (Node * node)
{
   return KDevelop::RangeInRevision (findPosition (node, FrontEdge), findPosition (node, BackEdge));
}

/* --------------------------------------------------------------------- */

} // end of namespace
