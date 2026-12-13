
/* code-comp.h */

#ifndef CODE_COMP_H
#define CODE_COMP_H

#include "qt-comp.h"   // ../cmm: CmmQtCompiler (Qt owner blocks)

#ifdef USE_QT_IMPORT
   #include <QMetaMethod>
   #include <QMetaProperty>
#endif

#ifdef USE_CLANG_IMPORT
namespace clang
{
   class Decl;
   class Stmt;
   class DeclContext;
   class SourceManager;
   class TranslationUnitDecl;
   // class ASTUnit;
}
#endif

#ifdef USE_LLDB_IMPORT
   #include "lldb/API/LLDB.h"
#endif

OPEN_NAMESPACE

typedef CmmBasic_kind CmmKind;

/* --------------------------------------------------------------------- */

#ifdef USE_LLDB_IMPORT
class LldbInfo
{
public:
       lldb::SBType lldb_type;
       lldb::SBTypeMember lldb_field;
       lldb::SBTypeMemberFunction lldb_method;
};
#endif

/* --------------------------------------------------------------------- */

#ifdef USE_QT_IMPORT
class QtInfo
{
public:
       const QMetaObject * qt_class;
       QMetaProperty qt_property;
       QMetaMethod qt_method;
};
#endif

/* --------------------------------------------------------------------- */

/* CmmImportCompiler: the Qt owner blocks of CmmQtCompiler (../cmm/qt-comp.cc), the editor
   hooks and the import of foreign classes (Qt from QMetaObject - qt-import.cc, clang, lldb) */

class CmmImportCompiler : public CmmQtCompiler
{
private:
   typedef CmmQtCompiler super;

public:
   CmmScope * unknown_scope;
   CmmScope * extra_scope;
   CmmScope * clang_scope;
   CmmScope * libclang_scope;
   CmmScope * foreign_scope;
   CmmScope * used_scope;

public:
   CmmImportCompiler ();

   // void setImportScope (CmmScope *);

   CmmNamespace * addNamespace (string name);

   CmmClass * addClass (string name);
   void addBaseClass (CmmClass * cls, CmmClass * base_cls);

   CmmSimpleDecl * addFunction (string name);
   void addResult (CmmSimpleDecl * func, CmmType * type);
   void addParameter (CmmSimpleDecl * func, CmmType * type, string name = "");

   CmmSimpleDecl * addVariable (string name, CmmType * type);

   CmmEnum * addEnumType (string name);
   CmmEnumItem * addEnumItem (CmmEnum * enum_type, string name);

   CmmTypedef * addTypedef (string name, CmmType * type);

   CmmType * addType (string name);
   CmmPointerDeclarator * addPointerType (CmmType * from);
   CmmType * addReferenceType (CmmType * from);
   CmmType * addFunctionType (CmmType * from);
   CmmType * addArrayType (CmmType * from);

   CmmScope * top_scope () { return display.top (); }

public:
   void selectColor (CmmDecl * decl, string color_table = "") override;
   void selectIcon (CmmDecl * decl, string icon_name) override;

   void markDefn (CmmDecl * decl) override;
   void markUsage (CmmBasic * item, CmmDecl * decl) override;
   void markOutline (CmmDecl * decl) override;
   void markTooltip (CmmDecl * decl, string text) override;
   void markOwner (CmmDecl * decl) override;

   void openCompletion (CmmDecl * decl, bool outside = false) override;
   void closeCompletion (CmmDecl * decl, bool outside = false) override;

   void openRegion (CmmDecl * decl) override;
   void closeRegion () override;

   CmmScope * setup_scope (string name);
   CmmScope * registerInnerScope (CmmScope *top, string name);

   void enter_unknown (CmmScope * top, string name, CmmName * qual_name);

// private :
//    CmmScope * import_scope;

#ifdef USE_CLANG_IMPORT
private:
   Dictionary < clang::Decl *, CmmDecl * > clang_declarations;

   void getLocation (CmmBasic * target, clang::Decl * D);
   void storeUsage (clang::Decl * D);
   void scanStatement (clang::Stmt * stat);
   void scanDeclContext (clang::DeclContext * decl_context);
   void scanDecl (clang::Decl * D);

public:
   clang::SourceManager * source_manager;
   clang::TranslationUnitDecl * translation_unit;
   void import_clang_classes (vector <string> options);
#endif // USE_CLANG_IMPORT

#ifdef USE_LIBCLANG_IMPORT
public:
   void import_libclang_classes (string file_name, vector <string> options);
#endif // USE_LIBCLANG_IMPORT

#ifdef USE_LLDB_IMPORT
public:
   void import_lldb_classes (string file_name);
#endif // USE_LLDB_IMPORT

public:
#ifdef USE_QT_IMPORT
   void foreign_qt_class (QObject * obj);
   void foreign_qt_obj (const QMetaObject * cls);
   void foreign_qt_object (const QMetaObject * cls);
   void foreign_qt_read (CmmClass * cls_decl, CmmSimpleDecl * var);
   void foreign_qt_write (CmmClass * cls_decl, CmmSimpleDecl * var);
   void foreign_qt_property (CmmClass * cls_decl, QMetaProperty prop);
   string signal_overload (CmmSimpleDecl * signal) override;
   void foreign_qt_function (CmmClass * cls_decl, QMetaMethod method);

   void foreign_qt_type (QObject * obj);
   void foreign_qt_type_by_name (string type_name);
   void foreign_qt_action_property (string prop_name);
   void foreign_qt_tree_item_property (string prop_name);
   void foreign_qt_component (QObject * obj);
   void foreign_qt_components ();
   void foreign_qt_classes ();
#endif // USE_QT_IMPORT

};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // CODE_COMP_H
