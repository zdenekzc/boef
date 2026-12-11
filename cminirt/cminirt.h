/* CMINIRT.H - behova knihovna pro programy prelozene cmm do C, pasm a LLVM (puvodne translate.c, cmini => C) */

/*
   std::string    trida C-- z hlavicky (cmm/lib/cmm-string-rc.h) s jedinou polozkou
                  cm_string = ukazatel na znaky ukoncene nulou s hlavickou (delka,
                  magic, pocet referenci); NULL je prazdny retezec (vynulovana pamet).
                  Kopie cm_retain, destruktor cm_release, zapis cm_str_unique.
   Sequence <T>   cm_Seq  - pole prvku velikosti sizeof (T)
   Dictionary <K, V>  cm_Dict - hasovaci tabulka, klic intptr_t (cele
                  cislo, ukazatel) nebo retezec (kind = CM_KSTR)
   Vynulovana struktura cm_Seq / cm_Dict je prazdny kontejner.
   Prirazeni kontejneru je kopie (cm_seq_copy, cm_dict_copy).
*/

#ifndef CMINIRT_H
#define CMINIRT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* funkce volana pred main (globalni objekty s konstruktorem) */
#if defined (__GNUC__) || defined (__TINYC__)
   #define CM_CONSTRUCTOR __attribute__ ((constructor))
#else
   #define CM_CONSTRUCTOR
#endif

/* promenna nemusi byt pouzita (const z hlavicky - v C++ jen v jednom souboru) */
#if defined (__GNUC__) || defined (__TINYC__)
   #define CM_UNUSED __attribute__ ((unused))
#else
   #define CM_UNUSED
#endif

/****************************** PAMET *******************************/

void * cm_new (size_t size);                  /* vynulovana pamet */
void * cm_new_array (long n, size_t size);
void   cm_free (void * p);

#define CM_NEW(T)            ((T *) cm_new (sizeof (T)))
#define CM_NEW_ARRAY(T, n)   ((T *) cm_new_array ((n), sizeof (T)))

void cm_pure_virtual (void);                  /* volani ciste virtualni metody */

/***************************** VYJIMKY ******************************/

/* cmm: try / catch / throw (cmm/cmm-classes.cc exc_lower) => setjmp / longjmp
   if (_setjmp (cm_try_push ("|T|")) == 0) { telo; cm_try_pop (); }
   else if (cm_catch ("T")) { int h = cm_exc_begin (); { T e = * (T *) cm_exc_data ();
      if (_setjmp (cm_try_push ("")) == 0) { { obsluha } cm_try_pop (); } else h = 1; }
      cm_exc_end (h); }
   else cm_exc_resume ();
   throw x;  =>  { T cm_exc_v = x; cm_throw ("|T|Baze|", & cm_exc_v, sizeof (T), drop); }
   lokalni objekt s destruktorem: { int u = 0; { T a; if (_setjmp (cm_try_push ("")) == 0)
      { zbytek bloku cm_try_pop (); } else u = 1; } if (u) cm_exc_resume (); } */
#include <setjmp.h>
void * cm_try_push (const char * catches);    /* jmp_buf bloku try ("|T|...|"; "" uklid) */
void   cm_try_pop (void);                     /* konec bloku try (i return, break) */
void   cm_throw (const char * types, void * data, int size, void (* drop) (void *));
                                              /* kopie hodnoty, longjmp; drop = delete kopie */
void   cm_rethrow (void);                     /* throw; v obsluze */
void   cm_exc_resume (void);                  /* konec uklidu - vyjimka se siri dal */
int    cm_catch (const char * type);          /* typ vyjimky (i baze tridy), "..." vse */
int    cm_exc_begin (void);                   /* zacatek obsluhy (vraci 0) */
void * cm_exc_data (void);                    /* hodnota obsluhovane vyjimky */
void   cm_exc_end (int escaped);              /* konec obsluhy (1 - opustila ji vyjimka) */
void   cm_set_unwind_hook (void (* hook) (void * target));   /* interpret --basic: misto longjmp */

/****************************** STRING ******************************/

typedef char * cm_string;

