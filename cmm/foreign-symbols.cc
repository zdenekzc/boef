/* foreign-symbols.cc - the symbols of the libraries that are linked right now, with their
   demangled names (docs/basic-foreign-names.md): the second source of the declarations of a
   class of C++ for the interpreter (cmm.bin --basic), after the meta objects of Qt and before
   the headers. A demangled name gives the class, the name and the types of the parameters of
   a function (not its result).

   The table: the libraries of the process (/proc/self/maps - with those of --load, opened by
   asm_extern_symbol), the dynamic symbols of each file (ELF64, little endian: .dynsym and its
   .dynstr found in the section headers, read by offsets - no <elf.h>, the file is in the
   subset of cmini), demangled by __cxa_demangle of the libstdc++ that is loaded (found by
   its symbol; without it there is no table). Made at the first question: about 0.05 s for
   the 33 libraries behind libQt5Widgets.

   cmm.bin --load LIB --list-symbols PREFIX   prints the symbols whose demangled name starts
                                              with PREFIX (F a function, O an object), under a
                                              function its declaration of C-- and the classes
                                              the declaration names */

#include "cmm-classes.h"
#include "str.h"
#include "conv.h"   // IntToStr
#include "inf.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace std;

void * asm_extern_symbol (string name);   // instr-asm.cc: cminirt, libc, the libraries of --load

OPEN_NAMESPACE

typedef char * (* DemangleFunction) (const char * name, char * buf, unsigned long * len, int * status);

static bool foreign_loaded = false;
static Sequence <string> foreign_demangled;
static Sequence <string> foreign_mangled;
static Sequence <bool> foreign_function;
static int foreign_files = 0;

static unsigned long elf_number (unsigned char * p, int bytes)
{
   unsigned long v = 0;
   for (int i = bytes - 1; i >= 0; i --) v = (v << 8) | p [i];
   return v;
}

/* the dynamic symbols of one file */
static void foreign_file (const char * path, DemangleFunction demangle)
{
   FILE * f = fopen (path, "rb");
   if (f == nullptr) return;
   unsigned char head [64];
   if (fread (head, 1, 64, f) != 64 || head [0] != 127 || head [1] != 'E' || head [2] != 'L' || head [3] != 'F' ||
       head [4] != 2 /* 64 bits */ || head [5] != 1 /* little endian */)
   {
      fclose (f);
      return;
   }
   unsigned long sect_off = elf_number (head + 40, 8);
   unsigned long sect_size = elf_number (head + 58, 2);
   unsigned long sect_count = elf_number (head + 60, 2);
   if (sect_size < 64 || sect_count == 0) { fclose (f); return; }
   unsigned char * sect = (unsigned char *) malloc (sect_size * sect_count);
   fseek (f, (long) sect_off, SEEK_SET);
   if (fread (sect, sect_size, sect_count, f) != sect_count) { free (sect); fclose (f); return; }
   foreign_files ++;
   for (unsigned long i = 0; i < sect_count; i ++)
   {
      unsigned char * s = sect + i * sect_size;
      if (elf_number (s + 4, 4) != 11) continue;   // SHT_DYNSYM
      unsigned long off = elf_number (s + 24, 8);
      unsigned long size = elf_number (s + 32, 8);
      unsigned long link = elf_number (s + 40, 4);
      unsigned long entry = elf_number (s + 56, 8);
      if (link >= sect_count || entry < 24) continue;
      unsigned char * names_sect = sect + link * sect_size;
      unsigned long names_off = elf_number (names_sect + 24, 8);
      unsigned long names_size = elf_number (names_sect + 32, 8);
      unsigned char * syms = (unsigned char *) malloc (size + 1);
      char * names = (char *) malloc (names_size + 1);
      bool ok = true;
      fseek (f, (long) off, SEEK_SET);
      if (fread (syms, 1, size, f) != size) ok = false;
      fseek (f, (long) names_off, SEEK_SET);
      if (fread (names, 1, names_size, f) != names_size) ok = false;
      names [names_size] = 0;
      for (unsigned long k = 0; ok && k + entry <= size; k += entry)
      {
         unsigned char * y = syms + k;
         unsigned long name = elf_number (y, 4);
         int type = y [4] & 15;                       // 1 an object, 2 a function
         unsigned long where = elf_number (y + 6, 2);   // 0: not defined in this file
         if (where == 0 || (type != 1 && type != 2) || name >= names_size) continue;
         const char * m = names + name;
         if (m [0] != '_' || m [1] != 'Z') continue;
         int status = 0;
         char * d = demangle (m, nullptr, nullptr, & status);
         if (d != nullptr && status == 0)
         {
            foreign_demangled.add (string (d));
            foreign_mangled.add (string (m));
            foreign_function.add (type == 2);
         }
         if (d != nullptr) free (d);
      }
      free (syms);
      free (names);
   }
   free (sect);
   fclose (f);
}

