/* comp-foreign.cc - the members of a class that the program names and does not declare: found
   among the symbols of the linked libraries (docs/basic-foreign-names.md, step 3).

   Only for the interpreter (cmm.bin --basic; -fno-foreign-symbols turns it off): it calls a
   function of C++ by its symbol, and the libraries the program runs with are loaded in the
   compiler itself (--load).

      class Counter;                          // only the name
      Counter * make_counter ();
      ...
      Counter * c = make_counter ();
      c->add (3);                             // => void add (int p1) [[ name = _ZN7Counter3addEi ]];
      Counter::banner ("done");               // => static void banner (const char * p1) [[ ... ]];

   At the first member asked of such a class the class gets a body (a class of C++ with the
   attribute foreign: its size is not known, so only pointers and references to it can be used)
   with the bases that its type information names (foreign_bases: a class with a virtual
   function has one; the bases get their bodies the same way), and at every member that is not
   found yet the declarations of all the functions of that name (foreign_declaration,
   foreign-symbols.cc) are read into the class, or into the first of its bases that has them. The plan of the calls of C++
   (cpp-common.cc) chooses among them as among the declarations of a header.

   A demangled name has no result type: the functions are declared void - for a call whose
   result is not used. It does not say "static" either: a function asked for as Class::f is
   declared static, one asked for as object.f or pointer->f is a method. */

/* The factory (decided with the user on 2026-12-23, docs/basic-foreign-names.md): a library of
   --load can make the objects of some classes itself and tell their sizes. It exports

      int cm_factory_known (const char * cls)                    1: cm_factory_create makes it
      void * cm_factory_create (const char * cls, void * parent)
      long cm_factory_size (const char * cls)                    > 0: the size of an object
      const char * cm_factory_declarations (const char * cls)    members of the class, as text

   A name that is not declared and that the factory knows is a class (no declaration in the
   program). For a class it makes, new X and new X (parent) are the call of cm_factory_create:
   the program has only pointers to the objects and no size is needed. A class with a size can
   be an object of the program too (QApplication app (argc, argv) - its constructor is a
   function of the factory, given among the declarations). qt-factory.cc is the factory of Qt:
   the classes of QUiLoader whose names start with Q, and the three classes of an application. */

#include "comp.h"
#include "cmm-classes.h"   // foreign_symbols, foreign_declaration, cmm_sw
#include "cpp-common.h"    // find_attr, is_cpp_class, cpp_foreign_class
#include "inf.h"
#include "str.h"
#include "conv.h"

using namespace std;

OPEN_NAMESPACE

static bool foreign_busy = false;   // the text of the declarations is being read

/* the name of the file of the texts read here. With library headers (--lib-headers) it is the
   main file: a text of another file would be a text of a header there (its attributes [[ ]]
   left out, its classes laid out as the classes of a header) */
static string foreign_file ()
{
   return cmm_lib_main != "" ? cmm_lib_main : string ("(symbols)");
}

void * asm_extern_symbol (string name);   // instr-asm.cc: the libraries of --load

typedef int (* FactoryKnown) (const char * cls);
typedef long (* FactorySize) (const char * cls);
typedef const char * (* FactoryText) (const char * cls);

static bool factory_asked = false;
static FactoryKnown factory_known_fn = nullptr;
static FactorySize factory_size_fn = nullptr;
static FactoryText factory_text_fn = nullptr;

static void factory_load ()
{
   if (factory_asked) return;
   factory_asked = true;
   factory_known_fn = (FactoryKnown) asm_extern_symbol ("cm_factory_known");
   factory_size_fn = (FactorySize) asm_extern_symbol ("cm_factory_size");
   factory_text_fn = (FactoryText) asm_extern_symbol ("cm_factory_declarations");
}

static bool factory_known (string name)
{
   factory_load ();
   return factory_known_fn != nullptr && factory_known_fn (name.c_str ()) != 0;
}

static long factory_size (string name)
{
   factory_load ();
   return factory_size_fn == nullptr ? 0 : factory_size_fn (name.c_str ());
}

static string factory_text (string name)
{
   factory_load ();
   const char * t = factory_text_fn == nullptr ? nullptr : factory_text_fn (name.c_str ());
   return t == nullptr ? string ("") : string (t);
}

