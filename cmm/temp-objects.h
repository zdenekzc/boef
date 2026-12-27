/* temp-objects.h - class TempObjects: declarations (docs/refactoring.md R7).
   The methods are defined in comp-passes.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef TEMP_OBJECTS_H
#define TEMP_OBJECTS_H

class TempObjects
{
public:
   int counter;
   Sequence <CmmSimpleDecl *> pending;   TempObjects ();   ~TempObjects ();   // cecko: dalsi pruchod (resolve_conversions) pokracuje v cislovani
   CmmSimpleDecl * temp_var (CmmClass * cls, CmmCallExpr * call);

   /* l-hodnota (promenna, prvek pole, polozka, *p, (x)) */
   static bool lvalue (CmmExpr * e)
   {
      for (int guard = 0; e != nullptr && guard < 100; guard ++)
      {
         CmmKind k = e->kind;
         if (k == simpleName || k == compoundName)
         {
            // konstanta vyctu, true, false, nullptr nejsou l-hodnoty (s.add (blue) pro const T &)
            CmmDecl * d = e->item_decl;
            if (d != nullptr && d->toEnumItem () != nullptr) return false;
            if (k == simpleName)
            {
               string id = e->toSimpleName ()->id;
               if (d == nullptr && (id == "true" || id == "false" || id == "nullptr")) return false;
            }
            return true;
         }
         if (k == indexExpr || k == fieldExpr || k == ptrFieldExpr || k == derefExpr || k == thisExpr)
            return true;
         if (k == subexprExpr && e->toSubexprExpr ()->param != nullptr &&
             (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
            e = e->toSubexprExpr ()->param;
         else if (CmmCallExpr * c = e->toCallExpr ())
         {
            CmmSimpleDecl * f = called_decl (c);   // funkce vracejici referenci
            return f != nullptr && returns_ref (f);
         }
         else if (k == assignExpr) return true;
         else return false;
      }
      return false;
   }

   void ref_args (CmmCallExpr * call);
   CmmInitList * literal_list (Sequence <CmmExpr *> & args, int first);   // compound literal: its values
   int cond_depth;   // in a branch of ?: or after && ||: only compound literals (cond_literal)
   CmmExpr * cond_literal (CmmSimpleDecl * d, CmmInitList * values, CmmInitializer * init, CmmCallExpr * call);
   void init_values (CmmInitList * list);
   CmmExpr * temp_name (CmmSimpleDecl * d, CmmExpr * old);
   CmmExpr * expr (CmmExpr * e);
   void list (CmmItemSect * items);
   CmmItem * wrap (CmmItem * stat);
   CmmItem * stat (CmmItem * s, bool in_list);
   CmmItem * stat_inner (CmmItem * s, bool in_list);
   CmmItem * wrap_stat (CmmItem * s);
   void decl_value (CmmSimpleDecl * d);
   static CmmSimpleStat * cond_use (CmmSimpleDecl * d);
   CmmItem * cond_decl (CmmItem * s, CmmSimpleDecl * d, CmmItem * & cond);
   CmmItem * cond_value (CmmItem * s, CmmSimpleStat * cs, CmmType * type);
   void block (CmmItemSect * items);
};

#endif