#define CM_NPOS ((unsigned long) -1)   /* string::npos (c2c.cc) */

/* trida string nad cm_string (cmm/lib/cmm-string-rc.h): pocitani referenci */
cm_string     cm_retain (cm_string s);                  /* +1 (kopie) */
void          cm_release (cm_string s);                 /* -1 (destruktor) */
cm_string     cm_str_new (const char * p, long n);      /* novy, 1 reference volajicimu */
cm_string     cm_str_unique (cm_string * s);            /* pred zapisem: vlastni kopie */

static inline const char * cm_cstr (const char * s) { return s != NULL ? s : ""; }

/***************************** SEQUENCE *****************************/

typedef struct
{
   char * data;
   int    size;
   int    cap;
   int    esize;    /* velikost prvku */
}
   cm_Seq;

void * cm_seq_at (cm_Seq * s, long i, size_t esize);    /* kontrola indexu */
void   cm_seq_add (cm_Seq * s, const void * x, size_t esize);
void   cm_seq_insert_first (cm_Seq * s, const void * x, size_t esize);
bool   cm_seq_contains (cm_Seq * s, const void * x, size_t esize);
bool   cm_seq_contains_str (cm_Seq * s, const char * x);
void   cm_seq_pop (cm_Seq * s);
cm_Seq cm_seq_copy (cm_Seq * s);
cm_Seq * cm_seq_box (cm_Seq s);                         /* docasna hodnota => adresa */

static inline int  cm_seq_size (cm_Seq * s)  { return s->size; }
static inline bool cm_seq_empty (cm_Seq * s) { return s->size == 0; }
static inline void cm_seq_clear (cm_Seq * s) { s->size = 0; }

#define CM_SEQ_AT(T, s, i)          (* (T *) cm_seq_at ((s), (i), sizeof (T)))
#define CM_SEQ_LAST(T, s)           (* (T *) cm_seq_at ((s), (s)->size - 1, sizeof (T)))
/* (T []) { x }: i struktura x (Sequence <AsmOp>) - (T) { x } by inicializoval jen prvni polozku */
#define CM_SEQ_ADD(T, s, x)         cm_seq_add ((s), (T []) { x }, sizeof (T))
#define CM_SEQ_INSERT_FIRST(T, s, x) cm_seq_insert_first ((s), (T []) { x }, sizeof (T))
#define CM_SEQ_CONTAINS(T, s, x)    cm_seq_contains ((s), (T []) { x }, sizeof (T))

/**************************** DICTIONARY ****************************/

enum { CM_KINT = 0, CM_KSTR = 1 };   /* druh klice */

typedef struct
{
   intptr_t * keys;
   char *     vals;
   char *     used;
   int        size;
   int        cap;
   int        vsize;
   int        kind;
}
   cm_Dict;

void * cm_dict_ref (cm_Dict * d, int kind, intptr_t key, size_t vsize);  /* chybejici klic vlozi */
void * cm_dict_get (cm_Dict * d, int kind, intptr_t key, size_t vsize);  /* chybejici => 0 */
bool   cm_dict_contains (cm_Dict * d, int kind, intptr_t key);
void   cm_dict_clear (cm_Dict * d);
cm_Dict cm_dict_copy (cm_Dict * d);
cm_Dict * cm_dict_box (cm_Dict d);

/* pro generatory cmm (instr-asm.cc): prvek hodnotou (do 8 bajtu), kopie do mista */
void   cm_seq_add_v (cm_Seq * s, intptr_t x, size_t esize);
void   cm_seq_insert_first_v (cm_Seq * s, intptr_t x, size_t esize);
long   cm_seq_contains_v (cm_Seq * s, intptr_t x, size_t esize);
void   cm_seq_copy_to (cm_Seq * dst, cm_Seq * src);
void   cm_dict_copy_to (cm_Dict * dst, cm_Dict * src);

static inline int  cm_dict_size (cm_Dict * d)  { return d->size; }
static inline bool cm_dict_empty (cm_Dict * d) { return d->size == 0; }

