#include "editorintegrator.h"

#include <ktexteditor/document.h>
// #include <ktexteditor/smartrange.h>
// #include <ktexteditor/smartinterface.h>

#include <language/editor/documentrange.h>

#include "node.h"
// #include "textio.h"

namespace Pascal {

/* --------------------------------------------------------------------- */

PascalEditorIntegrator::PascalEditorIntegrator (PascalParseSession * session) :
   m_session (session),
   m_currentDocument (),
   m_sourceLines (1)
{
}

PascalParseSession * PascalEditorIntegrator::parseSession() const
{
   return m_session;
}

KDevelop::IndexedString PascalEditorIntegrator::currentDocument ()
{
   return m_currentDocument;
}

void PascalEditorIntegrator::setCurrentDocument (KDevelop::IndexedString name)
{
   m_currentDocument = name;
}

void PascalEditorIntegrator::setContextOnNode (Node * node, KDevelop::DUContext * context)
{
   m_nodeContext [node] = context;
}

KDevelop::DUContext * PascalEditorIntegrator::contextFromNode (Node * node) const
{
   std::map <Node *, KDevelop::DUContext *>::const_iterator it = m_nodeContext.find (node);
   return it == m_nodeContext.end () ? nullptr : it->second;
}

/* --------------------------------------------------------------------- */

KDevelop::CursorInRevision PascalEditorIntegrator::findPosition (Node * node, Edge edge) const
{
   if (edge == BackEdge)
   {
      // Apparently KTE expects a range to go until _after_ the last character that should be included
      // however the parser calculates endCol as the index _before_ the last included character, so adjust here
      return KDevelop::CursorInRevision (qMax (0, node->src_line - 1), node->src_col);
   }
   else
   {
      return KDevelop::CursorInRevision (qMax (0, node->src_line - 1), qMax (0, node->src_col - 1));
   }
}

KDevelop::RangeInRevision PascalEditorIntegrator::findRange (Node * from, Node * to)
{
   return KDevelop::RangeInRevision (findPosition (from, FrontEdge), findPosition (to, BackEdge));
}

KDevelop::RangeInRevision PascalEditorIntegrator::findRange (Node * node)
{
   return KDevelop::RangeInRevision (findPosition (node, FrontEdge), findPosition (node, BackEdge));
}

KDevelop::RangeInRevision PascalEditorIntegrator::findContextRange (Node * node, bool extendToEnd)
{
   if (! extendToEnd) return findRange (node);
   return KDevelop::RangeInRevision (findPosition (node, FrontEdge),
                                     KDevelop::CursorInRevision (m_sourceLines, 0));
}

void PascalEditorIntegrator::setSourceLines (int lines)
{
   m_sourceLines = qMax (1, lines);
}

/* --------------------------------------------------------------------- */

} // end of namespace
