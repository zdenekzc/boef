/* test-rewind.cc - RewindInput::mark / rewind / LA (utils/textio.h) nad TextInput (text z retezce)
   sh utils/tests/test-rewind.sh */

#include "textio.h"
#include "inf.h"
#include <stdio.h>

USING_NAMESPACE

static int fails = 0;

static void expect (TextInput & t, string want, string what)
{
   if (t.tokenTxt != want)
   {
      printf ("  FAIL  %s: token '%s', cekano '%s'\n", what.c_str (), t.tokenTxt.c_str (), want.c_str ());
      fails ++;
   }
}

static void expect_pos (TextInput & t, int line, int col, string what)
{
   if (t.getTokenLine () != line || t.getTokenCol () != col)
   {
      printf ("  FAIL  %s: pozice %d:%d, cekano %d:%d\n", what.c_str (), t.getTokenLine (), t.getTokenCol (), line, col);
      fails ++;
   }
}

static void start (TextInput & t, string text)
{
   t.openString (text);
   t.nextToken ();   // prvni token (jako parser->nextToken () v cmm-front.cc)
}

/* dalsi token jako parser: checkSymbol => retrieve (fronta pri znackach) */
static void adv (TextInput & t)
{
   t.checkSymbol (t.symbol);
}

int main ()
{
   {  // 1. mark na prvnim tokenu, precist dva, rewind => znovu prvni token
      TextInput t; start (t, "a b c d e");
      expect (t, "a", "1 start");
      InputItem * m = t.mark ();
      adv (t); adv (t);
      expect (t, "c", "1 dopredu");
      t.rewind (m);
      expect (t, "a", "1 po rewind");
      adv (t); expect (t, "b", "1 dalsi po rewind");
      adv (t); expect (t, "c", "1 dalsi 2");
      adv (t); expect (t, "d", "1 dalsi 3 (za frontou)");
      adv (t); expect (t, "e", "1 dalsi 4");
   }
   {  // 2. mark uprostred (po nekolika tokenech bez znacky)
      TextInput t; start (t, "a b c d e f");
      adv (t); adv (t);
      expect (t, "c", "2 start");
      InputItem * m = t.mark ();
      adv (t);
      t.rewind (m);
      expect (t, "c", "2 po rewind");
      adv (t); expect (t, "d", "2 dalsi");
      adv (t); expect (t, "e", "2 dalsi 2");
   }
   {  // 3. LA nemeni aktualni token
      TextInput t; start (t, "a b c d");
      InputSymbol s3 = t.LA (3);
      expect (t, "a", "3 po LA (3)");
      adv (t); expect (t, "b", "3 dalsi po LA");
      adv (t); expect (t, "c", "3 dalsi 2 po LA");
      adv (t); expect (t, "d", "3 dalsi 3 po LA");
      (void) s3;
   }
   {  // 4. dve LA za sebou
      TextInput t; start (t, "a b c d");
      t.LA (2); t.LA (3);
      expect (t, "a", "4 po dvou LA");
      adv (t); expect (t, "b", "4 dalsi");
   }
   {  // 5. vnorene znacky: vnitrni rewind, pak vnejsi rewind
      TextInput t; start (t, "a b c d e f");
      InputItem * outer = t.mark ();
      adv (t);                      // b
      InputItem * inner = t.mark ();
      adv (t); adv (t);      // d
      t.rewind (inner);
      expect (t, "b", "5 po vnitrnim rewind");
      adv (t); expect (t, "c", "5 dalsi po vnitrnim");
      t.rewind (outer);
      expect (t, "a", "5 po vnejsim rewind");
      adv (t); expect (t, "b", "5 dalsi po vnejsim");
      adv (t); adv (t); adv (t);
      expect (t, "e", "5 dalsi az za frontu");
   }
   {  // 6. preskok a navrat dopredu (odlozene parsovani): znacka A, precist do konce,
      //    znacka B, rewind na A, precist kus, pak navrat na B a pokracovat
      TextInput t; start (t, "x { b o d y } y z w");
      adv (t);                      // {
      InputItem * body = t.mark ();
      while (t.tokenTxt != "}") adv (t);
      adv (t);                      // y
      InputItem * after = t.mark ();
      expect (t, "y", "6 za telem");
      t.rewind (body);
      expect (t, "{", "6 zpet na telo");
      adv (t); expect (t, "b", "6 telo 1");
      t.rewind (after);
      expect (t, "y", "6 navrat dopredu za telo");
      adv (t); expect (t, "z", "6 dalsi za telem");
      adv (t); expect (t, "w", "6 dalsi 2 za telem");
   }
   {  // 6b. jako parse_deferred: dve tela, kazde precist cele, pak navrat za tridu
      TextInput t; start (t, "c { f { a b } g { c d } } z w");
      adv (t); adv (t); adv (t);           // {  (telo f)
      InputItem * f = t.mark ();
      while (t.tokenTxt != "}") adv (t);
      adv (t);                             // g
      adv (t);                             // {
      InputItem * g = t.mark ();
      while (t.tokenTxt != "}") adv (t);
      adv (t);                             // }  (konec tridy)
      InputItem * after = t.mark ();
      expect (t, "}", "6b konec tridy");
      t.rewind (f);
      string body = "";
      while (t.tokenTxt != "}") { body += t.tokenTxt; adv (t); }
      if (body != "{ab") { printf ("  FAIL  6b telo f: '%s'\n", body.c_str ()); fails ++; }
      t.rewind (g);
      body = "";
      while (t.tokenTxt != "}") { body += t.tokenTxt; adv (t); }
      if (body != "{cd") { printf ("  FAIL  6b telo g: '%s'\n", body.c_str ()); fails ++; }
      t.rewind (after);
      expect (t, "}", "6b zpet na konec tridy");
      adv (t); expect (t, "z", "6b za tridou");
      adv (t); expect (t, "w", "6b za tridou 2");
   }
   {  // 7. pozice tokenu po rewind
      TextInput t; start (t, "a\n  b\n    c");
      InputItem * m = t.mark ();
      adv (t); adv (t);
      t.rewind (m);
      expect_pos (t, 1, 1, "7 pozice a po rewind");
      adv (t);
      expect_pos (t, 2, 3, "7 pozice b po rewind");
   }
   {  // 8. rezim comments (cmm): ve fronte jsou i mezery a konce radku
      TextInput t;
      t.comments = true;
      start (t, "a\n{ b\n  c }\nz\nw");
      adv (t);                             // {
      InputItem * m = t.mark ();
      while (t.tokenTxt != "}") adv (t);
      adv (t);                             // z
      InputItem * after = t.mark ();
      t.rewind (m);
      string body = "";
      while (t.tokenTxt != "}") { body += t.tokenTxt; adv (t); }
      if (body != "{bc") { printf ("  FAIL  8 telo pres konce radku: '%s'\n", body.c_str ()); fails ++; }
      adv (t); expect (t, "z", "8 za telem z fronty");
      t.rewind (after);
      expect (t, "z", "8 navrat za telo");
      adv (t); expect (t, "w", "8 dalsi");
   }
   printf ("  %s (%d chyb)\n", fails == 0 ? "OK" : "FAIL", fails);
   return fails == 0 ? 0 : 1;
}