/* The header named as a class (decided with the user on 2026-12-24, part D2 of
   docs/options-and-classes-plan.md): Qt has a header for every class (QtCore/QTimer), so a
   name that the program did not declare and that the factory does not know is looked for as a
   file in the directories of -isystem, and the header is read at that moment - no #include in
   the program. The same for a need that the factory and the symbols do not answer: a member of
   a class made here (the symbols give no result type, no default values, no overloads by the
   kind of the object), new with more arguments. The class made here then becomes a declaration
   of the class of the header (on_class, comp.cc: foreign_forward). */
static Dictionary <string, bool> foreign_headers_asked;

/* a file that can be read (a directory can be opened, and nothing is read from it; struct stat
   and the function stat are one name for cmm compiling itself) */
bool cmm_readable_file (string name)
{
   FILE * f = fopen (name.c_str (), "r");
   if (f == nullptr) return false;
   bool ok = fgetc (f) != EOF;
   fclose (f);
   return ok;
}

static string foreign_header_file (string name)
{
   if (cmm_lib_main == "" || name == "") return "";
   for (int k = 0; k < cmm_lib_user_dirs && k < cmm_lib_dirs.size (); k ++)
   {
      string file = cmm_lib_dirs.get (k) + name;
      if (cmm_readable_file (file)) return file;
   }
   return "";
}

/* another program in the same process (the IDE: Run Basic): its headers are read again */
void foreign_reset ()
{
   foreign_headers_asked.clear ();
   foreign_busy = false;
}

bool CmmCompiler::foreign_header (string name)
{
   if (foreign_headers_asked.contains (name)) return false;
   string file = foreign_header_file (name);
   if (file == "") return false;
   foreign_headers_asked.store (name, true);
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (header %s)\n", name.c_str (), file.c_str ());
   bool save = foreign_busy;
   foreign_busy = true;
   CmmDeclSect * list = parse_nested_header (file, foreign_file ());
   foreign_busy = save;
   if (list != nullptr) cpp_collect_items_common (list);
   return true;
}

/* a class made here (the attribute foreign) whose header is being read: it is a declaration
   by the name again, the class of the header is its definition */
bool foreign_forward (CmmClass * shell)
{
   if (shell == nullptr || shell->members == nullptr || find_attr (shell->attr, "foreign") == nullptr) return false;
   shell->members = nullptr;
   shell->base_list = nullptr;
   shell->attr = nullptr;
   return true;
}

/* a name that is not declared, or a class declared only by its name: a class of the factory
   gets its body at once (the declaration of an object is lowered before the next statement
   is read - the class must have its destructor by then). nullptr: not such a class */
CmmDecl * CmmCompiler::foreign_name (string name)
{
   if (! cmm_sw.foreign_symbols || foreign_busy || name == "") return nullptr;
   if (! factory_known (name) && factory_size (name) <= 0)
   {
      // the header named as the class - asked for by the program itself, not by another header
      if (tpl_root != nullptr || cmm_lib_file (getTokenFileInx ()) || ! foreign_header (name)) return nullptr;
      return global_scope->item_dict.get (name);
   }
   foreign_busy = true;
   CmmClass * cls = foreign_shell (name, 0);
   foreign_busy = false;
   return cls;
}

/* new X, new X (parent) of a class the factory makes => (X *) cm_factory_create ("X", parent) */
CmmExpr * CmmCompiler::foreign_new (CmmExpr * e)
{
   CmmNewExpr * n = e->toNewExpr ();
   if (n == nullptr || ! cmm_sw.foreign_symbols || foreign_busy || n->place != nullptr) return e;
   CmmClass * cls = new_class (n);
   if (cls == nullptr || cls->item_name == "" || ! factory_known (cls->item_name)) return e;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (cls->item_context != root->global_scope) return e;
   foreign_busy = true;
   if (cls->members == nullptr) cls = foreign_shell (cls->item_name, 0);
   if (cls == nullptr || find_attr (cls->attr, "foreign") == nullptr || attr_value (cls->attr, "size") != "0")
   {
      foreign_busy = false;
      return e;   // a class with a body of its own, or of a known size: new as usual
   }
   int args = 0;
   CmmExpr * arg = nullptr;
   if (n->init_list != nullptr)
      for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
         if (a->toExpr () != nullptr) { args ++; arg = a->toExpr (); }
   if (args > 1)
   {
      foreign_busy = false;
      if (foreign_header (cls->item_name)) return e;   // the constructors of the header
      error ("new " + cls->item_name + " with " + IntToStr (args) + " arguments: the object is made by the factory of a loaded " +
             "library, which takes only the parent (include the header of the class for its constructors)");
   }
   if (root->global_scope->item_dict.get ("cm_factory_create") == nullptr)
      parse_nested ("extern \"C\" void * cm_factory_create (const char * cls, void * parent);\n", foreign_file (), false);
   CmmExpr * made = parse_nested_expr ("cm_factory_create (\"" + cls->item_name + "\", nullptr)", foreign_file ());
   foreign_busy = false;
   CmmCallExpr * call = made == nullptr ? nullptr : made->toCallExpr ();
   if (call == nullptr || call->param_list == nullptr || call->param_list->last == nullptr) return e;
   if (arg != nullptr)
   {
      call->param_list->last->remove ();   // nullptr
      arg->remove ();
      call->param_list->add (arg);
   }
   CmmExpr * result = foreign_cast (n, call);
   return result != nullptr ? result : e;
}

