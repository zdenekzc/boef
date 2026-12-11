/* qt-comp.h - CmmQtCompiler: Qt owner blocks (properties, signal handlers, placement
   of variables into their owner) for ToQtCpp / ToQtPy (c2cpp-qt.cc, c2py-qt.cc).

   Moved from qview/code-comp.cc (2026-12-03) without the import of Qt classes and the
   editor hooks.  The old version (gibbon qview) took the Qt classes only from QMetaObject
   at run time (qview/qt-import.cc, still used by qview); cmm.bin has no Qt, so the classes
   are C-- declarations from the gcc plugin (make -C gccplugin qt5-widgets) and their Qt
   meta data are attributes: "property (name, read, write)" of a class becomes a property
   variable of the class (prop_read, prop_write), "signal" of a method sets is_signal. */

#ifndef QT_COMP_H
#define QT_COMP_H

#include "comp.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class CmmQtCompiler : public CmmInitCompiler
{
private:
   typedef CmmInitCompiler super;

public:
   CmmQtCompiler () { }

   // Qt meta data from the attributes of C-- declarations (gcc plugin)
   void custom_stop_class (CmmClass * cls) override;
   CmmSimpleDecl * add_property (CmmClass * cls, string name, string read, string write, string index = "");

   void assign_property (CmmBinaryExpr * expr);
   void custom_assign (CmmBinaryExpr * expr) override;
   bool setup_signal (CmmExpr * expr, CmmExpr * left);
   void custom_call (CmmExpr * expr) override;
   string signal_param_type (CmmType * type);
   virtual string signal_overload (CmmSimpleDecl * signal); // qview: from QMetaMethod
   void assign_signal (CmmBinaryExpr * expr);

   CmmSimpleDecl * with_signal (CmmWithStat * stat);
   CmmClass * getClass ();

   bool is_subtype (CmmClass * cls, string name);
   void custom_field (CmmFieldExpr * expr) override;

   void custom_simple_item (CmmSimpleDecl * simple_item) override;
   void other_initialization (CmmSimpleDecl * var);

   CmmClass * get_variable_class (CmmSimpleDecl * var);
   void place_variable (CmmSimpleDecl * var) override;

   // Qt connect
   void custom_open_with_stat (CmmWithStat * stat) override;
   void custom_close_with_stat (CmmWithStat * stat) override;

   void custom_simple_statement (CmmSimpleStat * stat) override;
   void rearrange_variable (CmmSimpleDecl * var);
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // QT_COMP_H