#define CM_DICT_REF(V, d, kind, k)  (* (V *) cm_dict_ref ((d), (kind), (intptr_t) (k), sizeof (V)))
#define CM_DICT_GET(V, d, kind, k)  (* (V *) cm_dict_get ((d), (kind), (intptr_t) (k), sizeof (V)))
#define CM_DICT_CONTAINS(d, kind, k) cm_dict_contains ((d), (kind), (intptr_t) (k))

/************************ POPIS TYPU (cm_Type) ***********************/

/* uvolneni a kopie hodnot s retezci a kontejnery (generatory cmm): popis typu
   hodnoty - retezec, kontejner (popis prvku, u Dictionary hodnoty; NULL = prvek
   bez uvolnovani), objekt tridy (destruktor uvolni i polozky; polozky s retezci,
   kontejnery a vnorenymi objekty pro kopii). Vsechny polozky maji 8 bajtu
   (generatory asm je vypisuji jako dq). */

enum { CM_T_STR = 1, CM_T_SEQ = 2, CM_T_DICT = 3, CM_T_OBJ = 4,
       CM_T_UOBJ = 5 };   /* UOBJ: trida s kopirovacim konstruktorem T (const T &) - elem je adresa
                             konstruktoru (void (*) (void * dst, const void * src)), dtor destruktor */

typedef struct cm_Type cm_Type;

typedef struct
{
   long            offset;
   const cm_Type * type;
}
   cm_Field;

struct cm_Type
{
   long             kind;
   long             size;      /* velikost hodnoty */
   const cm_Type *  elem;      /* SEQ prvek, DICT hodnota */
   void          (* dtor) (void *);   /* OBJ: destruktor tridy (NULL = jen polozky) */
   long             nfields;   /* OBJ: polozky (i baze, vnorene objekty) */
   const cm_Field * fields;
};

extern const cm_Type cm_type_str;

void cm_drop (void * p, const cm_Type * t);                      /* konec hodnoty (vynuluje) */
void cm_drop_fields (void * p, const cm_Type * t);               /* OBJ: jen retezce a kontejnery (konec destruktoru) */
void cm_copy (void * dst, const void * src, const cm_Type * t);  /* dst = kopie src (dst bez hodnoty) */
void cm_set (void * dst, const void * src, const cm_Type * t);   /* dst = src (src vlastni hodnota - presun), stara hodnota dst se uvolni */
void cm_copy_set (void * dst, const void * src, const cm_Type * t); /* dst = kopie src, stara hodnota dst se uvolni */

/* kontejnery s popisem prvku (et: NULL = bez uvolnovani); t = popis kontejneru */
cm_Seq  cm_seq_copy_t (cm_Seq * s, const cm_Type * t);
cm_Dict cm_dict_copy_t (cm_Dict * d, const cm_Type * t);
void cm_seq_pop_t (cm_Seq * s, const cm_Type * et);
void cm_seq_clear_t (cm_Seq * s, const cm_Type * et);
void cm_dict_clear_t (cm_Dict * d, const cm_Type * vt);
void cm_seq_add_t (cm_Seq * s, const void * x, size_t esize, const cm_Type * et);         /* kopie x */
void cm_seq_insert_first_t (cm_Seq * s, const void * x, size_t esize, const cm_Type * et);
void cm_seq_change_t (cm_Seq * s, long i, const void * x, size_t esize, const cm_Type * et); /* kopie x, stary prvek se uvolni */

/*************************** DYNAMIC_CAST ***************************/

/* popis tridy - prvni polozka kazde tabulky virtualnich metod */
typedef struct cm_ClassInfo cm_ClassInfo;
struct cm_ClassInfo
{
   const char *         name;
   const cm_ClassInfo * base;
};

/* p = objekt, vptr_offset = posun ukazatele na tabulku virtualnich metod,
   target = hledana trida;  tridy se porovnavaji podle jmena (vice souboru) */
void * cm_dyncast (void * p, size_t vptr_offset, const cm_ClassInfo * target);
void * cm_dyncast_ref (void * p, size_t vptr_offset, const cm_ClassInfo * target);
void cm_bad_cast (void);   /* cmm --plain-classes: neuspesny dynamic_cast <T &> */

#endif
