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
/* --lib-headers: functions of the headers that have no symbol in any library (static inline
   functions, function templates) keep their bodies and are compiled where they are used */
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_kept;       // header function with its body (comp.cc)
bool cmm_lib_needed (CmmSimpleDecl * f);                      // kept and used from the main file (directly or not)
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_c_linkage;
extern string cmm_sys_include;   // directory of the built-in headers (stdio.h, string.h): functions of C   // declared in extern "C" (comp.cc)

string cpp_lib_known_typedef (string name);   // quintptr => "y" (code of the builtin type), "" = not known
int cpp_lib_special (CmmSimpleDecl * f);    // = delete (1), = default (2), = 0 (3), 0 = none

/* layout of an object of a class of a library header (Itanium C++ ABI) */
enum LibLayoutState { LL_OK, LL_FAILED };

class LibLayout
{
public:
   LibLayoutState state;
   string why;                // LL_FAILED: what could not be computed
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
   Dictionary <CmmSimpleDecl *, long> field_offsets;   // members (a bit field: -1)
   LibLayout () : state (LL_FAILED), why (""), size (0), align (1), dsize (0), polymorphic (false), pod (true),
                  nontrivial (false), empty (true), is_union (false) { }
};

LibLayout * cpp_lib_layout (CmmClass * cls);   // nullptr = the class has no definition
string cpp_lib_signature (CmmSimpleDecl * f);        // name, parameter types, const (overriding)
long cpp_lib_vindex (CmmSimpleDecl * f);             // index in the virtual table of its class, -1 = not virtual
long cpp_lib_dtor_vindex (CmmClass * cls);           // index of the destructor D1 (D0 is the next), -1 = none
long cpp_lib_vtable_size (CmmClass * cls);           // number of slots of the primary table, -1 = not known
long cpp_lib_vtable_bytes (CmmClass * cls);          // size of the group of virtual tables, -1 = not known
string cpp_lib_vtable_symbol (CmmClass * cls);       // _ZTV7QWidget
void cpp_lib_secondary_vptrs (CmmClass * cls, Sequence <CmmClass *> & classes, Sequence <int> & offsets, Sequence <int> & points);
long cpp_lib_field_offset (CmmSimpleDecl * field);   // offset of a member in its class, -1 = not known (bit field)
long cpp_lib_known_size (CmmClass * cls);   // QFlags <E>: 4 (every instance), -1 = not such a template
string cpp_lib_copy_symbol (CmmClass * cls, bool assign);   // copy constructor / copy assignment operator
void cpp_lib_classes_write (CmmItemSect * decl_list, string file_name);   // --lib-classes FILE

string cpp_lib_symbol (CmmSimpleDecl * f);   // _ZN7QWidget4showEv, "" = cannot be written
void cpp_lib_symbols_write (CmmItemSect * decl_list, string file_name);   // --lib-symbols FILE

CLOSE_NAMESPACE

#endif