static void foreign_load ()
{
   if (foreign_loaded) return;
   foreign_loaded = true;
   // (the first question about a symbol opens the libraries of --load)
   DemangleFunction demangle = (DemangleFunction) asm_extern_symbol ("__cxa_demangle");
   if (demangle == nullptr) return;
   FILE * maps = fopen ("/proc/self/maps", "r");
   if (maps == nullptr) return;
   char line [1024];
   string last = "";
   while (fgets (line, 1024, maps) != nullptr)
   {
      char * p = strchr (line, '/');
      if (p == nullptr) continue;
      int n = (int) strlen (p);
      if (n > 0 && p [n - 1] == '\n') p [n - 1] = 0;
      string path = p;
      if (path == last || path.find (".so") == string::npos) continue;
      last = path;
      foreign_file (p, demangle);
   }
   fclose (maps);
}

/* the symbols whose demangled name starts with prefix (C::f( - the functions f of the class
   C); gives their number */
int foreign_symbols (string prefix, Sequence <string> & demangled, Sequence <string> & mangled, Sequence <bool> & function)
{
   foreign_load ();
   int count = 0;
   int n = (int) prefix.length ();
   for (int i = 0; i < foreign_demangled.size (); i ++)
      if ((int) foreign_demangled [i].length () >= n && foreign_demangled [i].substr (0, n) == prefix)
      {
         demangled.add (foreign_demangled [i]);
         mangled.add (foreign_mangled [i]);
         function.add (foreign_function [i]);
         count ++;
      }
   return count;
}

/* ---------------------------------------------------------------------- */

/* A demangled name as a declaration of C-- (step 2 of docs/basic-foreign-names.md):

      QLabel::setText(QString const&)   _ZN6QLabel7setTextERK7QString
      => void setText (const QString & p1) [[ name = _ZN6QLabel7setTextERK7QString ]];

   the form the plugin of gcc writes for an imported class (qt-wrap.t), with the symbol itself
   in place of a wrapper. A demangled name has no result (the declaration is for a call whose
   result is not used: void) and does not say whether the function is static (the one who asks
   knows how the function is called). */

static bool foreign_ends (string s, string tail)
{
   int n = (int) s.length ();
   int m = (int) tail.length ();
   return n >= m && s.substr (n - m, m) == tail;
}

static string foreign_trim (string s)
{
   int a = 0;
   int b = (int) s.length ();
   while (a < b && s [a] == ' ') a ++;
   while (b > a && s [b - 1] == ' ') b --;
   return s.substr (a, b - a);
}

static bool foreign_identifier (string s)
{
   if (s == "") return false;
   for (int i = 0; i < (int) s.length (); i ++)
   {
      char c = s [i];
      bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (i > 0 && c >= '0' && c <= '9');
      if (! ok) return false;
   }
   return true;
}

/* a type of the language itself: its text in C-- ("" - not one of them) */
static string foreign_basic_type (string t)
{
   if (t == "bool" || t == "char" || t == "signed char" || t == "unsigned char" || t == "short" ||
       t == "unsigned short" || t == "int" || t == "unsigned int" || t == "long" || t == "unsigned long" ||
       t == "long long" || t == "unsigned long long" || t == "float" || t == "double" || t == "void")
      return t;
   if (t == "char16_t") return "unsigned short";
   if (t == "char32_t") return "unsigned int";
   return "";
}

