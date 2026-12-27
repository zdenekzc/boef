/* exc-lower.h - class ExcLower: declarations (docs/refactoring.md R7).
   The methods are defined in cmm-classes.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef EXC_LOWER_H
#define EXC_LOWER_H

class ExcLower
{
public:
   string text;
   Sequence <TplTok *> toks;
   Dictionary <string, string> throws;   // "radek:sloupec" => typ \t |jmena| \t drop
   Dictionary <string, string> pads;     // "radek:sloupec" => deklarace s promennou k uklidu
   Dictionary <string, string> rets;     // "R radek:sloupec" => typ vysledku funkce (return x;)
   Dictionary <string, string> drops;    // typ => cm_exc_drop_N
   Sequence <int> e_pos;
   Sequence <int> e_end;
   Sequence <int> e_rank;
   Sequence <string> e_text;
   Sequence <int> r_kind;                // oblasti: 0 telo try / uklid, 1 cyklus, 2 switch,
   Sequence <int> r_end;                 //          3 obsluha catch, 4 telo lambda
   Sequence <int> r_start;
   Dictionary <string, bool> do_while;   // index tokenu while za telem do
   Dictionary <string, int> skip;        // catch (...) => index '{' obsluhy
   Dictionary <string, int> hnd_body;    // index tokenu za '{' obsluhy => index '}'
   string err;
   int err_line;
   int err_col;
   int serial;
   int cur;                              // zpracovavany token (run)
   bool structure;                       // 1. faze: try, catch, uklid, return, break, continue
   bool throw_stat;                      // 2. faze: throw (typy z prvniho pruchodu)
   Sequence <int> seg_out;               // result: the parts of text copied to the output - their
   Sequence <int> seg_orig;              //   position in the output, in text and their length
   Sequence <int> seg_len;               //   (orig_pos: a token of the output in text)

   ExcLower ();
   void fail (TplTok * t, string msg);
   bool is (int i, string s);
   int match (int i, string open, string close);
   void region (int kind, int end);
   bool goto_leaves (int i);
   int stmt_end (int k);
   void edit (int pos, int end, string value, int rank = 0);
   void replace (int i, string value);
   string leave_code (bool loops, bool switches, bool value);
   void leave (int i, string code);
   void handler (int c, int & last, string & catches);
   void pad (int i);
   int lambda_body (int i);
   void run ();
   int item_start (int i);
   string drop_func (int i, string type);
   void lower_throw (int i);
   string result ();
   int orig_pos (int p);
};

#endif
