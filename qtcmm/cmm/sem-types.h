/* sem-types.h - semanticke typy (bod 7 planu, docs/superpowers/specs/2026-12-06-sema-in-parser-design.md)

   Typ v AST je uzel (deklarator, CmmConstSpecifier, CmmDeclSpec, CmmTypedef, jmeno tridy ...);
   dva stejne typy jsou ruzne stromy. Semanticky typ je jednotny objekt: typedef rozvinuty,
   const / volatile jako priznaky kazde urovne, stejny typ = tentyz objekt (interning) - rovnost
   typu je rovnost ukazatelu. Most z AST: sem_of (CmmType *). */

#ifndef SEM_TYPES_H
#define SEM_TYPES_H

#include "comp.h"

OPEN_NAMESPACE

enum SemKind
{
   SEM_UNKNOWN,     // typ, ktery most neumi (name = druh uzlu)
   SEM_VOID, SEM_BOOL, SEM_CHAR, SEM_WCHAR, SEM_SHORT, SEM_INT, SEM_LONG, SEM_LLONG,
   SEM_FLOAT, SEM_DOUBLE, SEM_LDOUBLE,
   SEM_POINTER,     // of
   SEM_REFERENCE,   // of
   SEM_ARRAY,       // of, count (-1 = neznamy)
   SEM_FUNCTION,    // of = vysledek, params, dots, const_method
   SEM_CLASS,       // decl
   SEM_ENUM,        // decl
   SEM_NAMED        // jmeno bez deklarace (parametr sablony ve vzoru) - name
};

class SemType
{
public:
   SemKind kind;
   bool is_unsigned;
   bool is_const;
   bool is_volatile;
   SemType * of;
   long count;
   Sequence <SemType *> params;
   bool dots;
   bool const_method;
   CmmDecl * decl;
   string name;
   int id;                // poradi vzniku (klic pro interning slozenych typu)
   SemType * unqual;      // tentyz typ bez const / volatile teto urovne
   SemType () : kind (SEM_UNKNOWN), is_unsigned (false), is_const (false), is_volatile (false),
                of (nullptr), count (-1), dots (false), const_method (false), decl (nullptr), id (0), unqual (nullptr) { }
};

SemType * sem_basic (SemKind kind, bool is_unsigned);
SemType * sem_pointer_to (SemType * t);
SemType * sem_reference_to (SemType * t);
SemType * sem_array_of (SemType * t, long count);
SemType * sem_function (SemType * result, Sequence <SemType *> & params, bool dots, bool const_method);
SemType * sem_class (CmmDecl * cls);
SemType * sem_enum (CmmDecl * en);
SemType * sem_named (string name);
SemType * sem_unknown (string what);
SemType * sem_qualified (SemType * t, bool is_const, bool is_volatile);   // pridat const / volatile

SemType * sem_of (CmmType * type);    // most z AST (nullptr => nullptr)
string sem_text (SemType * t);        // zapis pro hlaseni: const char *, int (*) (double)

bool sem_integral (SemType * t);      // bool, char, short, int, long, vycet
bool sem_real (SemType * t);

int check_parser_types (CmmItemSect * list);
string sem_itanium (SemType * t);                 // typ podle Itanium ABI (--mangle=itanium)
string sem_itanium_params (CmmSimpleDecl * d);    // parametry funkce podle Itanium ABI   // CMM_CHECK_TYPES=1: rozdily na stderr

CLOSE_NAMESPACE

#endif