/* is there a symbol of a member of the name (a class has its constructors and methods among
   the symbols, an enumeration has nothing) */
bool foreign_has_members (string name)
{
   foreign_load ();
   string prefix = name + "::";
   int n = (int) prefix.length ();
   for (int i = 0; i < foreign_demangled.size (); i ++)
      if ((int) foreign_demangled [i].length () >= n && foreign_demangled [i].substr (0, n) == prefix)
         return true;
   return false;
}

/* the type of a parameter: from the demangled text (char const*, QString const&, QWidget*,
   QFlags<Qt::WindowType>, Qt::TextFormat) to the text of C-- (const char *, const QString &,
   QWidget *, int, int). A class the type names is added to classes, with by_value when an
   object of it is passed by value (its size is needed then). "" and why: not written. */
static string foreign_type (string t, Sequence <string> & classes, Sequence <bool> & by_value, string & why)
{
   string suffix = "";
   t = foreign_trim (t);
   bool more = true;
   while (more)
   {
      t = foreign_trim (t);
      if (foreign_ends (t, "&&")) { why = "a reference to a temporary: " + t; return ""; }
      if (foreign_ends (t, "*")) { suffix = " *" + suffix; t = t.substr (0, t.length () - 1); }
      else if (foreign_ends (t, "&")) { suffix = " &" + suffix; t = t.substr (0, t.length () - 1); }
      else if (foreign_ends (t, "* const")) { suffix = " const" + suffix; t = t.substr (0, t.length () - 6); }
      else more = false;
   }
   bool is_const = false;
   if (foreign_ends (t, " const")) { is_const = true; t = foreign_trim (t.substr (0, t.length () - 6)); }
   if (t.find ("(") != string::npos || t.find ("[") != string::npos || t.find (" volatile") != string::npos)
   {
      why = "the type " + t;
      return "";
   }
   string base = foreign_basic_type (t);
   if (base == "")
   {
      if (t.find ("<") != string::npos)
      {
         // QFlags <E> by value is its int; another instance of a template is not written
         if (t.substr (0, 7) == "QFlags<" && suffix == "") base = "int";
         else { why = "an instance of a template: " + t; return ""; }
      }
      else if (suffix == "" && ! foreign_has_members (t))
      {
         // by value and nothing of it among the symbols: taken for an enumeration
         // (Qt::TextFormat, QtMsgType). A class whose members are all inline (QPoint) is not
         // told from one - the headers know (the third source)
         base = "int";
      }
      else if (foreign_identifier (t))
      {
         base = t;
         bool known = false;
         for (int i = 0; i < classes.size (); i ++)
            if (classes [i] == t)
            {
               known = true;
               if (suffix == "") by_value [i] = true;
            }
         if (! known)
         {
            classes.add (t);
            by_value.add (suffix == "");
         }
      }
      else { why = "a class inside of a class or a namespace: " + t; return ""; }
   }
   if (base == "void" && suffix == "") { why = "the type void"; return ""; }
   return string (is_const ? "const " : "") + base + suffix;
}

/* The result of a function that reads a property of a class of Qt - the first source of the
   plan, the meta object (C::staticMetaObject, an object of the library; asked through the
   functions of QtCore, found by their symbols - the same in Qt 4, 5 and 6):

      QMetaObject::indexOfProperty (name)   the property of the class or of its bases
      QMetaObject::property (index)         a QMetaProperty, an object of 32 bytes given back
                                            through a hidden first argument
      QMetaProperty::typeName ()            "bool", "int", "QString", "Qt::Alignment"

   The meta object does not name the function that reads a property; by the custom of Qt it
   is the name of the property (text, indent), or isName / hasName for a bool (checked =>
   isChecked). Given: the name of the type as the meta object writes it, "" - no property. */
