/* cpp-lib.h - C++ classes and functions of library headers (cmm.bin -isystem): symbols
   by the Itanium C++ ABI computed from the declarations (cpp-lib.cc) */

#ifndef CPP_LIB_H
#define CPP_LIB_H

#include "comp.h"
#include "cmm-classes.h"

OPEN_NAMESPACE

extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_inline;      // function with a body in the header (comp.cc)
extern Dictionary <CmmSimpleDecl *, int> cmm_lib_special;      // = delete (1), = default (2), = 0 (3) (comp.cc)
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_friend;      // friend function declared in a class
extern Dictionary <string, bool> cmm_lib_star_names;           // struct { ... } * p; - place of p ("file:line:col", comp.cc)
extern Dictionary <CmmClass *, bool> cmm_lib_alignas;           // class with alignas (...) inside: layout not known (comp.cc)
// attributes of gcc after } of a class (comp.cc raw_token; a source of C: -imacros with
// #define __attribute__(x) __cm_attribute__ x): members without padding, alignment of the class
extern Dictionary <CmmExpr *, bool> cmm_elvis;   // a ?: b of GNU: a ? nullptr : b in the tree, the generator gives a when it is not zero
extern Dictionary <CmmInitItem *, string> cmm_init_field;   // value of .name = value in a list => the name of the member
extern Dictionary <CmmClass *, bool> cmm_class_packed;
// __redirect (symbol, truename) of the headers of ToaruOS (gcc: T symbol __asm__ ("truename")): the
// function symbol of the source has the name truename for the linker (readdir is readdir64)
extern Dictionary <string, string> cmm_symbol_redirect;
string cmm_linker_name (string name);
extern Dictionary <string, bool> cmm_weak_names;   // functions defined with __attribute__ ((weak)): a weak symbol
extern Dictionary <string, bool> cmm_ctor_names;   // ... with ((constructor)): called before main (.init_array)
extern Dictionary <string, long> cmm_var_aligned;   // a global variable with __attribute__ ((aligned (N))): its name => N
extern Dictionary <CmmClass *, long> cmm_class_aligned;
/* --lib-headers: functions of the headers that have no symbol in any library (static inline
   functions, function templates) keep their bodies and are compiled where they are used */
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_kept;       // header function with its body (comp.cc)
extern Sequence <CmmSimpleDecl *> cpp_late_functions;         // kept header functions found needed while the code is generated (cpp-common.cc)
extern Dictionary <string, CmmClass *> cpp_lib_implicit_ctor;   // symbol of an implicit default constructor => class (cpp-common.cc)
extern Sequence <CmmSimpleDecl *> cmm_lib_lazy_functions;       // functions of namespaces of headers with bodies read on demand (comp.cc)
extern Sequence <CmmSimpleDecl *> cmm_lib_wanted;               // functions of headers selected by calls and operators of code (comp.cc)
extern Dictionary <CmmSimpleDecl *, Sequence <string> *> cmm_lib_tpl_bodies;   // method of a class template => tokens of its body (comp.cc)
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_tpl_raw_free;   // function template (not a method) with such a body: its body in the tree is empty
extern Dictionary <string, CmmClass *> cmm_lib_typeinfo_specs;   // "QString" => template <> class QTypeInfo <QString> (comp.cc)
extern Dictionary <CmmClass *, string> cmm_lib_typeinfo_arg;     // the specialization => "QString"
int cpp_lib_typeinfo (CmmExpr * e, long long & value);   // QTypeInfo <T>::name: 0 not such a name, 1 the value, 2 not known (cpp-common.cc)
extern Sequence <CmmClass *> cmm_lib_inst_classes;   // instances of class templates of headers (comp.cc)
CmmSimpleDecl * cpp_lib_key_function (CmmClass * cls);    // first virtual method that is not inline and not pure (nullptr: none)
CmmSimpleDecl * cmm_lib_optional_function (string symbol);   // instance of a function template not compiled yet (comp.cc)
void cmm_lib_force (CmmSimpleDecl * f);                       // a kept header function is used by code (operators have no name)
bool cmm_lib_instance (CmmSimpleDecl * f);                    // instance of a function template of a header (made for a call)
bool cmm_lib_optional (CmmSimpleDecl * f);                    // instance made for a request that need not be used, not asked for by code yet
bool cmm_lib_needed (CmmSimpleDecl * f);                      // kept and used from the main file (directly or not)
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_c_linkage;
extern string cmm_sys_include;   // directory of the built-in headers (stdio.h, string.h): functions of C   // declared in extern "C" (comp.cc)

/* instance of a class template of a library header => the name with the arguments that made it */
extern Dictionary <CmmClass *, bool> cmm_lib_named_member;   // class of a member struct { ... } name;
extern Dictionary <CmmClass *, CmmTemplateName *> cmm_lib_inst_name;
extern Dictionary <string, CmmClass *> cpp_lib_implicit_copy;   // symbol of an implicit copy constructor => class
extern Dictionary <string, CmmClass *> cpp_lib_implicit_assign; // symbol of an implicit copy assignment operator => class
extern Dictionary <CmmClass *, bool> cmm_lib_defaulted_ctor;
bool cpp_lib_defaulted_ctor (CmmClass * cls);   // T () = default; of the class or of its template
extern Dictionary <CmmDecl *, string> cmm_lib_inline_ns;   // classes of an inline namespace of a header
extern Dictionary <string, CmmTypedef *> cmm_lib_default_types;   // default values that are types
extern Dictionary <CmmClass *, string> cmm_lib_inst_defaults;   // arguments from the defaults (texts, "\t")

