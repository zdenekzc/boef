#ifndef EASY_EDITORINTEGRATOR_H
#define EASY_EDITORINTEGRATOR_H

// #include <language/editor/simplecursor.h>
// #include <language/editor/simplerange.h>
#include <language/duchain/declaration.h>

#include <serialization/indexedstring.h>

#include "node.h"

namespace Easy {

class EasyParseSession;

class EasyEditorIntegrator
{
   public:
      EasyEditorIntegrator (EasyParseSession * session);

      enum Edge
      {
         FrontEdge,
         BackEdge
      };

      KDevelop::CursorInRevision findPosition (Node * node, Edge edge = BackEdge) const;

      KDevelop::RangeInRevision findRange (Node * from, Node * to);
      KDevelop::RangeInRevision findRange (Node * node);

      EasyParseSession * parseSession() const;

      KDevelop::IndexedString currentDocument ();
      void setCurrentDocument (KDevelop::IndexedString name);

   private:
      EasyParseSession * m_session;
      KDevelop::IndexedString m_currentDocument;
};

} // end of namespace

#endif