typedef int (* MetaIndexFunction) (void * meta, const char * name);
typedef void (* MetaPropertyFunction) (void * result, void * meta, int index);
typedef const char * (* MetaTypeNameFunction) (void * property);

static string foreign_property_type (string cls, string name)
{
   void * meta = asm_extern_symbol ("_ZN" + IntToStr ((int) cls.length ()) + cls + "16staticMetaObjectE");
   if (meta == nullptr) return "";
   MetaIndexFunction index = (MetaIndexFunction) asm_extern_symbol ("_ZNK11QMetaObject15indexOfPropertyEPKc");
   MetaPropertyFunction property = (MetaPropertyFunction) asm_extern_symbol ("_ZNK11QMetaObject8propertyEi");
   MetaTypeNameFunction type_name = (MetaTypeNameFunction) asm_extern_symbol ("_ZNK13QMetaProperty8typeNameEv");
   if (index == nullptr || property == nullptr || type_name == nullptr) return "";
   int i = index (meta, name.c_str ());
   if (i < 0) return "";
   char buf [256];
   memset (buf, 0, 256);
   property (buf, meta, i);
   const char * t = type_name (buf);
   if (t == nullptr) return "";
   return string (t);
}

static string foreign_getter_type (string cls, string fn)
{
   string t = foreign_property_type (cls, fn);
   if (t != "") return t;
   // isChecked, hasFocus: the bool property checked, focus
   int skip = 0;
   if (fn.substr (0, 2) == "is") skip = 2;
   else if (fn.substr (0, 3) == "has") skip = 3;
   if (skip > 0 && (int) fn.length () > skip && fn [skip] >= 'A' && fn [skip] <= 'Z')
   {
      string name = fn.substr (skip);
      name [0] = (char) (name [0] - 'A' + 'a');
      t = foreign_property_type (cls, name);
      if (t == "bool") return t;
   }
   return "";
}

/* the declaration for a symbol; is_static - a function called without an object.
   "" and why: there is none (an operator, a type that is not written, a variant of a
   constructor that is not the one for a whole object) */
