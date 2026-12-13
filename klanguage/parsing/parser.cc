#include "parser.h"

#include "cmm_ide_parser.h"
#include "inf.h"

#include <language/editor/documentrange.h>

#include <csetjmp>
#include <cstring>

#include "note.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyParser::EasyParser()
{
}

const QList <KDevelop::ProblemPointer> & EasyParser::problems() const
{
   return m_problems;
}

void EasyParser::addProblem(const KDevelop::ProblemPointer & problem)
{
   m_problems.append (problem);
}

/* --------------------------------------------------------------------- */

Node * EasyParser::parse (const QString& contents, const KDevelop::IndexedString& document)
{
    note_open ("EasyParser::parse (cmm.g)");

   CmmItemSect * decl_list = NULL;

   /* chyby parseru (utils/envio) konci longjmp - v IDE nesmi ukoncit
      proces; ulozime a obnovime pripadny vnejsi bod navratu */
   jmp_buf saved_jump;
   memcpy (saved_jump, error_jump, sizeof (jmp_buf));
   bool saved_ready = error_jump_ready;

   error_jump_ready = true;
   if (setjmp (error_jump) == 0)
   {
      EasyCmmParser * parser = new EasyCmmParser;
      parser->openString (contents.toStdString ());
      parser->getToken ();
      decl_list = parser->parse_declaration_list ();
      parser->checkEnd ();
      parser->close ();

      /* AST uzly jsou na halde nezavisle na parseru; rozsahy (CmmScope)
         zustavaji kvuli item_context, proto je parser ponechan (maly leak
         na jeden parse, stejne jako u puvodniho parseru) */
      (void) parser;
   }
   else
   {
      KDevelop::ProblemPointer problem (new KDevelop::Problem ());
      problem->setSource (KDevelop::IProblem::Parser);
      problem->setSeverity (KDevelop::IProblem::Error);
      problem->setDescription (QString::fromStdString (last_error_msg));
      problem->setFinalLocation (KDevelop::DocumentRange (document,
         KTextEditor::Range (last_error_line, last_error_column,
                             last_error_line, last_error_column + 1)));
      addProblem (problem);

      /* prazdny AST, aby se dal postavit (prazdny) DUContext */
      decl_list = new CmmItemSect;
      decl_list->kind = itemSect;
      decl_list->src_line = last_error_line;
      decl_list->src_col = last_error_column;
   }

   memcpy (error_jump, saved_jump, sizeof (jmp_buf));
   error_jump_ready = saved_ready;

   note_close ();
   return decl_list;
}

/* --------------------------------------------------------------------- */

} // end of namespace