string cpp_lib_known_typedef (string name);   // quintptr => "y" (code of the builtin type), "" = not known
int cpp_lib_special (CmmSimpleDecl * f);    // = delete (1), = default (2), = 0 (3), 0 = none

/* layout of an object of a class of a library header (Itanium C++ ABI) */
enum LibLayoutState { LL_OK, LL_FAILED };

class LibLayout
{
public:
   LibLayoutState state;
   string why;                // LL_FAILED: what could not be computed
   bool incomplete = false;   // LL_FAILED because a base is only declared yet (computed again later)
   long size;                 // sizeof
   long align;
   long dsize;                // data size (without tail padding; a derived class continues here)
   bool polymorphic;          // vptr at offset 0
   bool pod;                  // POD for the purpose of layout (tail padding is not reused)
   bool nontrivial;           // non-trivial copy constructor or destructor (ABI: passed by reference)
   bool empty;
   bool is_union;
   Sequence <CmmClass *> bases;
   Sequence <long> base_offsets;
   // virtual bases (of the class and of its bases, each once): at the end of the complete object.
   // As a base of another class the object is only its non-virtual part (nvsize bytes).
   Sequence <CmmClass *> vbases;
   Sequence <long> vbase_offsets;
   long nvsize = -1;          // data size of the non-virtual part (-1: no virtual bases, dsize)
   Dictionary <CmmSimpleDecl *, long> field_offsets;   // members (a bit field: -1)
   Dictionary <CmmClass *, long> anon_offsets;         // anonymous unions and structs that are members
   Dictionary <CmmSimpleDecl *, long> bit_starts;      // bit fields: first bit (from the start of the object)
   Dictionary <CmmSimpleDecl *, long> bit_widths;      // bit fields: number of bits
   Dictionary <CmmSimpleDecl *, long> bit_units;       // bit fields: size of the declared type (bytes)
   LibLayout () : state (LL_FAILED), why (""), size (0), align (1), dsize (0), polymorphic (false), pod (true),
                  nontrivial (false), empty (true), is_union (false) { }
};

LibLayout * cpp_lib_layout (CmmClass * cls);   // nullptr = the class has no definition
string cpp_lib_var_symbol (CmmDecl * decl);    // symbol of a variable of a namespace of a library header
/* offset of a base that is (in) a virtual base of the class of an object: CPP_VBASE + the offset
   inside the virtual base; the generator adds the offset of the virtual base kept in the
   virtual table of the object (cpp_base_offset, cpp-common.cc) */
const long CPP_VBASE = 1L << 40;
string cpp_lib_signature (CmmSimpleDecl * f);        // name, parameter types, const (overriding)
long cpp_lib_vindex (CmmSimpleDecl * f);             // index in the virtual table of its class, -1 = not virtual
long cpp_lib_dtor_vindex (CmmClass * cls);           // index of the destructor D1 (D0 is the next), -1 = none
long cpp_lib_vtable_size (CmmClass * cls);           // number of slots of the primary table, -1 = not known
long cpp_lib_vtable_bytes (CmmClass * cls);          // size of the group of virtual tables, -1 = not known
string cpp_lib_vtable_symbol (CmmClass * cls);       // _ZTV7QWidget
bool cpp_lib_anon_offset (CmmClass * obj, CmmClass * anon, long & offset);   // offset of an anonymous union in an object of obj
enum LibVtKind { LV_NUMBER, LV_SYMBOL, LV_TYPEINFO };
class LibVtItem { public: int kind; long value; string symbol; };       // item of a group of virtual tables
class LibThunk { public: string symbol; string target; long delta; CmmSimpleDecl * decl; };   // this -= delta; jump to target
/* (sequences of pointers: the bootstrap compiler cmini has no sequence of objects) */
bool cpp_lib_vtable_items (CmmClass * cls, Sequence <LibVtItem *> & items, Sequence <LibThunk *> & thunks, bool & implicit_dtor);
void cpp_lib_secondary_vptrs (CmmClass * cls, Sequence <CmmClass *> & classes, Sequence <int> & offsets, Sequence <int> & points);
/* bit field of a library class: offset and size (1, 2, 4, 8) of the unit it is read and written
   through, its first bit in the unit and its width; false = not a bit field */
bool cpp_lib_bit_field (CmmSimpleDecl * field, long & unit_offset, long & unit_size, long & shift, long & width);
long cpp_lib_field_offset (CmmSimpleDecl * field);   // offset of a member in its class, -1 = not known (bit field)
long cpp_lib_known_size (CmmClass * cls);   // QFlags <E>: 4 (every instance), -1 = not such a template
string cpp_lib_copy_symbol (CmmClass * cls, bool assign);   // copy constructor / copy assignment operator
void cpp_lib_classes_write (CmmItemSect * decl_list, string file_name);   // --lib-classes FILE

string cpp_lib_symbol (CmmSimpleDecl * f);   // _ZN7QWidget4showEv, "" = cannot be written
void cpp_lib_symbols_write (CmmItemSect * decl_list, string file_name);   // --lib-symbols FILE

CLOSE_NAMESPACE

#endif