string foreign_declaration (string demangled, string mangled, bool is_static,
                            Sequence <string> & classes, Sequence <bool> & by_value, string & why,
                            bool (* value_class) (string))
{
   why = "";
   if (demangled.find ("operator") != string::npos) { why = "an operator"; return ""; }
   int open = (int) demangled.find ("(");
   int close = (int) demangled.rfind (")");
   if (open <= 0 || close < open) { why = "not a function"; return ""; }
   string name = demangled.substr (0, open);
   string params = demangled.substr (open + 1, close - open - 1);
   string tail = foreign_trim (demangled.substr (close + 1));
   if (tail != "" && tail != "const") { why = "the function is " + tail; return ""; }
   if (name.find ("<") != string::npos || name.find (" ") != string::npos) { why = "a template"; return ""; }

   // the class and the name of the function; the start of the symbol of a member (_ZN6QLabel...)
   string cls = "";
   string fn = name;
   string start = tail == "const" ? "_ZNK" : "_ZN";
   int from = 0;
   bool more = true;
   while (more)
   {
      int sep = (int) name.find ("::", from);
      if (sep < 0) more = false;
      else
      {
         cls = name.substr (from, sep - from);
         start = start + IntToStr (sep - from) + cls;
         from = sep + 2;
      }
   }
   fn = name.substr (from);
   bool ctor = cls != "" && fn == cls;
   bool dtor = cls != "" && fn == "~" + cls;
   if (ctor || dtor)
   {
      // C1 / D1: the constructor / destructor of a whole object (C2, D2: of a base; D0: with delete)
      string variant = start + (ctor ? "C1E" : "D1E");
      if (mangled.substr (0, variant.length ()) != variant) { why = "a variant of a constructor or destructor"; return ""; }
   }
   else if (! foreign_identifier (fn)) { why = "the name " + fn; return ""; }

   // the parameters: split at the commas outside of < > and ( )
   string list = "";
   int count = 0;
   int depth = 0;
   string item = "";
   for (int i = 0; i <= (int) params.length (); i ++)
   {
      char c = i < (int) params.length () ? params [i] : ',';
      if (c == '<' || c == '(') depth ++;
      if (c == '>' || c == ')') depth --;
      if (c == ',' && depth == 0)
      {
         item = foreign_trim (item);
         if (item == "...") { why = "a function with ..."; return ""; }
         if (item != "")
         {
            string t = foreign_type (item, classes, by_value, why);
            if (t == "") return "";
            count ++;
            list = list + (count > 1 ? ", " : "") + t + " p" + IntToStr (count);
         }
         item = "";
      }
      else
         item += c;
   }

   // the result: of a function that reads a property of Qt from the meta object of the class
   // (a number, an enumeration, a pointer; an object by value when the caller says, by
   // value_class, that the name is a class with a known size - QString of an included header),
   // otherwise not known - void and the attribute procedure: the function can only be called
   // as a statement
   string result = "";
   if (! ctor && ! dtor && ! is_static && count == 0 && tail == "const" && cls != "" && from == (int) cls.length () + 2)
   {
      string meta = foreign_getter_type (cls, fn);
      // (the names of the numbers in Qt)
      if (meta == "uint") meta = "unsigned int";
      else if (meta == "ushort") meta = "unsigned short";
      else if (meta == "ulong") meta = "unsigned long";
      else if (meta == "uchar") meta = "unsigned char";
      else if (meta == "qreal") meta = "double";
      else if (meta == "qlonglong") meta = "long long";
      else if (meta == "qulonglong") meta = "unsigned long long";
      // a plain name by value that is not a number is a class (QPoint has no member among the
      // symbols and would be taken for an enumeration): only Scope::Name is one (Qt::Alignment)
      if (meta != "" && foreign_basic_type (meta) == "" && ! foreign_ends (meta, "*") && meta.find ("::") == string::npos)
      {
         if (meta.find (" ") == string::npos && meta.find ("<") == string::npos && value_class != nullptr && value_class (meta))
         {
            result = meta;
            classes.add (meta);
            by_value.add (true);
         }
         meta = "";
      }
      if (meta != "")
      {
         Sequence <string> result_classes;
         Sequence <bool> result_by_value;
         string result_why = "";
         result = foreign_type (meta, result_classes, result_by_value, result_why);
         for (int k = 0; k < result_classes.size (); k ++)
         {
            if (result_by_value [k]) result = "";
            else if (result != "") { classes.add (result_classes [k]); by_value.add (false); }
         }
      }
   }

   string text = "";
   if (ctor || dtor) text = fn;
   else text = string (is_static ? "static " : "") + (result != "" ? result : string ("void")) + " " + fn;
   text = text + " (" + list + ")";
   if (tail == "const") text = text + " const";
   return text + " [[ name = " + mangled + (ctor || dtor || result != "" ? "" : ", procedure") + " ]];";
}

/* ---------------------------------------------------------------------- */

/* The bases of a class, from its type information (the object _ZTI<length><name>, which a
   class with a virtual function has in its library; the Itanium ABI):

      __class_type_info        { vptr; name }                         no base
      __si_class_type_info     { vptr; name; base }                   one public base at 0
      __vmi_class_type_info    { vptr; name; flags; count; { base; offset_flags } [count] }
                                                                      offset = offset_flags >> 8,
                                                                      bit 0 virtual, bit 1 public

   the kind is told by the vptr (the virtual tables of the three classes are symbols of
   libstdc++). Given: the names and offsets of the public bases that are not virtual and are
   classes of the global scope. -1: the class has no type information. */
static string foreign_type_name (void * info)
{
   // (the name of a type information: <length><name> for a class of the global scope)
   void * * p = (void * *) info;
   const char * s = (const char *) p [1];
   if (s == nullptr) return "";
   int n = 0;
   int i = 0;
   while (s [i] >= '0' && s [i] <= '9') { n = n * 10 + (s [i] - '0'); i ++; }
   string name = s + i;
   if (i == 0 || (int) name.length () != n || ! foreign_identifier (name)) return "";
   return name;
}