/* the class X is declared (a class named in a declaration that is made here); a name that is
   not declared at all gets class X; */
bool CmmCompiler::foreign_class_known (string name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmDecl * d = root->global_scope->item_dict.get (name);
   if (d == nullptr)
   {
      parse_nested ("class " + name + ";\n", foreign_file (), false);
      d = root->global_scope->item_dict.get (name);
   }
   if (d != nullptr)
      if (CmmTypedef * td = d->toTypedef ())
         if (td->item_type != nullptr && td->item_type->toClass () != nullptr) return true;
   return d != nullptr && d->toClass () != nullptr;
}

/* the class name of the global scope as a class made here: declared only by its name (or not
   at all) and known to the libraries - it gets a body, with the bases its type information
   names (foreign_bases). Given also for a class that is a class of C++ already (a base
   declared by a header or by the plugin of gcc). nullptr: not such a class */
CmmClass * CmmCompiler::foreign_shell (string name, int depth)
{
   if (depth > 20) return nullptr;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmDecl * d = root->global_scope->item_dict.get (name);
   CmmClass * cls = d == nullptr ? nullptr : complete_class (d->toClass ());
   if (d != nullptr && cls == nullptr) return nullptr;   // the name is something else
   if (cls != nullptr && cls->members != nullptr) return is_cpp_class (cls) ? cls : nullptr;
   if (cls != nullptr && cls->template_decl != nullptr) return nullptr;

   Sequence <string> names;
   Sequence <long> offsets;
   int count = foreign_bases (name, names, offsets);
   long size = factory_size (name);
   if (count < 0 && ! foreign_has_members (name) && size <= 0 && ! factory_known (name))
      return nullptr;   // the libraries do not know the name

   string attr = "";
   string list = "";
   for (int i = 0; i < count; i ++)
      if (foreign_shell (names [i], depth + 1) != nullptr)
      {
         attr = attr + ", base (" + names [i] + ", " + LongToStr (offsets [i]) + ")";
         list = list + (list == "" ? " : " : ", ") + "public " + names [i];
      }
   // a class of C++ (the attribute size) made here (foreign); size 0: not known - the factory
   // may tell it, and give members that the symbols do not (a constructor, a result type)
   string size_attr = size > 0 ? LongToStr (size) + ", nontrivial" : string ("0");
   string text = "extern \"C++\"\n{\nclass " + name + " [[ size = " + size_attr + ", align = 8, foreign" + attr + " ]]" + list +
                 "\n{\npublic:\n" + factory_text (name) + "};\n}\n";
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (symbols)\n%s", name.c_str (), text.c_str ());
   parse_nested (text, foreign_file (), false);
   d = root->global_scope->item_dict.get (name);
   cls = d == nullptr ? nullptr : complete_class (d->toClass ());
   if (cls == nullptr || cls->members == nullptr || find_attr (cls->attr, "foreign") == nullptr) return nullptr;
   cpp_foreign_class (cls);
   return cls;
}

/* the name is a class of C++ of a known size that was not made here (a class of an included
   header: QString) - a function that reads a property can give it back by value */
static CmmCompiler * foreign_value_compiler = nullptr;

