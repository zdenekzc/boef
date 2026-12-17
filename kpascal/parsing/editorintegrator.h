#ifndef PASCAL_EDITORINTEGRATOR_H
#define PASCAL_EDITORINTEGRATOR_H

// #include <language/editor/simplecursor.h>
// #include <language/editor/simplerange.h>
#include <language/duchain/declaration.h>

#include <serialization/indexedstring.h>

#include <map>

#include "node.h"

namespace Pascal {

class PascalParseSession;

class PascalEditorIntegrator
{
   public:
      PascalEditorIntegrator (PascalParseSession * session);

      enum Edge
      {
         FrontEdge,
         BackEdge
      };

      KDevelop::CursorInRevision findPosition (Node * node, Edge edge = BackEdge) const;

      KDevelop::RangeInRevision findRange (Node * from, Node * to);
      KDevelop::RangeInRevision findRange (Node * node);
      KDevelop::RangeInRevision findContextRange (Node * node, bool extendToEnd);
      void setSourceLines (int lines);

      PascalParseSession * parseSession() const;

      KDevelop::IndexedString currentDocument ();
      void setCurrentDocument (KDevelop::IndexedString name);

      // Declaration, context a use builder sdileji jeden pruchod nad AST.
      void setContextOnNode (Node * node, KDevelop::DUContext * context);
      KDevelop::DUContext * contextFromNode (Node * node) const;

   private:
      PascalParseSession * m_session;
      KDevelop::IndexedString m_currentDocument;
      std::map <Node *, KDevelop::DUContext *> m_nodeContext;
      int m_sourceLines;
};

} // end of namespace

#endif