int foreign_bases (string cls, Sequence <string> & names, Sequence <long> & offsets)
{
   void * info = asm_extern_symbol ("_ZTI" + IntToStr ((int) cls.length ()) + cls);
   if (info == nullptr) return -1;
   void * one = asm_extern_symbol ("_ZTVN10__cxxabiv120__si_class_type_infoE");
   void * more = asm_extern_symbol ("_ZTVN10__cxxabiv121__vmi_class_type_infoE");
   void * * p = (void * *) info;
   char * vptr = (char *) p [0];
   if (one != nullptr && vptr == (char *) one + 16)
   {
      string name = foreign_type_name (p [2]);
      if (name != "") { names.add (name); offsets.add (0); }
   }
   else if (more != nullptr && vptr == (char *) more + 16)
   {
      unsigned int * u = (unsigned int *) info;
      int count = (int) u [5];
      for (int i = 0; i < count && i < 100; i ++)
      {
         long flags = (long) p [4 + 2 * i];
         string name = foreign_type_name (p [3 + 2 * i]);
         bool is_virtual = (flags & 1) != 0;
         bool is_public = (flags & 2) != 0;
         if (name != "" && is_public && ! is_virtual) { names.add (name); offsets.add (flags >> 8); }
      }
   }
   return names.size ();
}

/* delete of an object of a class with a virtual function whose declaration is not known (a
   class found among the symbols, comp-foreign.cc): the virtual table of the object names its
   own class - the type information is the entry before the first function, and before that
   the distance to the start of the whole object (the Itanium ABI) - and the destructor that
   also frees the object is the symbol _ZN<class>D0Ev of that class.
   nullptr: no such symbol (not deleted); otherwise the function, and the start of the object */
void * foreign_deleter (char * obj, char * & whole)
{
   whole = obj;
   if (obj == nullptr) return nullptr;
   void * * * place = (void * * *) obj;
   void * * table = place [0];
   if (table == nullptr) return nullptr;
   long top = (long) table [-2];
   void * * info = (void * *) table [-1];
   if (info == nullptr) return nullptr;
   const char * name = (const char *) info [1];
   if (name == nullptr || name [0] < '0' || name [0] > '9') return nullptr;   // (a class of the global scope)
   whole = obj + top;
   return asm_extern_symbol ("_ZN" + string (name) + "D0Ev");
}

/* --list-symbols PREFIX */
void foreign_symbols_print (string prefix)
{
   Sequence <string> demangled;
   Sequence <string> mangled;
   Sequence <bool> function;
   int count = foreign_symbols (prefix, demangled, mangled, function);
   for (int i = 0; i < count; i ++)
   {
      printf ("%s  %s  %s\n", function [i] ? "F" : "O", demangled [i].c_str (), mangled [i].c_str ());
      if (function [i])
      {
         // the declaration of C-- for the symbol (as a method: the name does not say "static")
         Sequence <string> classes;
         Sequence <bool> by_value;
         string why = "";
         string text = foreign_declaration (demangled [i], mangled [i], false, classes, by_value, why);
         if (text != "") printf ("   %s\n", text.c_str ());
         else printf ("   no declaration: %s\n", why.c_str ());
         for (int k = 0; k < classes.size (); k ++)
            printf ("   class %s%s\n", classes [k].c_str (), by_value [k] ? " (by value)" : "");
      }
   }
   printf ("%d of %d symbols in %d libraries\n", count, foreign_demangled.size (), foreign_files);
   // PREFIX is the name of a class with a type information: its bases
   if (foreign_identifier (prefix))
   {
      Sequence <string> names;
      Sequence <long> offsets;
      int n = foreign_bases (prefix, names, offsets);
      for (int i = 0; i < n; i ++)
         printf ("base %s at %ld\n", names [i].c_str (), offsets [i]);
   }
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