static bool foreign_value_class (string name)
{
   if (foreign_value_compiler == nullptr) return false;
   CmmDecl * d = foreign_value_compiler->global_scope->item_dict.get (name);
   CmmClass * c = d == nullptr ? nullptr : complete_class (d->toClass ());
   return c != nullptr && c->members != nullptr && is_cpp_class (c) && find_attr (c->attr, "foreign") == nullptr;
}

/* the functions name of the class cls (one made here) from the symbols into the class;
   nothing there: the same for its bases. true: some declaration was added */
bool CmmCompiler::foreign_add (CmmClass * cls, string name, bool is_static, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20) return false;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (find_attr (cls->attr, "foreign") != nullptr && ! cls->item_dict.contains (name))
   {
      Sequence <string> demangled;
      Sequence <string> mangled;
      Sequence <bool> function;
      int count = foreign_symbols (cls->item_name + "::" + name + "(", demangled, mangled, function);
      string text = "";
      Dictionary <string, bool> seen;   // (a symbol defined in two libraries)
      for (int i = 0; i < count; i ++)
      {
         if (! function [i] || seen.contains (mangled [i])) continue;
         seen.store (mangled [i], true);
         Sequence <string> classes;
         Sequence <bool> by_value;
         string why = "";
         foreign_value_compiler = root;
         string line = foreign_declaration (demangled [i], mangled [i], is_static, classes, by_value, why, foreign_value_class);
         bool ok = line != "";
         for (int k = 0; ok && k < classes.size (); k ++)
         {
            if (! foreign_class_known (classes [k])) ok = false;
            else if (by_value [k])
            {
               // an object by value: only a class of C++ of a known size
               CmmDecl * d = root->global_scope->item_dict.get (classes [k]);
               CmmClass * c = d == nullptr ? nullptr : d->toClass ();
               if (c == nullptr || ! is_cpp_class (c) || find_attr (complete_class (c)->attr, "foreign") != nullptr) ok = false;
            }
         }
         if (ok) text = text + "   " + line + "\n";
      }
      if (text != "")
      {
         if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (symbols)\n%s", cls->item_name.c_str (), text.c_str ());
         CmmItemSect * members = parse_nested_members ("public:\n" + text, foreign_file (), cls);
         while (members != nullptr && members->first != nullptr)
         {
            CmmItem * item = members->first;
            item->remove ();
            cls->members->add (item);
         }
         return true;
      }
   }
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr)
            if (foreign_add (convClass (b->from_cls->item_decl), name, is_static, depth + 1)) return true;
   return false;
}

/* the member name of the class scope, which was not found there or in its bases; is_static:
   asked for as Class::name. nullptr: nothing of that name among the symbols (or not a class
   of this kind) */
CmmDecl * CmmCompiler::foreign_member (CmmScope * scope, string name, bool is_static)
{
   if (! cmm_sw.foreign_symbols || foreign_busy || scope == nullptr || name == "") return nullptr;
   CmmClass * cls = scope->toClass ();
   if (cls == nullptr) return nullptr;
   cls = complete_class (cls);
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (cls == nullptr || cls->item_name == "" || cls->template_decl != nullptr || cls->item_context != root->global_scope)
      return nullptr;
   // a class with a body of its own (of the program, of a header, of the plugin of gcc) is complete
   bool made = cls->members != nullptr && find_attr (cls->attr, "foreign") != nullptr;
   if (cls->members != nullptr && ! made) return nullptr;
   if (name == cls->item_name) return nullptr;   // a constructor: an object needs the size of the class
   // a class that a library header declares by its name (class QSysInfo; and its body later in
   // the header, or never): not made here - only a class the factory knows
   if (! made && cmm_lib_main != "" && cmm_lib_file (cls->src_file) && ! factory_known (cls->item_name) && factory_size (cls->item_name) <= 0)
      return nullptr;

   // the header named as the class gives more than the symbols
   if (foreign_header (cls->item_name))
   {
      cls = complete_class (cls);
      if (cls != nullptr && cls->members != nullptr && find_attr (cls->attr, "foreign") == nullptr)
         return searchScope (cls, name);
      made = cls != nullptr && cls->members != nullptr;
   }

   foreign_busy = true;
   CmmDecl * result = nullptr;
   if (! made) cls = foreign_shell (cls->item_name, 0);
   if (cls != nullptr && foreign_add (cls, name, is_static, 0))
      result = searchScope (cls, name);
   foreign_busy = false;
   return result;
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
