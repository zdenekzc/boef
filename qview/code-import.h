#ifndef CODE_IMPORT_H
#define CODE_IMPORT_H

#include "code-comp.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class CodeImport : public CmmImportCompiler
{
public :
    void custom_unknown_name (CmmSimpleName * simple_name, CmmDecl * & result_decl) override;
    void on_initializer (CmmSimpleDecl * simple_decl) override;
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // CODE_IMPORT_H
