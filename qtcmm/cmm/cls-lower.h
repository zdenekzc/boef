/* cls-lower.h - class ClsLower: declarations (docs/refactoring.md R7).
   The methods are defined in cmm-classes.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef CLS_LOWER_H
#define CLS_LOWER_H

class ClsLower
{
public:
   string text;
   string main_file;
   Sequence <TplTok *> toks;
   Dictionary <string, int> tok_at;     // "radek:sloupec" => index tokenu
   Sequence <ClsInfo *> infos;
   Sequence <CmmSimpleDecl *> m_decl;   // metoda ve tride
   Sequence <CmmSimpleDecl *> m_def;    // jeji definice (telo ve tride nebo T::f mimo)
   Sequence <ClsInfo *> m_cls;
   CmmItemSect * tree;
   bool emit;                           // false: jen zjisteni, ktere tridy nelze prevest
   int serial;
   string err;
   int err_line;
   int err_col;

   /* upravy textu: nahrazeni [pos, end) */
   Sequence <int> e_pos;
   Sequence <int> e_end;
   Sequence <int> e_rank;
   Sequence <string> e_text;
   Sequence <int> e_order;
   bool e_dirty;

   /* kontext pruchodu */
   ClsInfo * cur_cls;          // metoda prevadene tridy (cm_this)
   CmmSimpleDecl * cur_func;   // definice funkce
   CmmSimpleDecl * cur_mdecl;  // deklarace metody ve tride
   CmmCompoundStat * cur_body;
   bool cur_main;
   int lambda_depth;
   CmmBasic * callee;          // left volani, ktere zpracovava call
   CmmBasic * skip_call;       // T (a) v inicializaci deklarace
   Sequence <int> sc_kind;     // 0 blok, 1 cyklus, 2 switch, 3 funkce
   Sequence <string> sc_code;  // destruktory bloku (nejnovejsi prvni)
   Sequence <string> sc_cls;   // jmena trid s destruktorem v bloku (|A|B|)

   /* globalni a staticke objekty */
   string g_init;              // telo cm_globals_ctor
   int reg_count;              // pocet mist registru destruktoru
   string reg_size;            // velikost registru (text)
   bool has_main;
   int main_idx;                 // cislo hlavniho souboru (src_file) - pred konstruktorem,
                                 // cmm nepozna clena deklarovaneho az za nim
   string param_dtors;           // destruktory parametru hodnotou (telo funkce)
   string param_prologue;        // vptr parametru hodnotou

   ClsLower ();

   /* --- tokeny --- */

   bool is (int i, string s);
   int match (int i);
   bool in_main (CmmBasic * b);
   int tok (CmmBasic * b);
   int first_tok (CmmBasic * b);
   int expr_end (int k);
   int semi_after (int k);
   string tok_text (int a, int b);

   /* --- upravy --- */

   void edit (int pos, int end, string value, int rank);
   void before (int t, string s, int depth);   void after (int t, string s, int depth);   void repl (int a, int b, string s);
   bool e_less (int a, int b);
   void sort_edits ();
   string render (int a, int b);
   string render_toks (int a, int b);

   /* --- tridy --- */

   ClsInfo * info_of (CmmClass * cls);
   ClsInfo * low (CmmClass * cls);
   void reject (ClsInfo * i, string why);
   void reject_cls (CmmClass * cls, string why);
   bool derived_from (ClsInfo * d, ClsInfo * b);
   CmmSimpleDecl * def_of (CmmSimpleDecl * decl);
   int def_index (CmmSimpleDecl * def);
   bool is_operator_decl (CmmSimpleDecl * d);
   CmmBasicDeclarator * basic_decl (CmmSimpleDecl * d);
   ClsInfo * self_of (CmmSimpleDecl * m, ClsInfo * k);
   string cast_to (ClsInfo * s, ClsInfo * x);
   string method_name (CmmSimpleDecl * m, ClsInfo * k);
   bool decl_parts (CmmSimpleDecl * d, int & start, int & name, int & lp, int & rp);
   string params_text (int lp, int rp, bool defaults, bool named, string & args);
   string result_text (int start, int name);

   /* --- 1. kandidati: tridy hlavniho souboru na nejvyssi urovni --- */

   void collect ();
   void check_class (ClsInfo * i);
   bool ptr_decl (CmmSimpleDecl * d);
   CmmSimpleDecl * static_def (CmmClass * cls, CmmSimpleDecl * d);
   ClsInfo * static_owner (CmmSimpleDecl * g);
   ClsInfo * static_field (CmmSimpleDecl * sd);
   CmmClass * field_class (CmmSimpleDecl * f, CmmExpr * & lim);
   void compute_needs ();
   void declarators (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & result);
   void scan_holders (CmmItemSect * list);
   bool simple_lim (CmmExpr * lim);
   bool propagate ();
   void scan_template_args ();

   /* --- 2. pruchod programem (zjisteni / upravy) --- */

   void kids (CmmBasic * b, ClsKids & k);
   void visit_list (CmmItemSect * list);
   void visit_kids (CmmBasic * b, int depth);

   CmmSimpleDecl * main_decl;

   void run ();
   void visit_class (CmmClass * cls);
   void check_value_type (CmmType * t, string what);
   void visit_function (CmmSimpleDecl * f);
   void visit (CmmBasic * b, string role, int depth);
   void assign_stat (CmmSimpleStat * ss, int depth);
   void reject_names (string names, string why);
   void simple_name (CmmSimpleName * n, string role);

   /* --- volani --- */

   void call (CmmCallExpr * c, int depth);
   void dyn_cast (CmmModernCastExpr * mc, int depth);
   void temporary (CmmCallExpr * c, ClsInfo * t, int depth);
   void method_call (CmmCallExpr * c, CmmSimpleDecl * m, ClsInfo * k, int depth);
   void convert_args (CmmSimpleDecl * m, CmmItemSect * args, int depth);
   ClsInfo * expr_class (CmmExpr * e, bool & ptr);
   void convert (CmmType * target, CmmExpr * e, int depth, bool slice = false);

   /* --- new, delete --- */

   void new_expr (CmmNewExpr * n, int depth);
   void delete_expr (CmmDeleteExpr * d);

   /* --- bloky, deklarace, skoky --- */

   void compound (CmmCompoundStat * cs);
   string func_tail ();
   void jump (CmmBasic * b, int kind, CmmExpr * value);
   string dtor_call (ClsInfo * c, string place, CmmExpr * lim);
   string ctor_call (ClsInfo * c, string place, CmmExpr * lim, string args);
   string reg_call (ClsInfo * c, string place, CmmExpr * lim);
   ClsInfo * object_class (CmmSimpleDecl * v, CmmExpr * & lim);
   void other_decl (CmmSimpleDecl * d, string role);
   void decl_inits (CmmSimpleDecl * v, int depth);
   void visit_declarator (CmmDeclarator * dd, int depth);
   bool object_init (CmmSimpleDecl * v, ClsInfo * c, int name_tok, string & args, bool & copy, bool & ctor_args);
   void local_decl (CmmSimpleDecl * d);
   void global_decl (CmmSimpleDecl * d);
   void decl_rewrite (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & vs, int mode);
   bool has_main_func ();

   /* nahrazeni deklarace (text se sestavi az po vsech vnitrnich upravach - pieces
      pouzivaji render, proto se pruchod opakuje: zde se jen ulozi pozdejsi uprava) */
   Sequence <int> dd_start;
   Sequence <int> dd_end;
   Sequence <string> dd_text;   void deferred_decl (int start, int semi, string out);

   /* --- hlavicky metod --- */

   Sequence <int> hd_start;   // tokeny [start, lbrace] => text
   Sequence <int> hd_end;
   Sequence <CmmSimpleDecl *> hd_func;
   Sequence <ClsInfo *> hd_cls;

   void method_header (CmmSimpleDecl * f, ClsInfo * c);
   void static_header (CmmSimpleDecl * f, ClsInfo * c);
   string header_text (CmmSimpleDecl * f, ClsInfo * c, int & start, int & lbrace);
   bool init_args (CmmMemberInitializer * mi, string & args);
   CmmMemberInitializer * init_for (CmmSimpleDecl * f, CmmDecl * target);
   string ctor_prologue (CmmSimpleDecl * f, ClsInfo * c);
   string dtor_tail (ClsInfo * c);

   /* --- 3. struktury, tabulky, prototypy --- */

   CmmSimpleDecl * slot_decl (ClsInfo * c, int i);
   string fields_text (ClsInfo * c, ClsInfo * top);
   string slot_type (ClsInfo * c, int i, string name, string & args, string & result);
   string slot_fp (ClsInfo * c, int i);
   string slot_name (ClsInfo * c, int i);
   string prototype (CmmSimpleDecl * m, ClsInfo * c);
   string class_text (ClsInfo * c);

   /* --- 4. sestaveni --- */

   string finish ();
   int item_start_tok (int i);
   int ok_count ();
   void reset ();
   void report ();
};

#endif
