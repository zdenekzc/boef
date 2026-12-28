/* instr-asm-cpp.inc - tridy C++ (Qt5) v generatorech x86-64 (nasm, pasm, asmjit, asm64);
   vlozeno na konec instr-asm.cc (pomocne funkce instr-asm.cc)

   Rozhodnuti (vyber pretizeni, konverze, sret, vtable) dela spolecna cast cpp-common.cc
   - plan volani (CppNode); zde se plan jen vykona:
     - argumenty postupne do rax a na zasobnik, pak do registru podle ABI System V
       (cela cisla a ukazatele rdi, rsi, rdx, rcx, r8, r9; double xmm0 .. xmm7),
       trivialni objekt hodnotou (QSize, QFlags) po osmibajtech z jeho adresy,
     - vysledek: cele cislo / ukazatel rax, double xmm0, trivialni objekt rax:rdx
       (xmm0:xmm1) do docasneho mista, netrivialni objekt - skryty prvni argument (sret),
     - docasne objekty: kazdy vlastni misto v oblasti ramce (velikost spocitana predem
       z planu cele funkce - cpp_stat_bytes), destruktor na konci celeho vyrazu,
     - lokalni objekt tridy C++: konstruktor (T x (a); T x = y; T x = f () - vysledek
       primo do x), destruktor CmmDestroyStat (lower-lifetime.cc, destroy_local),
     - new T (...) => _Znwm + konstruktor, delete p => mazaci destruktor D0 z vtable.
   Objekty trid C++ maji velikost z atributu size (na 8 bajtu). */

/* podrizene uzly AST (generovane subitems) - pruchod vyrazy a prikazy */
class CppSubitems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

/* misto pro docasne objekty vyrazu (planu a vnorenych vyrazu C--) */
long AsmModule::cpp_expr_bytes (CmmBasic * e)
{
   if (e == nullptr) return 0;
   if (CmmExpr * x = e->toExpr ())
   {
      // new (p) T (x) (lib_placement_new): the place kept in the frame and the temporaries of the
      // arguments of the constructor
      if (CmmCallExpr * pc = x->toCallExpr ())
         if (CmmAccessExpr * pa = pc->left != nullptr ? pc->left->toAccessExpr () : nullptr)
            if (pa->field_name != nullptr && pa->field_name->item_decl == nullptr && get_simple_name (pa->field_name) == "__cm_construct")
            {
               long total = 8;
               CmmClass * cc = pa->left != nullptr ? complete_class (class_of_ptr (pa->left->item_type)) : nullptr;
               Sequence <CmmExpr *> cargs;
               if (pc->param_list != nullptr)
                  for (CmmItem * a = pc->param_list->first; a != nullptr; a = a->next)
                     if (CmmExpr * ax = a->toExpr ()) cargs.add (ax);
               if (cc != nullptr && is_cpp_class (cc)) total = total + cpp_plan_temp_bytes (cpp_plan_ctor (cc, cargs));
               CppSubitems sub;
               x->subitems (& sub);
               for (int i = 0; i < sub.nodes.size (); i++)
                  if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
                  {
                     for (CmmItem * s = sect->first; s != nullptr; s = s->next) total = total + cpp_expr_bytes (s);
                  }
                  else total = total + cpp_expr_bytes (sub.nodes [i]);
               return total;
            }
      if (cpp_is_cpp_expr (x))
      {
         CppNode * plan = cpp_plan_expr (x, false);
         long total = cpp_plan_temp_bytes (plan);
         // vnorene vyrazy C-- v planu (argument i + f ()) - odhad: vsechny podrizene uzly
         CppSubitems sub;
         x->subitems (& sub);
         for (int i = 0; i < sub.nodes.size (); i++)
            total = total + cpp_expr_bytes (sub.nodes [i]);
         return total;
      }
   }
   long total = 0;
   if (CmmNewExpr * n = e->toNewExpr ())
      if (n->type1 != nullptr && n->type1->type_spec != nullptr && (n->type1->ptr == nullptr || n->type1->ptr->first == nullptr))
         if (CmmName * name = n->type1->type_spec->toName ())
         {
            CmmClass * cls = cpp_new_class (name);
            if (is_cpp_class (cls))
            {
               Sequence <CmmExpr *> args;
               cpp_args (n->init_list, args);
               total = total + cpp_plan_temp_bytes (cpp_plan_ctor (cls, args));   // new T (...)
            }
            else if (cls != nullptr && n->init_list != nullptr && n->init_list->first != nullptr)
               total = total + cpp_ctor_param_bytes (cls);   // new T (...) of a class of the source
         }
   if (CmmCallExpr * call = e->toCallExpr ())
   {
      // funkce C-- s parametrem tridy C++ hodnotou: kopie argumentu (cpp_arg_addr)
      CmmSimpleDecl * f = called_decl (call);
      CmmItemSect * plist = f != nullptr ? params_of (f) : nullptr;
      if (f != nullptr && ! cpp_is_function (f)) total = total + cpp_ref_param_bytes (f);
      // T (a, b) - a temporary object of a class of the source
      if (call->left != nullptr && (call->left->kind == simpleName || call->left->kind == compoundName))
         if (CmmClass * tc = convClass (call->left->item_decl))
            total = total + cpp_ctor_param_bytes (tc);
      if (plist != nullptr)
         for (CmmItem * p = plist->first; p != nullptr; p = p->next)
            if (CmmSimpleDecl * pd = p->toSimpleDecl ())
            {
               CmmClass * pc = class_of_type (pd->item_type);
               if (pc != nullptr && is_cpp_class (pc) && ! is_ref_decl (pd) && pd->item_type->toPointerDeclarator () == nullptr)
                  total = total + cpp_class_bytes (pc);
            }
      // a call through a pointer to a function (message_hook (level, msg, file_name, ...) with
      // std::string by value): the parameters are not known here - a copy for every argument
      // that is an object
      if (plist == nullptr && cmm_lib_main != "")
         for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
            if (CmmExpr * ax = a->toExpr ())
            {
               total = total + 8;   // (the value of a QFlags <E> passed by its address: cpp_arg_addr_v)
               if (ax->item_type != nullptr && ! is_pointer_type (ax->item_type))
                  if (CmmClass * ac = class_of_type (ax->item_type))
                     if (is_cpp_class (ac)) total = total + cpp_class_bytes (ac);
            }
      // default values of the arguments that the call leaves out (f () with const QString & s =
      // QString ()): the generator evaluates them at the call
      if (plist != nullptr && cmm_lib_main != "")
      {
         int given = 0;
         for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
            if (a->toExpr () != nullptr) given ++;
         int k = 0;
         for (CmmItem * p = plist->first; p != nullptr; p = p->next)
            if (CmmSimpleDecl * pd = p->toSimpleDecl ())
            {
               if (pd->item_name == "" || is_void_param (pd)) continue;
               if (k ++ < given) continue;
               if (CmmExpr * dv = simple_init (pd)) total = total + cpp_expr_bytes (dv);
            }
      }
   }
   CppSubitems sub;
   e->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      total = total + cpp_expr_bytes (sub.nodes [i]);
   return total;
}

/* misto pro cele telo funkce: kazdy docasny objekt vlastni (bez opakovaneho pouziti) */
/* --lib-headers: the temporary objects of the arguments of a function or a constructor of the
   compiled source with parameters const T &, T a class of the library - an argument of another
   type is converted by a constructor of T (cpp_arg_addr): the size of T for every such parameter */
long AsmModule::cpp_ref_param_bytes (CmmSimpleDecl * f, bool values)
{
   long total = 0;
   CmmItemSect * plist = f != nullptr && cmm_lib_main != "" ? params_of (f) : nullptr;
   if (plist != nullptr)
      for (CmmItem * p = plist->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            CmmClass * pc = class_of_type (pd->item_type);
            // (values: also a parameter by value - Item (string t) called as Item (s): the copy
            //  of s the constructor gets; the arguments of a T x (args) are not a call the
            //  walk of the expressions sees)
            if (pc != nullptr && is_cpp_class (pc) && (is_ref_decl (pd) || (values && ! is_pointer_type (pd->item_type))))
               total = total + cpp_class_bytes (complete_class (pc)) + 16;
         }
   return total;
}

/* the same for the constructors of a class of the source: the largest of them */
long AsmModule::cpp_ctor_param_bytes (CmmClass * cls)
{
   long best = 0;
   cls = complete_class (cls);
   if (cls == nullptr || is_cpp_class (cls) || cmm_lib_main == "") return 0;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   for (int i = 0; i < ctors.size (); i++)
   {
      long b = cpp_ref_param_bytes (ctors.get (i), true);
      if (b > best) best = b;
   }
   return best;
}

long AsmModule::cpp_stat_bytes (CmmItem * stat)
{
   if (stat == nullptr || cpp_classes.size () == 0) return 0;
   long total = cpp_expr_bytes (stat);
   if (CmmSimpleDecl * sd = stat->toSimpleDecl ())
      if (sd->construction_list.size () > 0 && ! sd->is_function)
         total = total + cpp_ctor_param_bytes (class_of_type (sd->item_type));   // T x (Qt::black, ...) of a class of the source
   // a hidden variable of the lowering (return Item (s + "!"); => Item cm_tN (s + "!");): its
   // arguments are only in construction_list, which is not a part of the tree the walk above
   // goes over (the arguments of a declaration of the source are)
   if (CmmSimpleDecl * sd = stat->toSimpleDecl ())
      if (! sd->is_function && sd->item_name.substr (0, 3) == "cm_")
         for (int i = 0; i < sd->construction_list.size (); i++)
            total = total + cpp_expr_bytes (sd->construction_list.get (i));
   // lokalni objekty trid C++: konstruktor a jeho argumenty (T x = "text")
   if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      CmmClass * cls = class_of_type (d->item_type);
      if (static_object_array (d) != nullptr) total = total + object_array_bytes (d);
      // (not a parameter without a name: the arguments of T x (y); are read as parameters of a
      // function declarator - QChar status (zero); with a QLatin1Char zero asked for the
      // constructor QLatin1Char () of a variable that does not exist)
      else if (cls != nullptr && is_cpp_class (cls) && ! is_ref_decl (d) &&
               ! (d->item_name == "" && d->declarator != nullptr && d->declarator->kind == emptyDeclarator))
      {
         Sequence <CmmExpr *> cons;
         for (int i = 0; i < d->construction_list.size (); i++) cons.add (d->construction_list.get (i));
         CppNode * plan = cpp_plan_init (cls, simple_init (d), cons);
         total = total + cpp_plan_temp_bytes (plan) + cpp_class_bytes (cls);
      }
   }
   // return objekt tridy C++ (cpp_return): misto pro vysledek typu funkce a docasne objekty
   // jeho vytvoreni (return "#" ve funkci vracejici QString - konverze)
   // (CmmReturnCleanStat - return s rusenim lokalnich objektu, lower-lifetime.cc)
   CmmExpr * ret_expr = nullptr;
   if (CmmReturnStat * r = stat->toReturnStat ()) ret_expr = r->return_expr;
   else if (CmmReturnCleanStat * r = stat->toReturnCleanStat ()) ret_expr = r->return_expr;
   if (ret_expr != nullptr)
   {
      if (cpp_stat_result != nullptr)
      {
         Sequence <CmmExpr *> none;
         // (+ 8: the pointer to the place of the caller kept by cpp_return, an object made in place)
         total = total + cpp_class_bytes (cpp_stat_result) + 8 +
                 cpp_plan_temp_bytes (cpp_plan_init (cpp_stat_result, ret_expr, none));
      }
      else
      {
         CppArg a = cpp_arg (ret_expr);
         if (a.kind == A_OBJ && is_cpp_class (a.cls)) total = total + cpp_class_bytes (a.cls);
      }
   }
   // podrizene prikazy - i polozky sekci (telo bloku: CmmCompoundStat::body je CmmItemSect)
   CppSubitems sub;
   stat->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
   {
      if (CmmItem * s = sub.nodes [i]->toItem ())
      {
         if (s->toExpr () == nullptr)
            total = total + cpp_stat_bytes (s);
      }
      else if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
         for (CmmItem * s = sect->first; s != nullptr; s = s->next)
            if (s->toExpr () == nullptr)
               total = total + cpp_stat_bytes (s);
   }
   return total;
}

long AsmModule::cpp_alloc_temp (CmmClass * cls)
{
   long size = cpp_class_bytes (cls);
   if (cpp_temp_used + size > cpp_temp_size)
      fail ("Internal error: C++ temporary objects exceed frame reservation (asm): " + IntToStr ((int) cpp_temp_used) + " + " + IntToStr ((int) size) + " > " + IntToStr ((int) cpp_temp_size) + " (" + cls->item_name + ")");
   long off = cpp_temp_base + cpp_temp_used;
   cpp_temp_used += size;
   return off;
}

/* 8 bytes in the place of temporaries (QFlags of Qt 4 passed or returned by address) */
long AsmModule::cpp_alloc_bytes (long size)
{
   if (cpp_temp_used + size > cpp_temp_size)
      fail ("Internal error: C++ temporary values exceed frame reservation (asm)");
   long off = cpp_temp_base + cpp_temp_used;
   cpp_temp_used += size;
   return off;
}

static Memory cpp_frame (long off)
{
   Memory m = mem_reg (rbp);
   m.offset = off;
   return m;
}

/* destruktor objektu tridy cls na adrese v registru addr_reg (zarovnani zasobniku) */
void AsmModule::cpp_dtor_at (CmmClass * cls, int addr_reg)
{
   CmmSimpleDecl * dtor = cpp_dtor (cls);
   if (dtor == nullptr)
      for (CmmClass * c = complete_class (base_class (cls)); c != nullptr && dtor == nullptr; c = complete_class (base_class (c)))
         dtor = cpp_dtor (c);
   // (library class without a declared destructor: the implicit one, when members or bases need it)
   string dsym = dtor != nullptr ? cpp_symbol (dtor) : string ("");
   if (cmm_lib_main != "" && cpp_dtor (cls) == nullptr)
      dsym = cpp_needs_dtor (cls) ? cpp_special_symbol (cls, "D1Ev") : string ("");
   if (dsym == "") return;
   if (cmm_lib_main != "" && cpp_dtor (cls) == nullptr) lib_implicit_dtor (cls);   // made by this unit
   if (addr_reg != rdi) a_mov_rr (rdi, addr_reg);
   bool pad = (depth % 2) != 0;
   if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
   cpp_call_symbol (dsym);
   if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
}

/* odhad poctu priznaku: volani v podminenych castech (pravy operand &&, ||, vetve ?:) - docasne
   objekty vznikaji u volani (vysledek, konverze argumentu: 1 + pocet argumentu); kazdy ma priznak
   (8 bajtu). I bez trid C++: vysledek funkce C-- objektem (cm_drop). */
long AsmModule::cpp_cond_nodes (CmmBasic * b, bool cond)
{
   if (b == nullptr) return 0;
   // (return with a cleanup, lower-lifetime.cc: its expression is not among the subitems)
   if (CmmReturnCleanStat * rc = b->toReturnCleanStat ()) return cpp_cond_nodes (rc->return_expr, cond);
   CmmExpr * e = b->toExpr ();
   long n = 0;
   if (cond && e != nullptr && (e->kind == callExpr || e->kind == newExpr))
   {
      n = 1;
      if (CmmCallExpr * call = e->toCallExpr ())
         if (call->param_list != nullptr)
            for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) n ++;
   }
   // (an operator of a class is a call too: a + b, region & mask, list [i])
   if (cond && e != nullptr && e->toBinaryExpr () != nullptr && cpp_kind_op (e->kind) != "") n = n + 3;
   if (cond && e != nullptr && e->kind == indexExpr) n = n + 2;
   if (e != nullptr && (e->kind == logAndExpr || e->kind == logOrExpr))
   {
      CmmBinaryExpr * be = e->toBinaryExpr ();
      return n + cpp_cond_nodes (be->left, cond) + cpp_cond_nodes (be->right, true);
   }
   if (e != nullptr && e->kind == condExpr)
   {
      CmmAssignmentExpr * c = e->toAssignmentExpr ();
      return n + cpp_cond_nodes (c->left, cond) + cpp_cond_nodes (c->middle, true) + cpp_cond_nodes (c->right, true);
   }
   CppSubitems sub;
   b->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
      {
         for (CmmItem * s = sect->first; s != nullptr; s = s->next)
            n = n + cpp_cond_nodes (s, cond);
      }
      else
         n = n + cpp_cond_nodes (sub.nodes [i], cond);
   return n;
}

/* zivy docasny objekt (destruktor na konci vyrazu); v podminene casti vyrazu s priznakem:
   nastavi se zde (v podminene vetvi), cpp_full_end rusi jen vytvoreny (qedit bez argumentu:
   argc > 1 && readFile (argv [1]) - QString z argv [1] nevznikl) */
void AsmModule::cpp_live_add (long off, CmmClass * cls, int desc)
{
   long flag = 0;
   if (cpp_cond_depth > 0)
   {
      if (cpp_flag_used + 8 > cpp_flag_size) fail ("Internal error: conditional C++ temporaries exceed flag reservation (asm)");
      flag = cpp_flag_base + cpp_flag_used;
      cpp_flag_used += 8;
      Memory fm = cpp_frame (flag);
      a_store_imm (fm, 1);
   }
   cpp_live_off.add (off);
   cpp_live_cls.add (cls);
   cpp_live_managed.add (desc);
   cpp_live_flag.add (flag);
}

/* priznaky = 0 pri vstupu do funkce (po destruktoru se nuluji znovu) */
void AsmModule::cpp_zero_flags ()
{
   for (long k = 0; k < cpp_flag_size; k += 8)
   {
      Memory fm = cpp_frame (cpp_flag_base + k);
      a_store_imm (fm, 0);
   }
}

/* zacatek celeho vyrazu: znacka zivych docasnych objektu */
int AsmModule::cpp_full_begin ()
{
   return cpp_live_off.size ();
}

/* konec celeho vyrazu: destruktory docasnych objektu (od posledniho); keep_result -
   vysledek v rax se zachova */
void AsmModule::cpp_full_end (int mark, bool keep_result)
{
   if (cpp_live_off.size () <= mark) return;
   if (keep_result) { a_push (rax); depth ++; }
   for (int i = cpp_live_off.size () - 1; i >= mark; i--)
   {
      Memory m = cpp_frame (cpp_live_off [i]);
      int skip = -1;
      if (cpp_live_flag [i] != 0)   // podmineny: jen kdyz vznikl
      {
         Memory fm = cpp_frame (cpp_live_flag [i]);
         skip = new_label ();
         a_load (rdi, fm);
         a_test_rr (rdi, rdi);
         a_jcc (C_E, skip);
         a_store_imm (fm, 0);
      }
      if (cpp_live_managed [i] != 0)
      {
         // vysledek volani (objekt C--), ktery se nepresunul: cm_drop
         obj_drop (m, cpp_live_cls [i]);
      }
      else if (cpp_live_cls [i] != nullptr && ! is_cpp_class (complete_class (cpp_live_cls [i])))
      {
         // the result of a method of a class of a header that is an object of a class of the
         // source (QRenderRule of QStyleSheetStyle::renderRule): its destructor of the unit
         ObjLoc loc;
         loc.mem = m;
         destruct_object (loc, complete_class (cpp_live_cls [i]));
      }
      else
      {
         a_lea (rdi, m);
         cpp_dtor_at (cpp_live_cls [i], rdi);
      }
      if (skip >= 0) a_bind (skip);
   }
   if (keep_result) { a_pop (rax); depth --; }
   while (cpp_live_off.size () > mark)
   {
      cpp_live_off.pop ();
      cpp_live_cls.pop ();
      cpp_live_managed.pop ();
      cpp_live_flag.pop ();
   }
}

/* konec deklarace: jen nepresunute vysledky volani - spravovane objekty (tridy zdroje)
   - cm_drop; docasne objekty C++ zustanou (rusi je cpp_local) */
void AsmModule::cpp_full_end_desc (int mark)
{
   int keep = mark;
   for (int i = mark; i < cpp_live_off.size (); i++)
   {
      if (cpp_live_managed [i] != 0)
      {
         if (cpp_live_flag [i] != 0)
            fail ("Conditional object result in a declaration is not supported (asm)");
         Memory m = cpp_frame (cpp_live_off [i]);
         obj_drop (m, cpp_live_cls [i]);
         continue;
      }
      cpp_live_off [keep] = cpp_live_off [i];
      cpp_live_cls [keep] = cpp_live_cls [i];
      cpp_live_managed [keep] = cpp_live_managed [i];
      cpp_live_flag [keep] = cpp_live_flag [i];
      keep ++;
   }
   while (cpp_live_off.size () > keep)
   {
      cpp_live_off.pop ();
      cpp_live_cls.pop ();
      cpp_live_managed.pop ();
      cpp_live_flag.pop ();
   }
}

/* trivial object by value (ABI of System V): the object of at most 16 bytes is passed and
   returned in registers - an eightbyte with only float / double members in an xmm register,
   another one in an integer register; a larger object in memory (result 0) */
void AsmModule::cpp_classify_fields (CmmClass * cls, long base, bool has_int [2], bool has_real [2], int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20) return;
   LibLayout * l = cpp_header_kind (cls) ? cpp_lib_layout (cls) : nullptr;
   if (l != nullptr)
      for (int i = 0; i < l->bases.size (); i ++)
         cpp_classify_fields (l->bases.get (i), base + l->base_offsets.get (i), has_int, has_real, depth + 1);
   else if (base_class (cls) != nullptr)
      cpp_classify_fields (base_class (cls), base, has_int, has_real, depth + 1);
   if (l != nullptr && l->polymorphic) has_int [0] = true;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_field (f))
         {
            long off = base + c_field_offset (f);
            CmmType * t = strip_ref (f->item_type);
            long count = 1;
            while (t != nullptr && t->toArrayDeclarator () != nullptr)
            {
               long long n = 1;
               const_value (t->toArrayDeclarator ()->lim, n);
               count = count * (long) n;
               t = strip_ref (t->toArrayDeclarator ()->type_from);
            }
            if (is_ref_decl (f)) { if (off / 8 < 2) has_int [off / 8] = true; continue; }
            CmmClass * fc = t != nullptr ? class_of_type (t) : nullptr;
            long size = t != nullptr ? type_size (t) : 8;
            if (size <= 0) size = 1;
            for (long k = 0; k < count; k ++)
            {
               long at = off + k * size;
               if (fc != nullptr) cpp_classify_fields (fc, at, has_int, has_real, depth + 1);
               else if (at / 8 < 2)
               {
                  if (is_real_type (t)) has_real [at / 8] = true;
                  else has_int [at / 8] = true;
               }
            }
         }
}

int AsmModule::cpp_classify (CmmClass * cls, int kinds [2])
{
   cls = complete_class (cls);
   kinds [0] = 0;
   kinds [1] = 0;
   long size = cpp_class_bytes (cls);
   if (size > 16) return 0;
   bool has_int [2] = { false, false };
   bool has_real [2] = { false, false };
   cpp_classify_fields (cls, 0, has_int, has_real, 0);
   for (int k = 0; k < 2; k ++)
      kinds [k] = has_real [k] && ! has_int [k] ? 1 : 0;
   return size > 8 ? 2 : 1;
}

/* hodnota argumentu na zasobnik; kinds: 0 registr celych cisel, 1 xmm */
void AsmModule::cpp_push_value (CppNode * n, int avail, Sequence <int> & kinds)
{
   if (n->by_value && n->ptype.cls != nullptr && is_cpp_class (n->ptype.cls))
   {
      // trivialni objekt hodnotou: osmibajty z adresy objektu
      // (an object larger than 16 bytes: all its eightbytes on the stack - kind 2)
      cpp_exec (n, avail);
      int ek [2];
      int nb = cpp_classify (n->ptype.cls, ek);
      int count = nb > 0 ? nb : (int) (cpp_class_bytes (complete_class (n->ptype.cls)) / 8);
      a_mov_rr (r11, rax);
      for (int k = 0; k < count; k++)
      {
         Memory m = mem_reg (r11);
         m.offset = 8 * k;
         a_load (rax, m);
         a_push (rax); depth ++;
         kinds.add (nb > 0 ? ek [k] : 2);
      }
      return;
   }
   cpp_exec (n, avail);
   if (n->spill && n->kind != CN_VALUE)
   {
      // the value of a call (conversion operator) for a parameter passed by address
      Memory sm = cpp_frame (cpp_alloc_bytes (8));
      a_store (sm, rax);
      a_lea (rax, sm);
   }
   bool real = false;
   // (a value put to a temporary for a const double & is an address: QGradientStop (0.5, color)
   // had the address in a register of numbers in floating point)
   if (n->kind == CN_VALUE && ! n->spill)
   {
      if (n->ptype.kind == T_REAL && n->ptype.ptr == 0 && ! n->ptype.ref) real = true;
      else if ((n->ptype.kind == T_VOID || (n->ptype.kind == T_OTHER && n->ptype.base == "" && n->ptype.cls == nullptr)) &&
               n->ptype.ptr == 0 && ! n->ptype.ref && n->expr != nullptr && is_real_type (n->expr->item_type))
         real = true;   // ... (printf ("%g", x): an argument after the parameters has no type of a parameter)
   }
   a_push (rax); depth ++;
   // (a parameter float of a function of a library - tt_set_size (font, 13) of toaru/text.h, a
   // QVector3D of Qt: single precision in its register, kind 3; a value is a double here)
   bool single = real && n->ptype.kind == T_REAL && n->ptype.ptr == 0 && ! n->ptype.ref && n->ptype.base == "float";
   kinds.add (single ? 3 : (real ? 1 : 0));
}

/* volani: self_off - this je docasny objekt / promenna v ramci (konstruktor), jinak n->self;
   into_off - vysledek-objekt do promenne v ramci (T x = f ()) */
static long cpp_none_off = 1;   // zadne misto (posuny v ramci jsou zaporne)
static long cpp_ptr_off = 3;    // this is the pointer kept in the frame at cpp_self_ptr (placement new: evaluated once)
static long cpp_loc_off = 2;    // this is the object at cpp_self_loc (a global object constructed in its place)

void AsmModule::cpp_call_node (CppNode * n, long self_off, int avail)
{
   // the check of Q_OBJECT in qobject_cast <T> (reinterpret_cast <T> (0)->qt_check_for_QOBJECT_macro
   // (* reinterpret_cast <T> (object)), an instance of a member template that has no code): nothing
   if (n->kind == CN_CALL && n->symbol.find ("qt_check_for_QOBJECT_macro") != string::npos) { a_mov_ri (rax, 0); return; }
   Sequence <int> kinds;
   long sret_off = cpp_none_off;
   bool flags = n->kind == CN_CALL && n->res == CR_FLAGS;
   bool sret = (n->kind == CN_CALL && n->res == CR_SRET) || flags;
   long sret_ptr = 0;   // the result goes to the place whose address is in this frame slot (cpp_return)
   if (sret && ! flags && cpp_sret_ptr != 0)
   {
      sret_ptr = cpp_sret_ptr;
      cpp_sret_ptr = 0;   // (not for the calls among the arguments)
      Memory m = cpp_frame (sret_ptr);
      a_load (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   else if (sret)
   {
      if (flags) sret_off = cpp_alloc_bytes (8);
      else sret_off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
      Memory m = cpp_frame (sret_off);
      a_lea (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   if (self_off == cpp_loc_off && cpp_self_loc != nullptr)
   {
      lea_loc (rax, * cpp_self_loc);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   else if (self_off == cpp_ptr_off)
   {
      Memory m = cpp_frame (cpp_self_ptr);
      a_load (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   else if (self_off != cpp_none_off)
   {
      Memory m = cpp_frame (self_off);
      a_lea (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   else if (n->self != nullptr)
   {
      cpp_exec (n->self, avail);
      // the object is the result of a call (while (std::getline (f, line)): operator bool of the
      // virtual base std::basic_ios of the stream that getline returns): the offset of the base
      if (n->self->kind == CN_CALL && n->self->offset > 0) cpp_add_base_offset (rax, n->self->offset);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   for (int i = 0; i < n->args.size (); i++)
      cpp_push_value (n->args [i], avail, kinds);

   int nxmm = 0;
   int drop = cpp_load_args (kinds, nxmm);   // registry, argumenty na zasobniku, zarovnani
   a_call_sret (sret);
   if (n->varargs) a_mov_ri (rax, nxmm);
   if (n->vindex >= 0)
   {
      int this_reg = sret ? rsi : rdi;
      Memory vm = mem_reg (this_reg);
      a_load (r11, vm);
      Memory sm = mem_reg (r11);
      sm.offset = 8 * n->vindex;
      a_load (r11, sm);
      a_call_r (r11);
   }
   else if (n->symbol == "")
   {
      // trivialni kopie (T x = y, x = y): rdi cil, rsi zdroj
      // (no argument: an object of a class without constructors - nothing to do)
      if (n->cls != nullptr && n->args.size () > 0) copy_object (rdi, rsi, cpp_class_exact (n->cls), r11);
      a_mov_rr (rax, rdi);
   }
   else
      cpp_call_symbol (n->symbol);
   a_call_args (0);   // (no call: a copy of the bytes)
   a_call_sret (false);
   a_op_ri (OP_ADD, rsp, 8 * drop);
   depth -= drop;

   if (n->kind == CN_CTOR) return;
   switch (n->res)
   {
      case CR_VOID:
         break;
      case CR_INT:
         if (n->func != nullptr) fit_int (rax, result_type (n->func), true);
         // an enum or QFlags (not a simple type for fit_int): an int in eax, the upper half
         // of rax is not defined
         if (n->rtype.ptr == 0 && ! n->rtype.ref && (n->rtype.is_enum || n->rtype.is_flags))
         {
            a_shift_ri (true, rax, 32);
            a_shift_ri (false, rax, 32);
         }
         break;
      case CR_REAL:
         if (n->rtype.kind == T_REAL && n->rtype.ptr == 0 && n->rtype.base == "float") a_cvt_x (true, 0);   // a float result: to a double
         a_movq_rx (rax, 0);
         break;
      case CR_REF:
         if (! n->keep_addr && ! cpp_is_object (n->rtype) && n->func != nullptr)
         {
            // reference na skalar / ukazatel: hodnota (result_type - ukazatel na typ)
            CmmType * rt = result_type (n->func);
            CmmType * vt = rt != nullptr && rt->toPointerDeclarator () != nullptr ? rt->toPointerDeclarator ()->type_from : nullptr;
            // (a reference to an object of a class of the source - list.at (i) of a QList
            // <QShortcutEntry>: the address is the value of the object. Its first 8 bytes
            // were loaded and used as the address.)
            if (vt != nullptr && ! is_value_type (vt)) { Memory m = mem_reg (rax); load (rax, m, vt); }
         }
         break;
      case CR_TRIVIAL:
      {
         long off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
         // (integer eightbytes in rax, rdx; float / double eightbytes in xmm0, xmm1)
         int ek [2];
         int nb = cpp_classify (n->cls, ek);
         Memory m = cpp_frame (off);
         int ngp = 0, nx = 0;
         for (int k = 0; k < nb; k ++)
         {
            Memory mk = cpp_frame (off + 8 * k);
            if (ek [k] == 1)
            {
               a_movq_rx (r11, nx ++);
               a_store (mk, r11);
            }
            else
               a_store (mk, ngp ++ == 0 ? rax : rdx);
         }
         a_lea (rax, m);
         break;
      }
      case CR_FLAGS:
      {
         // the int of the returned QFlags <E>
         Memory m = cpp_frame (sret_off);
         a_load (rax, m);
         a_shift_ri (true, rax, 32);
         a_shift_ri (false, rax, 32);
         break;
      }
      case CR_SRET:
      {
         if (sret_ptr != 0)
         {
            Memory pm = cpp_frame (sret_ptr);
            a_load (rax, pm);
            break;
         }
         Memory m = cpp_frame (sret_off);
         a_lea (rax, m);
         if (n->offset == 0 || n->offset > 0)   // docasny objekt (ne promenna): destruktor na konci vyrazu
         {
            cpp_live_add (sret_off, n->cls, 0);
         }
         break;
      }
   }
}

/* argumenty (polozky na zasobniku v poradi kinds, posledni nahore) do registru podle ABI;
   dalsi celociselne argumenty (vic nez 6) zkopirovane pod ne na zasobnik v poradi;
   zarovnani rsp na 16; vraci pocet osmibajtu, ktere se po volani odeberou */
int AsmModule::cpp_load_args (Sequence <int> & kinds, int & nxmm)
{
   int n = kinds.size ();
   Sequence <int> regs;        // registr nebo -1 (zasobnik)
   int ngp = 0;
   nxmm = 0;
   int nstack = 0;
   for (int i = 0; i < n; i++)
      if ((kinds [i] == 1 || kinds [i] == 3) && nxmm < 8) regs.add (100 + nxmm ++);
      else if (kinds [i] == 0 && ngp < 6) regs.add (PARAM_REGS [ngp ++]);
      else { regs.add (-1); nstack ++; }
   int pad = ((depth + nstack) % 2) != 0 ? 1 : 0;
   int below = nstack + pad;
   if (below > 0) { a_op_ri (OP_SUB, rsp, 8 * below); depth += below; }
   // polozka i je na [rsp + 8 * below + 8 * (n - 1 - i)]
   int k = 0;
   for (int i = 0; i < n; i++)
      if (regs [i] < 0)
      {
         Memory src = mem_reg (rsp); src.offset = 8 * below + 8 * (n - 1 - i);
         a_load (r11, src);
         Memory dst = mem_reg (rsp); dst.offset = 8 * k ++;
         a_store (dst, r11);
      }
   for (int i = 0; i < n; i++)
   {
      Memory src = mem_reg (rsp); src.offset = 8 * below + 8 * (n - 1 - i);
      if (regs [i] >= 100)
      {
         a_load (r11, src);
         a_movq_xr (regs [i] - 100, r11);
         if (kinds [i] == 3) a_cvt_x (false, regs [i] - 100);   // float: cvtsd2ss
      }
      else if (regs [i] >= 0) a_load (regs [i], src);
   }
   a_call_args (nstack);   // (ARM64, RISC-V: the arguments 7, 8 to registers at the call)
   return n + below;
}

int AsmModule::cpp_thunk_label (string name)
{
   if (! cpp_thunk_labels.contains (name))
      cpp_thunk_labels [name] = named_label (name, true);
   return cpp_thunk_labels [name];
}

/* vykonani uzlu planu, vysledek v rax (objekt: adresa) */
/* the address of a base from the address of an object (in r): a constant offset, or - a virtual
   base (std::basic_ios of a stream) - the offset kept in the virtual table of the object, before
   the offset to top (a class with one virtual base: the word at - 24) */
void AsmModule::cpp_add_base_offset (int r, long offset)
{
   if (offset >= CPP_VBASE)
   {
      Memory vm = mem_reg (r);
      a_load (r11, vm);                 // the pointer to the virtual table
      Memory om = mem_reg (r11);
      om.offset = -24;
      a_load (r11, om);
      a_op_rr (OP_ADD, r, r11);
      offset = offset - CPP_VBASE;
   }
   if (offset > 0) a_op_ri (OP_ADD, r, offset);
}

void AsmModule::cpp_exec (CppNode * n, int avail)
{
   int all = avail | CALLER;
   switch (n->kind)
   {
      case CN_VALUE:
      {
         count_expr (n->expr);   // i vychozi hodnota parametru (neni ve stromu prikazu)
         gen (n->expr, rax, all);
         if (n->ptype.kind == T_REAL && n->ptype.ptr == 0 && ! is_real_type (n->expr->item_type))
            to_double (rax, n->expr->item_type);
         if (n->offset > 0)
         {
            int skip = new_label ();
            a_test_rr (rax, rax);
            a_jcc (C_E, skip);
            cpp_add_base_offset (rax, n->offset);
            a_bind (skip);
         }
         if (n->spill)
         {
            if (n->ptype.kind == T_REAL && n->ptype.ptr == 0 && n->ptype.base == "float")
               fail ("Unsupported temporary for a parameter const float & (asm), line " + IntToStr (n->expr->src_line));
            Memory sm = cpp_frame (cpp_alloc_bytes (8));
            a_store (sm, rax);
            a_lea (rax, sm);
         }
         break;
      }
      case CN_ADDR:
         count_expr (n->expr);
         gen_addr (n->expr, rax, all);
         if (n->offset > 0) cpp_add_base_offset (rax, n->offset);
         break;
      case CN_ZERO:
         if (n->cls != nullptr)
         {
            long off = cpp_alloc_temp (n->cls);
            for (long k = 0; k < cpp_class_bytes (n->cls); k += 8)
            {
               Memory m = cpp_frame (off + k);
               a_store_imm (m, 0);
            }
            Memory m = cpp_frame (off);
            a_lea (rax, m);
         }
         else
            a_mov_ri (rax, 0);
         break;
      case CN_CTOR:
      {
         long off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
         if (n->symbol == "" && n->args.size () == 0)
         {
            // object of a class without constructors: not initialized
         }
         else if (n->symbol == "")
         {
            // trivialni kopie z adresy argumentu
            cpp_exec (n->args [0], avail);
            a_mov_rr (rsi, rax);
            Memory m = cpp_frame (off);
            a_lea (rdi, m);
            copy_object (rdi, rsi, cpp_class_exact (n->cls), r11);
         }
         else
            cpp_call_node (n, off, avail);
         if (n->offset == 0 || n->offset > 0)
            if (cpp_dtor (n->cls) != nullptr || cpp_needs_dtor (n->cls))
            {
               cpp_live_add (off, n->cls, 0);
            }
         Memory m = cpp_frame (off);
         a_lea (rax, m);
         break;
      }
      case CN_CALL:
         cpp_call_node (n, cpp_none_off, avail);
         break;
   }
}

/* vyraz s tridou C++ => kod (vysledek v t; objekt: adresa) */
bool AsmModule::cpp_gen (CmmExpr * e, int t, int avail, bool want_addr)
{
   if (cpp_classes.size () == 0 || ! cpp_is_cpp_expr (e)) return false;
   CppNode * plan = cpp_plan_expr (e, want_addr);
   if (plan == nullptr) return false;
   if (want_addr && plan->kind == CN_CALL && plan->res == CR_REF) plan->keep_addr = true;   // sz.rwidth () = w
   cpp_exec (plan, avail);
   if (t != rax) a_mov_rr (t, rax);
   return true;
}

/* lokalni objekt tridy C++: konstrukce primo do promenne, destruktor na konci bloku */
void AsmModule::cpp_local (CmmSimpleDecl * decl)
{
   CmmClass * cls = complete_class (class_of_type (decl->item_type));
   AsmVar * v = var_of (decl);
   Memory vm = var_mem (v);
   long off = vm.offset;
   Sequence <CmmExpr *> cons;
   for (int i = 0; i < decl->construction_list.size (); i++)
   {
      cons.add (decl->construction_list.get (i));
      count_expr (decl->construction_list.get (i));
   }
   // Sender s = { sender, signal, 1 }; - a structure of a library header with a list of values
   // (the list was left out without any error: the object stayed as the stack was)
   if (decl->init != nullptr && decl->init->value != nullptr)
      if (CmmInitList * list = decl->init->value->toInitList ())
      {
         if (cons.size () > 0 || cpp_nontrivial (cls))
            fail ("Unsupported list of values for an object of the class " + cls->item_name + " (asm), line " + IntToStr (decl->src_line));
         zero_mem (vm, cpp_class_bytes (cls));
         init_local (vm, decl->item_type, list);
         return;
      }
   CmmExpr * value = simple_init (decl);
   if (value != nullptr) count_expr (value);
   int mark = cpp_full_begin ();
   // std::string t = text (5); with a function of the source: the result is made in the variable
   // (it was made in a place of the frame, copied by the copy constructor and destroyed)
   if (cons.size () == 0 && ! v->global)
      if (CmmCallExpr * dc = direct_result (value, cls))
      {
         ret_direct_call = dc;
         ret_direct_off = off;
         gen (value, rax, ALL_REGS);
         if (ret_direct_call != nullptr) fail ("Internal error: the result of the call was not made in the variable " + decl->item_name + " (asm)");
         cpp_full_end (mark, false);
         return;
      }
   CppNode * plan = cpp_plan_init (cls, value, cons);
   plan->offset = off;              // cil: promenna (konstruktor, sret, trivialni vysledek)
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);   // destruktor (D1): CmmDestroyStat (lower-lifetime.cc)
}

/* The local object that every return of the function gives (nrvo_decl, nrvo_scan): it is made
   in the place of the result - the variable holds the address that the caller gave, as a
   reference does. A constructor is called for that address, a function that returns the
   object gets it as the place of its result; any other value is made in the frame and its
   bytes are moved (as cpp_return does with such a value). */
void AsmModule::cpp_local_result (CmmSimpleDecl * decl)
{
   CmmClass * cls = complete_class (class_of_type (decl->item_type));
   AsmVar * v = var_of (decl);
   if (ret_var == nullptr || v == nullptr || ! v->is_ref || v->global) fail ("Internal error: the variable " + decl->item_name + " in the place of the result (asm)");
   Sequence <CmmExpr *> cons;
   for (int i = 0; i < decl->construction_list.size (); i++)
   {
      cons.add (decl->construction_list.get (i));
      count_expr (decl->construction_list.get (i));
   }
   CmmExpr * value = simple_init (decl);
   if (value != nullptr) count_expr (value);
   int mark = cpp_full_begin ();
   Memory rm = var_mem (ret_var);
   a_load (rax, rm);
   Memory sm = mem_reg (rbp);
   sm.offset = v->offset;
   a_store (sm, rax);
   CppNode * plan = cpp_plan_init (cls, value, cons);
   if (plan->kind == CN_CTOR && plan->symbol != "" && plan->self == nullptr)
   {
      long save_ptr = cpp_self_ptr;
      cpp_self_ptr = v->offset;
      cpp_call_node (plan, cpp_ptr_off, ALL_REGS);
      cpp_self_ptr = save_ptr;
   }
   else if (plan->kind == CN_CALL && plan->res == CR_SRET)
   {
      cpp_sret_ptr = v->offset;
      cpp_call_node (plan, cpp_none_off, ALL_REGS);
      cpp_sret_ptr = 0;
   }
   else
   {
      long tmp = cpp_alloc_temp (cls);
      plan->offset = tmp;
      cpp_exec (plan, ALL_REGS);
      Memory src = cpp_frame (tmp);
      a_lea (rsi, src);
      Memory dm = mem_reg (rbp);
      dm.offset = v->offset;
      a_load (rdi, dm);
      copy_object (rdi, rsi, cpp_class_exact (cls), r11);
   }
   cpp_full_end (mark, false);
   nrvo_made = true;
}

/* globalni objekt tridy C++ (zacatek main): konstrukce do docasneho mista v ramci
   a presun bajtu do promenne (objekty Qt jsou premistitelne), destruktor na konci main */
void AsmModule::cpp_global (CmmSimpleDecl * decl, ObjLoc loc)
{
   CmmClass * cls = complete_class (class_of_type (decl->item_type));
   Sequence <CmmExpr *> cons;
   for (int i = 0; i < decl->construction_list.size (); i++)
   {
      cons.add (decl->construction_list.get (i));
      count_expr (decl->construction_list.get (i));
   }
   CmmExpr * value = simple_init (decl);
   if (value != nullptr) count_expr (value);
   int mark = cpp_full_begin ();
   CppNode * plan = cpp_plan_init (cls, value, cons);
   // a constructor: called for the object itself. (It was called for a temporary whose bytes
   // were then copied - an object that holds its own address, as std::map of Dictionary <K, V>,
   // was broken: editor_cache of qview/code-utils.cc.)
   if (plan->kind == CN_CTOR && plan->symbol != "")
   {
      cpp_self_loc = & loc;
      cpp_call_node (plan, cpp_loc_off, ALL_REGS);
      cpp_self_loc = nullptr;
      cpp_full_end (mark, false);
      return;
   }
   long tmp = cpp_alloc_temp (cls);
   plan->offset = tmp;
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);
   Memory src = cpp_frame (tmp);
   a_lea (rsi, src);
   lea_loc (rdi, loc);
   copy_object (rdi, rsi, cpp_class_exact (cls), r11);
}

/* static T x (args); in a function, T a class of C++ (--lib-headers: static QString result; of
   qws_dataDir ()): constructed when the declaration is passed for the first time (a guard in
   the data), the destructor registered by __cxa_atexit. (The object was not constructed at all:
   a QString of zero bytes, a crash at its first use.) */
void AsmModule::cpp_static_local (CmmSimpleDecl * decl)
{
   AsmVar * v = var_of (decl);
   int guard = new_label ();
   guard_labels.add (guard);
   Memory g; g.base = NO_REG; g.label = guard; g.size = 8;
   int skip = new_label ();
   a_load (rax, g);
   a_test_rr (rax, rax);
   a_jcc (C_NE, skip);
   a_store_imm (g, 1);
   ObjLoc loc;
   loc.mem = var_mem (v);
   cpp_global (decl, loc);
   if (global_needs_dtor (decl->item_type))
   {
      int fl = named_label ("cm_static_fini_" + decl->item_name + "_" + IntToStr (guard), true);
      DtorVar dv;
      dv.loc = loc;
      dv.type = decl->item_type;
      Sequence <DtorVar> list;
      list.add (dv);
      add_pending_fini (fl, list);
      Memory f; f.base = NO_REG; f.label = fl;
      a_lea (rdi, f);
      a_mov_ri (rsi, 0);
      a_mov_ri (rdx, 0);
      a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
      a_call_extern ("__cxa_atexit");
      a_op_ri (OP_ADD, rsp, 8);
   }
   a_bind (skip);
}

/* place for the temporary objects of the values of global arrays of objects */
long AsmModule::global_arrays_bytes ()
{
   long total = 0;
   for (int i = 0; i < global_arrays.size (); i++)
      total = total + object_array_bytes (global_arrays.get (i));
   return total;
}

/* static T a [n] = { ... }; in a function, T a class of C++ (static const string table [118] of
   CmmLexer::conv): nullptr = another declaration */
CmmClass * AsmModule::static_object_array (CmmSimpleDecl * d)
{
   if (cmm_lib_main == "" || d == nullptr || d->is_function || ! is_static_decl (d) || is_ref_decl (d)) return nullptr;
   if (c_float_abi ()) return nullptr;   // a source of C: no objects of C++ (constant data)
   if (d->init == nullptr || d->init->value == nullptr || d->init->value->toInitList () == nullptr) return nullptr;
   long long acount = 0;
   CmmClass * ac = cpp_array_class (d->item_type, acount);
   if (ac == nullptr || ! is_cpp_class (ac)) return nullptr;
   CmmInitList * values = d->init->value->toInitList ();
   if (values->first == nullptr) return nullptr;
   for (CmmInitItem * it = values->first; it != nullptr; it = it->next)
      if (it->toInitSimple () == nullptr) return nullptr;   // (lists of lists: constant data of structs)
   return ac;
}

/* the array is filled when its declaration is passed for the first time (a guard in the data,
   as cpp_static_local). (The elements were zero bytes or pointers into the frame of the first
   call.) The elements are not destroyed at the end of the program, as those of global arrays. */
void AsmModule::cpp_static_local_array (CmmSimpleDecl * decl)
{
   int guard = new_label ();
   guard_labels.add (guard);
   Memory g; g.base = NO_REG; g.label = guard; g.size = 8;
   int skip = new_label ();
   a_load (rax, g);
   a_test_rr (rax, rax);
   a_jcc (C_NE, skip);
   a_store_imm (g, 1);
   init_object_array (decl);
   a_bind (skip);
}

long AsmModule::object_array_bytes (CmmSimpleDecl * d)
{
   long total = 0;
   {
      long long acount = 0;
      CmmClass * ac = complete_class (cpp_array_class (d->item_type, acount));
      CmmInitList * list = d->init->value->toInitList ();
      Sequence <CmmExpr *> none;
      for (CmmInitItem * it = list != nullptr ? list->first : nullptr; it != nullptr; it = it->next)
         if (CmmInitSimple * one = it->toInitSimple ())
            total = total + cpp_class_bytes (ac) + cpp_plan_temp_bytes (cpp_plan_init (ac, one->inner_expr, none)) +
                    cpp_expr_bytes (one->inner_expr);
      total = total + acount * (cpp_class_bytes (ac) + 64);   // (elements without a value)
   }
   return total;
}

/* const QColor table [n] = { a, b, ... }: every element is made from its value in a temporary
   object and moved to its place (as a global object, cpp_global); the elements without a value
   get their default constructor */
void AsmModule::init_global_arrays ()
{
   for (int i = 0; i < global_arrays.size (); i++)
      init_object_array (global_arrays.get (i));
}

void AsmModule::init_object_array (CmmSimpleDecl * d)
{
   {
      long long acount = 0;
      CmmClass * ac = complete_class (cpp_array_class (d->item_type, acount));
      long es = type_size (elem_type (d->item_type));
      CmmInitList * list = d->init->value->toInitList ();
      long long k = 0;
      for (CmmInitItem * it = list != nullptr ? list->first : nullptr; it != nullptr && k < acount; it = it->next, k ++)
      {
         CmmInitSimple * one = it->toInitSimple ();
         if (one == nullptr || one->inner_expr == nullptr)
            fail ("Unsupported value of a global array of objects of " + ac->item_name + " (asm), line " + IntToStr (d->src_line));
         CmmExpr * value = one->inner_expr;
         count_expr (value);
         Sequence <CmmExpr *> none;
         ObjLoc loc;
         loc.mem = var_mem (own_var (d));
         loc.mem.offset += k * es;
         int mark = cpp_full_begin ();
         CppNode * plan = cpp_plan_init (ac, value, none);
         // a constructor: called for the element itself, as cpp_global (a std::string with a short
         // text holds the address of its own bytes: the elements pointed to the temporary object)
         if (plan->kind == CN_CTOR && plan->symbol != "")
         {
            cpp_self_loc = & loc;
            cpp_call_node (plan, cpp_loc_off, ALL_REGS);
            cpp_self_loc = nullptr;
            cpp_full_end (mark, false);
            continue;
         }
         long tmp = cpp_alloc_temp (ac);
         plan->offset = tmp;
         cpp_exec (plan, ALL_REGS);
         cpp_full_end (mark, false);
         Memory src = cpp_frame (tmp);
         a_lea (rsi, src);
         lea_loc (rdi, loc);
         copy_object (rdi, rsi, cpp_class_exact (ac), r11);
      }
      for (; k < acount; k ++)
         if (cpp_needs_default_ctor (ac))
         {
            Sequence <CmmExpr *> none;
            ObjLoc loc;
            loc.mem = var_mem (own_var (d));
            loc.mem.offset += k * es;
            int mark = cpp_full_begin ();
            CppNode * plan = cpp_plan_init (ac, nullptr, none);
            if (plan->kind == CN_CTOR && plan->symbol != "")
            {
               cpp_self_loc = & loc;
               cpp_call_node (plan, cpp_loc_off, ALL_REGS);
               cpp_self_loc = nullptr;
               cpp_full_end (mark, false);
               continue;
            }
            long tmp = cpp_alloc_temp (ac);
            plan->offset = tmp;
            cpp_exec (plan, ALL_REGS);
            cpp_full_end (mark, false);
            Memory src = cpp_frame (tmp);
            a_lea (rsi, src);
            lea_loc (rdi, loc);
            copy_object (rdi, rsi, cpp_class_exact (ac), r11);
         }
   }
}

/* argument funkce C-- pro parametr tridy C++ hodnotou (copy_cls): docasny objekt
   (vysledek volani) primo, jinak kopie kopirovacim konstruktorem do docasneho objektu
   (rusi volajici na konci vyrazu, volany parametr nerusi) - jako cpp_user_arg v c2c-cpp.cc */
/* A method of a class of the source that overrides a virtual method of its base of C++ is
   called through the virtual table by code that follows the ABI of C++ (the methods of the
   base, compiled in another unit: QCss::StyleSelector::basicSelectorMatches calls nodeNameEquals
   (node, name) of QStyleSheetStyleSelector with the union NodePtr in a register). Such a method
   takes its small objects of classes of C++ the same way, and the calls of it in the source give
   them so. Only when every object parameter by value is of one integer eightbyte; QFlags <E>
   stay as they are (cpp_flags_param). */
bool AsmModule::src_abi_value (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || ! is_cpp_class (cls) || cpp_nontrivial (cls)) return false;
   long bytes = cpp_class_bytes (cls);
   if (bytes <= 0 || bytes > 8) return false;
   int ek [2];
   return cpp_classify (cls, ek) == 1 && ek [0] != 1;
}

bool AsmModule::src_abi_method (CmmClass * cls, CmmSimpleDecl * f)
{
   if (cmm_lib_main == "" || cls == nullptr || f == nullptr || is_cpp_class (cls) || is_static_decl (f)) return false;
   if (is_ctor_decl (f) || is_dtor_decl (f)) return false;
   CmmClass * root = cpp_root_class_common (cls);
   if (root == nullptr || cpp_overridden (root, f) == nullptr) return false;
   bool any = false;
   CmmItemSect * ps = params_of (f);
   for (CmmItem * item = ps != nullptr ? ps->first : nullptr; item != nullptr; item = item->next)
      if (CmmSimpleDecl * p = item->toSimpleDecl ())
      {
         if (is_ref_decl (p) || p->item_type == nullptr || is_pointer_type (p->item_type) || is_array_type (p->item_type)) continue;
         CmmClass * pc = class_of_type (p->item_type);
         if (pc == nullptr || cpp_flags_param (p)) continue;
         if (! src_abi_value (pc)) return false;
         any = true;
      }
   return any;
}

void AsmModule::cpp_arg_addr_v (CmmExpr * arg, CmmClass * copy_cls, CmmClass * ref_cls, int r, int avail, long value_bytes)
{
   if (flags_value_args.contains (arg))
   {
      // QFlags <E> of Qt 4 for a function called through a pointer: the address of its value
      gen (arg, rax, avail);
      Memory sm = cpp_frame (cpp_alloc_bytes (8));
      a_store (sm, rax);
      a_lea (r, sm);
      return;
   }
   cpp_arg_addr (arg, copy_cls, ref_cls, r, avail);
   if (value_bytes > 0)
   {
      Memory m = mem_reg (r);
      m.size = value_bytes == 1 ? 1 : value_bytes == 2 ? 2 : value_bytes <= 4 ? 4 : 8;
      a_load (r, m);
   }
}

void AsmModule::cpp_arg_addr (CmmExpr * arg, CmmClass * copy_cls, CmmClass * ref_cls, int r, int avail)
{
   if (copy_cls == nullptr && ref_cls != nullptr)
   {
      // a function or a constructor of the compiled source with a parameter const T &, T a class
      // of the library: a value that is not an object of the class is converted by a constructor
      // of T (PenPrivate (Qt::black, ...) for const QBrush &, QLatin1String for const QString &)
      CppArg ca = cpp_arg (arg);
      bool other = ca.kind == A_INT || ca.kind == A_BOOL || ca.kind == A_REAL || ca.kind == A_STR;
      if (ca.kind == A_OBJ && ca.cls != nullptr && is_cpp_class (ca.cls) &&
          complete_class (ca.cls) != ref_cls && cpp_base_offset (complete_class (ca.cls), ref_cls) < 0)
         other = true;
      if (other)
      {
         CppType bp;
         bp.kind = T_CLASS; bp.cls = ref_cls; bp.ref = true; bp.is_const = true;
         CppNode * bn = cpp_plan_arg (bp, arg);
         cpp_exec (bn, avail);
         if (r != rax) a_mov_rr (r, rax);
         return;
      }
   }
   if (copy_cls != nullptr && cmm_lib_main != "" && cpp_nontrivial (copy_cls))
   {
      // an argument for a parameter of the class by value, as a function of C++ gets it: a copy
      // of a variable, a result of a call as it is, another value converted by a constructor
      // (repaintDecoration (desktop ()->rect (), false) with a parameter QRegion: the address of
      // the QRect was passed)
      CppType bp;
      bp.kind = T_CLASS; bp.cls = copy_cls;
      CppNode * bn = cpp_plan_arg (bp, arg);
      cpp_exec (bn, avail);
      if (r != rax) a_mov_rr (r, rax);
      return;
   }
   if (copy_cls == nullptr || cpp_is_cpp_expr (arg))
   {
      gen_addr (arg, r, avail);
      return;
   }
   CppNode * n = new CppNode;
   n->kind = CN_CTOR;
   n->symbol = cpp_nontrivial (copy_cls) ? cpp_copy_symbol (copy_cls, false) : "";
   n->cls = copy_cls;
   CppType p;
   p.kind = T_CLASS; p.cls = copy_cls; p.ref = true;
   n->args.add (cpp_plan_arg (p, arg));
   cpp_exec (n, avail);
   if (r != rax) a_mov_rr (r, rax);
}

/* new T (...) pro tridu C++: _Znwm (velikost) + konstruktor */
bool AsmModule::cpp_new (CmmNewExpr * n, int t, int avail)
{
   if (cpp_classes.size () == 0 || n->type1 == nullptr || n->type1->type_spec == nullptr) return false;
   if (n->type1->ptr != nullptr && n->type1->ptr->first != nullptr) return false;
   // new T [n] of a class without a constructor and a destructor (the other ones are the call of
   // cm_new_objects <T>): the memory of n elements, gen_new - the memory of one object was made
   if (n->type1->first != nullptr) return false;
   CmmName * name = n->type1->type_spec->toName ();
   CmmClass * cls = cpp_new_class (name);
   if (! is_cpp_class (cls)) return false;
   Sequence <CmmExpr *> args;
   cpp_args (n->init_list, args);
   CppNode * plan = cpp_plan_ctor (cls, args);
   // pamet: _Znwm (velikost) - adresa na zasobnik, konstruktor, adresa
   a_mov_ri (rdi, cpp_class_bytes (cls));
   bool pad = (depth % 2) != 0;
   if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
   a_call_extern ("_Znwm");
   if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
   a_push (rax); depth ++;
   // konstruktor: this ze zasobniku (prvni polozka), argumenty
   Sequence <int> kinds;
   Memory top = mem_reg (rsp);
   a_load (rax, top);
   a_push (rax); depth ++;
   kinds.add (0);
   for (int i = 0; i < plan->args.size (); i++)
      cpp_push_value (plan->args [i], avail, kinds);
   int nxmm = 0;
   int drop = cpp_load_args (kinds, nxmm);
   // (no symbol: a class without a constructor, or new T (other) of a class copied as bytes -
   // new Bookmark (* src) of QList <Bookmark>::node_copy was a call of an empty symbol)
   if (plan->symbol != "") cpp_call_symbol (plan->symbol);
   else if (plan->args.size () == 1) copy_object (rdi, rsi, cpp_class_exact (cls), r11);
   else if (plan->args.size () > 1) fail ("new: no constructor of " + cls->item_name + " for these arguments");
   a_call_args (0);
   a_op_ri (OP_ADD, rsp, 8 * drop);
   depth -= drop;
   a_pop (rax); depth --;
   if (t != rax) a_mov_rr (t, rax);
   return true;
}

/* delete p pro objekt tridy C++: mazaci destruktor D0 z vtable, jinak D1 + _ZdlPv */
bool AsmModule::cpp_delete (CmmDeleteExpr * d, int t, int avail)
{
   if (cpp_classes.size () == 0 || d->a_array) return false;
   CmmClass * cls = class_of_ptr (d->param->item_type);
   if (! is_cpp_class (cls)) return false;
   cls = complete_class (cls);
   gen (d->param, rax, avail | CALLER);
   int skip = new_label ();
   a_test_rr (rax, rax);
   a_jcc (C_E, skip);
   a_mov_rr (rdi, rax);
   string dtor = cpp_class_attr (cls, "dtor_vindex");
   long k = 0;
   bool ok = false;
   if (dtor != "") StrToLong (dtor, k, ok);
   bool pad = (depth % 2) != 0;
   if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
   if (ok)
   {
      Memory vm = mem_reg (rdi);
      a_load (r11, vm);
      Memory sm = mem_reg (r11);
      sm.offset = 8 * (k + 1);
      a_load (r11, sm);
      a_call_r (r11);
   }
   else
   {
      a_push (rdi); depth ++;
      a_push (rdi); depth ++;
      cpp_dtor_at (cls, rdi);
      a_pop (rdi); depth --;
      a_pop (rdi); depth --;
      a_call_extern ("_ZdlPv");
   }
   if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
   a_bind (skip);
   return true;
}

/* ======================================================================

   Trida C-- odvozena od tridy C++ (class B : public QPushButton) - jako c2c-cpp.cc:
   objekt baze C++ na zacatku, konstruktor baze C++, vlastni kopie vtable baze
   (prepsane metody, D1 / D0), destruktor C-- konci destruktorem baze (D1)

   ====================================================================== */

/* misto pro docasne objekty v argumentech konstruktoru baze C++ a polozek */
long AsmModule::cpp_ctor_init_bytes (CmmSimpleDecl * pdecl, CmmClass * cls)
{
   CmmClass * base = cpp_base_class_common (cls);
   // the base without an initializer (also the implicit constructor of the class): the
   // temporaries of the default values of the constructor of the base (QObject (QObject * = 0)
   // has none, QWSServer needs them - "temporary values exceed frame reservation")
   long base_default = 0;
   CmmConstructorDecl * c = pdecl != nullptr ? pdecl->toConstructorDecl () : nullptr;
   bool base_init = false;
   if (base != nullptr && c != nullptr && c->ctor_init != nullptr)
      for (CmmMemberInitializer * m = c->ctor_init->first; m != nullptr; m = m->next)
         if (m->simp_name != nullptr && m->simp_name->id == base->item_name) base_init = true;
   if (base != nullptr && cmm_lib_main != "" && ! base_init)
   {
      Sequence <CmmExpr *> none;
      base_default = cpp_plan_temp_bytes (cpp_plan_ctor (base, none));
   }
   if (c == nullptr || c->ctor_init == nullptr) return base_default;
   long total = base_default;
   for (CmmMemberInitializer * m = c->ctor_init->first; m != nullptr; m = m->next)
   {
      Sequence <CmmExpr *> args;
      if (m->params != nullptr)
         for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ())
               args.add (x);
      if (base != nullptr && m->simp_name != nullptr && m->simp_name->id == base->item_name)
         total = total + cpp_plan_temp_bytes (cpp_plan_ctor (base, args));
      else if (cmm_lib_main != "" && m->simp_name != nullptr && cls != nullptr && cls->members != nullptr)
      {
         // a member of a class of the source: format (QLatin1String ("%p%")) - the temporary
         // objects of the constructor of the member and of its arguments
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * field = item->toSimpleDecl ())
               if (is_field (field) && field->item_name == m->simp_name->id)
               {
                  CmmClass * fc = class_of_type (field->item_type);
                  if (fc != nullptr && is_cpp_class (fc) && ! is_ref_decl (field) && ! is_pointer_type (field->item_type))
                     total = total + cpp_plan_temp_bytes (cpp_plan_ctor (fc, args)) + cpp_class_bytes (fc) + 16;
               }
         for (int k = 0; k < args.size (); k ++) total = total + cpp_expr_bytes (args.get (k));
      }
   }
   return total;
}

/* data: kopie skupiny tabulek baze (vtable_bytes) a priznak inicializace */
static int cpp_vt_counter = 0;

/* polozka tridy C-- typu trida C++ (QString, QTextCharFormat): konstruktor C++ na adrese
   this + off (argumenty z inicializatoru konstruktoru, uz spocitane - count_expr) */
void AsmModule::cpp_field_ctor (CmmClass * cls, long off, Sequence <CmmExpr *> & args)
{
   cls = complete_class (cls);
   int mark = cpp_full_begin ();
   CppNode * n = cpp_plan_ctor (cls, args);
   if (n->kind == CN_CTOR && n->symbol != "")
   {
      CmmThisExpr * self = new CmmThisExpr;   // this (adresa objektu) + posun polozky
      self->kind = thisExpr;
      CmmPointerDeclarator * pt = new CmmPointerDeclarator;
      pt->type_from = cls;
      self->item_type = pt;
      CppNode * sn = new CppNode;
      sn->kind = CN_VALUE;
      sn->expr = self;
      sn->offset = off;
      n->self = sn;
      cpp_call_node (n, cpp_none_off, ALL_REGS);
   }
   else if (args.size () == 0)
   {
      load_this (rax);   // trivialni trida bez konstruktoru: nuly
      for (long k = 0; k < cpp_class_bytes (cls); k += 8)
      {
         Memory m = mem_reg (rax);
         m.offset = off + k;
         a_store_imm (m, 0);
      }
   }
   else if (cmm_lib_main != "" && ! cpp_nontrivial (cls))
   {
      // a member of a class without constructors and destructor made from a value (pos (point),
      // size (f ())): the value in a temporary, its bytes copied to the member
      long tmp = cpp_alloc_temp (cls);
      n->offset = tmp;
      cpp_exec (n, ALL_REGS);
      Memory src = cpp_frame (tmp);
      a_lea (rsi, src);
      load_this (rdi);
      if (off != 0) a_op_ri (OP_ADD, rdi, off);
      copy_object (rdi, rsi, cpp_class_exact (cls), r11);
   }
   else
      fail ("Unsupported initialization of C++ class field (asm): " + cls->item_name);
   cpp_full_end (mark, false);
}

void AsmModule::cpp_derived_ctor (CmmClass * cls, Sequence <CmmExpr *> & args)
{
   CmmClass * base = cpp_base_class_common (cls);
   for (int i = 0; i < args.size (); i++) count_expr (args.get (i));

   /* konstruktor baze C++: this, argumenty */
   int mark = cpp_full_begin ();
   CppNode * n = cpp_plan_ctor (base, args);
   CmmThisExpr * self = new CmmThisExpr;
   self->kind = thisExpr;
   CmmPointerDeclarator * pt = new CmmPointerDeclarator;
   pt->type_from = cls;
   self->item_type = pt;
   CppNode * sn = new CppNode;
   sn->kind = CN_VALUE;
   sn->expr = self;
   n->self = sn;
   cpp_call_node (n, cpp_none_off, ALL_REGS);
   cpp_full_end (mark, false);

   cpp_derived_vtable (cls);
}

/* the table of virtual methods of a class of the source with a base of C++: its own copy of the
   group of tables of that base, made by the first constructor, with the methods the class and
   the classes of the source between it and the base override; the object points to it. (A class
   of the second level - class TplPrinter : public ToLowered - calls it after the constructor of
   its base of the source.) */
void AsmModule::cpp_derived_vtable (CmmClass * cls)
{
   CmmClass * base = cpp_root_class_common (cls);
   // the classes of the source from the first level to the class itself (the last one wins)
   Sequence <CmmClass *> chain;
   for (CmmClass * c = complete_class (cls); c != nullptr && ! is_cpp_class (c) && chain.size () < 50; c = complete_class (base_class (c)))
      chain.add (c);
   /* vlastni kopie vtable (pri prvnim konstruktoru) */
   string vt = cpp_class_attr (base, "vtable");
   string bytes_text = cpp_class_attr (base, "vtable_bytes");
   // a base without virtual methods (QSharedData, QString, QList <T>): only its constructor
   if ((vt == "" || bytes_text == "") && cmm_lib_main != "" && ! has_vptr (cls)) return;
   if (vt == "" || bytes_text == "")
      fail ("C++ base class " + base->item_name + " of " + cls->item_name + " is not polymorphic (no vtable)");
   long bytes = 0;
   bool ok = false;
   StrToLong (bytes_text, bytes, ok);
   if (! cpp_vt_labels.contains (cls))
   {
      cpp_vt_counter ++;
      int vl = named_label (cls->item_name + "_cm_vtable", false);
      int dl = named_label (cls->item_name + "_cm_vtable_done", false);
      a_data_begin (vl, false);
      a_data_zero (bytes);
      a_data_begin (dl, false);
      a_data_q (0);
      cpp_vt_labels [cls] = vl;
      cpp_vt_done [cls] = dl;
   }
   int vl = cpp_vt_labels [cls];
   Memory done; done.base = NO_REG; done.label = cpp_vt_done [cls];
   Memory table; table.base = NO_REG; table.label = vl;
   int skip = new_label ();
   a_load (rax, done);
   a_test_rr (rax, rax);
   a_jcc (C_NE, skip);
   a_lea_extern (rsi, vt);
   a_lea (rdi, table);
   copy_object (rdi, rsi, bytes, r11);
   // prepsane virtualni metody (polozka i tabulky = vptr [i - 2])
   for (int ci = chain.size () - 1; ci >= 0; ci --)
   {
      CmmClass * mc = chain.get (ci);
      if (mc->members == nullptr) continue;
      for (CmmItem * item = mc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
         {
            if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
            CmmSimpleDecl * f = cpp_overridden (base, m);
            if (f == nullptr) continue;
            // vysledek objektem netrivialni tridy (QVariant inputMethodQuery): metoda C-- ma skryty
            // ukazatel na vysledek jako prvni argument pred this - stejne jako sret ABI Itanium
            Memory ml; ml.base = NO_REG; ml.label = method_label (mc, m);
            a_lea (rax, ml);
            Memory slot = table;
            slot.offset = 8 * (cpp_vindex (f) + 2);
            a_store (slot, rax);
         }
   }
   // sekundarni baze (QPaintDevice): polozky od adresniho bodu jeji tabulky, mezifunkce s posunem this
   Sequence <CmmClass *> sc;
   Sequence <int> so;
   Sequence <int> sp;
   cpp_secondary_vptrs (base, sc, so, sp);
   for (int k = 0; k < sc.size (); k++)
    for (int ci = chain.size () - 1; ci >= 0; ci --)
      for (CmmItem * item = chain.get (ci)->members != nullptr ? chain.get (ci)->members->first : nullptr; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
         {
            if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
            CmmSimpleDecl * f = cpp_overridden (sc [k], m);
            if (f == nullptr) continue;
            Memory ml; ml.base = NO_REG;
            ml.label = cpp_thunk_label (chain.get (ci)->item_name + "_cm_b" + IntToStr (so [k]) + "_" + m->item_name);
            a_lea (rax, ml);
            Memory slot = table;
            slot.offset = sp [k] + 8 * cpp_vindex (f);
            a_store (slot, rax);
         }
   string dtor = cpp_class_attr (base, "dtor_vindex");
   long d = 0;
   bool dok = false;
   if (dtor != "") StrToLong (dtor, d, dok);
   if (dok)
   {
      Memory l1; l1.base = NO_REG; l1.label = cpp_thunk_label (cls->item_name + "_cm_d1");
      a_lea (rax, l1);
      Memory s1 = table; s1.offset = 8 * (d + 2);
      a_store (s1, rax);
      Memory l0; l0.base = NO_REG; l0.label = cpp_thunk_label (cls->item_name + "_cm_d0");
      a_lea (rax, l0);
      Memory s0 = table; s0.offset = 8 * (d + 3);
      a_store (s0, rax);
   }
   a_store_imm (done, 1);
   a_bind (skip);
   /* vptr = & tabulka [2] */
   load_this (rax);
   Memory first = table;
   first.offset = 16;
   a_lea (r11, first);
   Memory vp = mem_reg (rax);
   a_store (vp, r11);
   for (int k = 0; k < sc.size (); k++)   // vptr sekundarnich bazi (konstruktor baze C++ je nastavil na puvodni skupinu)
   {
      Memory point = table;
      point.offset = sp [k];
      a_lea (r11, point);
      Memory sv = mem_reg (rax);
      sv.offset = so [k];
      a_store (sv, r11);
   }
}

/* konec destruktoru: destruktor baze C++ (D1, nevirtualne) */
void AsmModule::cpp_derived_dtor (CmmClass * cls)
{
   CmmClass * base = cpp_base_class_common (cls);
   load_this (rdi);
   cpp_dtor_at (base, rdi);
}

/* D1 a D0 pro vtable: D1 = destruktor C--, D0 = destruktor C-- + operator delete */
void AsmModule::cpp_derived_thunks (CmmClass * cls)
{
   CmmClass * base = cpp_root_class_common (cls);
   bool save = func_local;
   func_local = true;
   /* prepsane metody sekundarni baze (QPaintDevice::metric): Qt je vola s this na podobjektu
      baze - posun this zpet na zacatek objektu a skok do metody */
   Sequence <CmmClass *> sc;
   Sequence <int> so;
   Sequence <int> sp;
   cpp_secondary_vptrs (base, sc, so, sp);
   for (int k = 0; k < sc.size (); k++)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
         {
            if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
            if (cpp_overridden (sc [k], m) == nullptr) continue;
            bool sret = cpp_result_hidden (m);   // this az v rsi
            int l = cpp_thunk_label (cls->item_name + "_cm_b" + IntToStr (so [k]) + "_" + m->item_name);
            a_func_begin (l, label_text [l]);
            a_op_ri (OP_SUB, sret && ! a_sret_in_x8 () ? rsi : rdi, so [k]);   // (ARM64: this stays in x0)
            a_jmp (method_label (cls, m));
         }
   if (cpp_class_attr (base, "dtor_vindex") == "") { func_local = save; return; }
   int d1 = cpp_thunk_label (cls->item_name + "_cm_d1");
   a_func_begin (d1, label_text [d1]);
   a_jmp (dtor_label (cls));                 // this v rdi
   int d0 = cpp_thunk_label (cls->item_name + "_cm_d0");
   a_func_begin (d0, label_text [d0]);
   a_push (rdi);                             // zarovnani a this
   a_call_label (dtor_label (cls));
   a_pop (rdi);
   a_op_ri (OP_SUB, rsp, 8);
   a_call_extern ("_ZdlPv");
   a_op_ri (OP_ADD, rsp, 8);
   a_ret ();
   func_local = save;
}

/* return vyraz - objekt tridy C++: trivialni (QSize) v rax (ABI), netrivialni (QString)
   do mista volajiciho (ret_var): konstrukce do docasneho mista a presun bajtu */
bool AsmModule::cpp_return (CmmExpr * e, CmmItemSect * cleanup)
{
   if (cpp_classes.size () == 0 || cur_ref) return false;
   CmmClass * rc = class_of_type (cur_result);
   if (rc == nullptr || ! is_cpp_class (rc)) return false;
   rc = complete_class (rc);
   // return s; with the local object that is made in the place of the result (nrvo_decl):
   // nothing to copy, the other variables are destroyed
   CmmSimpleDecl * named = moved_result_decl (e);
   if (nrvo_decl != nullptr)
   {
      if (named != nrvo_decl || ! nrvo_made || ret_var == nullptr)
         fail ("Internal error: a return that does not give the variable " + nrvo_decl->item_name + " made in the place of the result (asm)");
      run_cleanup (cleanup);   // CmmReturnCleanStat (lower-lifetime.cc), without the variable
      Memory nm = var_mem (ret_var);
      a_load (rax, nm);
      a_jmp (ret_label);
      return true;
   }
   count_expr (e);
   int mark = cpp_full_begin ();
   long tmp = cpp_alloc_temp (rc);
   Sequence <CmmExpr *> none;
   CppNode * plan = cpp_plan_init (rc, e, none);
   plan->offset = tmp;
   // an object returned in the place of the caller is made there: by its constructor (return r;
   // return T (x);) or by the function that returns it (return f (x);). Made in the frame and
   // moved as bytes, an object that points into itself is broken - a std::string of libstdc++
   // with its text in its local buffer.
   bool in_place = (cpp_nontrivial (rc) || cpp_class_bytes (rc) > 16) && ret_var != nullptr && cmm_lib_main != "" &&
                   ((plan->kind == CN_CTOR && plan->symbol != "" && plan->self == nullptr) ||
                    (plan->kind == CN_CALL && plan->res == CR_SRET));   // (also a virtual call: return t->type_name ();)
   bool real0 = false, real1 = false;   // result in xmm0 / xmm1 (set after the cleanup)
   int rparts = 0;
   if (in_place)
   {
      long keep = cpp_alloc_bytes (8);
      Memory rm = var_mem (ret_var);
      a_load (rax, rm);
      Memory km = cpp_frame (keep);
      a_store (km, rax);
      if (plan->kind == CN_CTOR)
      {
         long save_ptr = cpp_self_ptr;
         cpp_self_ptr = keep;
         cpp_call_node (plan, cpp_ptr_off, ALL_REGS);
         cpp_self_ptr = save_ptr;
      }
      else
      {
         cpp_sret_ptr = keep;
         cpp_call_node (plan, cpp_none_off, ALL_REGS);
         cpp_sret_ptr = 0;
      }
      cpp_full_end (mark, false);
      Memory km2 = cpp_frame (keep);
      a_load (rax, km2);
   }
   else
   {
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);
   }
   Memory src = cpp_frame (tmp);
   if (in_place)
   {
   }
   else if (cpp_nontrivial (rc) || cpp_class_bytes (rc) > 16)
   {
      if (ret_var == nullptr) fail ("Internal error: missing result place (asm)");
      a_lea (rsi, src);
      Memory rm = var_mem (ret_var);
      a_load (rdi, rm);
      copy_object (rdi, rsi, cpp_class_exact (rc), r11);
      a_mov_rr (rax, rdi);
   }
   else
   {
      int ek [2];
      rparts = cpp_classify (rc, ek);
      real0 = ek [0] == 1;
      real1 = rparts > 1 && ek [1] == 1;
      a_load (rax, src);
      if (rparts > 1)
      {
         Memory src2 = cpp_frame (tmp + 8);
         a_load (rdx, src2);
      }
   }
   // (return s; of a local object that is not made in the place of the result - another return
   //  gives another value: it was copied, and it is destroyed here - the lifetime left it out)
   if (named != nullptr)
   {
      a_mov_rr (r13, rax);
      if (rparts > 1) a_mov_rr (r14, rdx);
      destroy_local (named);
      a_mov_rr (rax, r13);
      if (rparts > 1) a_mov_rr (rdx, r14);
   }
   if (cleanup != nullptr && cleanup->first != nullptr)
   {
      a_mov_rr (r13, rax);
      if (rparts > 1) a_mov_rr (r14, rdx);
      run_cleanup (cleanup);   // CmmReturnCleanStat (lower-lifetime.cc)
      a_mov_rr (rax, r13);
      if (rparts > 1) a_mov_rr (rdx, r14);
   }
   // eightbytes of the object: integer ones in rax, rdx; float / double ones in xmm0, xmm1
   if (rparts > 1)
   {
      if (real0 && real1) { a_movq_xr (0, rax); a_movq_xr (1, rdx); }
      else if (real0) { a_movq_xr (0, rax); a_mov_rr (rax, rdx); }
      else if (real1) a_movq_xr (0, rdx);
   }
   else if (real0) a_movq_xr (0, rax);
   a_jmp (ret_label);
   return true;
}

/* ---- objects of library classes as numbers, pointers and conditions ---- */

/* obj.f () with the chosen method f (without arguments) */
CmmExpr * AsmModule::cpp_method_call (CmmExpr * obj, CmmSimpleDecl * f)
{
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = f->item_name;
   fn->item_decl = f;
   CmmFieldExpr * acc = new CmmFieldExpr;
   acc->kind = fieldExpr;
   acc->left = obj;
   acc->field_name = fn;
   acc->item_decl = f;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = acc;
   call->param_list = new CmmItemSect;
   call->cpp_func = f;
   call->cpp_state = 2;
   call->item_type = decl_result_type (f);
   call->src_file = obj->src_file;
   call->src_line = obj->src_line;
   call->src_col = obj->src_col;
   acc->src_file = obj->src_file;
   acc->src_line = obj->src_line;
   acc->src_col = obj->src_col;
   count_expr (call);
   return call;
}

static CmmClass * cpp_value_object_class (CmmExpr * e)
{
   if (cmm_lib_main == "" || e == nullptr || cpp_classes.size () == 0) return nullptr;
   CmmType * t = e->item_type;
   if (t == nullptr || is_pointer_type (t)) return nullptr;
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr || ! is_cpp_class (cls)) return nullptr;
   CppArg a = cpp_arg (e);
   if (a.kind != A_OBJ || a.cls == nullptr || ! is_cpp_class (a.cls)) return nullptr;
   return complete_class (a.cls);
}

/* a condition that is an object of a C++ class (obj ? a : b, obj && x, ! obj): its value is a
   call of a conversion operator - the registers of a call are used (a value kept in rax while
   the condition was evaluated was lost: n + (obj ? 10 : 0)) */
void AsmModule::count_truth (CmmExpr * c)
{
   if (c == nullptr || cmm_lib_main == "") return;
   CmmExpr * inner = c;
   while (inner != nullptr && inner->kind == subexprExpr) inner = inner->toSubexprExpr ()->param;
   if (inner == nullptr || cpp_value_object_class (inner) == nullptr) return;
   c->used_regs |= CALLER;
   if (c->reg_count < 1) c->reg_count = 1;
}

/* delete e with an object e of a C++ class: the call of its conversion operator to a pointer;
   nullptr = e is not an object */
CmmExpr * AsmModule::cpp_delete_object (CmmExpr * e)
{
   return cpp_pointer_object (e, "delete");
}

/* obj [i] with an object of a C++ class without operator [] (QBasicAtomicPointer <int> types;
   types [n]): the index belongs to the pointer that the conversion operator of the object gives.
   (The address of the object was indexed, without any error.) */
CmmExpr * AsmModule::index_base (CmmIndexExpr * ix)
{
   CmmExpr * left = ix->left;
   if (cmm_lib_main == "" || left == nullptr) return left;
   if (cpp_index_bases.contains (ix)) return cpp_index_bases.get (ix);
   if (cpp_classes.size () > 0 && cpp_is_cpp_expr (ix)) return left;   // operator [] of the class (QList <T>)
   CmmExpr * base = left;
   CmmExpr * inner = left;
   while (inner != nullptr && inner->kind == subexprExpr) inner = inner->toSubexprExpr ()->param;
   // (the call is not in the condition of the if: the self compilation does not make the
   // temporary string of the argument there)
   CmmExpr * conv = nullptr;
   if (inner != nullptr && inner->item_type != nullptr && ! is_array_type (inner->item_type))
      conv = cpp_pointer_object (inner, "index");
   if (conv != nullptr)
   {
      base = conv;
      if (CmmPointerDeclarator * pd = conv->item_type != nullptr ? conv->item_type->toPointerDeclarator () : nullptr)
         ix->item_type = pd->type_from;
   }
   cpp_index_bases.store (ix, base);
   return base;
}

CmmExpr * AsmModule::cpp_pointer_object (CmmExpr * e, string what)
{
   CmmExpr * inner = e;
   while (inner != nullptr && inner->kind == subexprExpr) inner = inner->toSubexprExpr ()->param;
   if (inner == nullptr || inner->item_type == nullptr || is_pointer_type (inner->item_type)) return nullptr;
   CmmClass * cls = cpp_value_object_class (inner);
   if (cls == nullptr) return nullptr;
   CmmSimpleDecl * found = nullptr;
   for (CmmClass * c = complete_class (cls); c != nullptr && c->members != nullptr && found == nullptr; c = complete_class (base_class (c)))
      for (CmmItem * item = c->members->first; item != nullptr && found == nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->is_function && m->item_name.substr (0, 14) == "operator_conv_" && decl_result_type (m) != nullptr &&
                is_pointer_type (decl_result_type (m)))
               found = m;
   if (found == nullptr)
      fail (what + " of an object of the class " + cls->item_name + ": the class has no conversion operator to a pointer (asm), line " +
            IntToStr (e->src_line));
   return cpp_method_call (inner, found);
}

CmmExpr * AsmModule::cpp_object_value (CmmExpr * e, CmmType * target)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmClass * cls = cpp_value_object_class (e);
   if (cls == nullptr) return nullptr;
   if (target != nullptr && (is_value_type (target) || class_of_type (target) != nullptr && ! is_pointer_type (target)))
      return nullptr;   // an object for an object
   if (cpp_object_calls.contains (e)) return cpp_object_calls.get (e);
   CmmSimpleDecl * f = nullptr;
   if (target != nullptr)
   {
      CppType p;
      cpp_from_type (target, p);
      f = cpp_conv_operator (cls, p);
   }
   if (f == nullptr) f = cpp_truth_operator (cls);
   if (f == nullptr)
      fail ("Object of the class " + cls->item_name + " used as a value: the class has no conversion operator (asm), line " +
            IntToStr (e->src_line));
   CmmExpr * call = cpp_method_call (e, f);
   cpp_object_calls.store (e, call);
   return call;
}

CmmExpr * AsmModule::cpp_object_not (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmClass * cls = cpp_value_object_class (e);
   if (cls == nullptr) return nullptr;
   if (cpp_object_nots.contains (e)) return cpp_object_nots.get (e);
   Sequence <CmmSimpleDecl *> cands;
   cpp_op_candidates (cls, "!", cands);
   CmmExpr * call = nullptr;
   for (int i = 0; i < cands.size () && call == nullptr; i ++)
   {
      Sequence <CmmSimpleDecl *> params;
      cpp_params (cands.get (i), params);
      if (params.size () == 0) call = cpp_method_call (e, cands.get (i));
   }
   cpp_object_nots.store (e, call);
   return call;
}

/* ---- constructors and destructors of library classes defined in the main file (--lib-headers) ---- */

/* arguments of the initializer "name (args)" of a constructor */
/* the name of the template of an instance (QList of QList <QString>), "" = not an instance */
string AsmModule::lib_tpl_name (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || ! cmm_lib_inst_name.contains (cls)) return "";
   CmmTemplateName * tn = cmm_lib_inst_name.get (cls);
   return tn != nullptr && tn->left != nullptr ? get_simple_name (tn->left) : string ("");
}

/* tpl_name: a base that is an instance of a template is named with arguments in the list
   (QStringList (const QList <QString> & l) : QList <QString> (l) { }) */
void AsmModule::lib_init_args (CmmCtorInitializer * init, string name, Sequence <CmmExpr *> & args, bool & found, string tpl_name)
{
   found = false;
   if (init == nullptr) return;
   for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
      if (m->simp_name != nullptr && (m->simp_name->id == name || (tpl_name != "" && m->targs != nullptr && m->simp_name->id == tpl_name)))
      {
         found = true;
         if (m->params != nullptr)
            for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ())
                  args.add (x);
      }
}

/* the values of a member in a constructor of a class of a header: from the list of the
   constructor, or the value written in the class (T * p = nullptr; int n = -1; string s = "x";
   read by comp.cc lib_member_value) */
void AsmModule::lib_field_args (CmmCtorInitializer * init, CmmSimpleDecl * field, Sequence <CmmExpr *> & args, bool & found)
{
   lib_init_args (init, field->item_name, args, found);
   if (found || field->init == nullptr) return;
   if (field->construction_list.size () > 0)
   {
      for (int i = 0; i < field->construction_list.size (); i ++) args.add (field->construction_list.get (i));
      found = true;
   }
   else if (CmmExpr * value = simple_init (field))
   {
      args.add (value);
      found = true;
   }
}

/* pointers to the virtual tables of a library class: the group of tables is made by the C++
   compiler (_ZTV...), the primary table at this, the tables of the other bases at their offsets */
void AsmModule::lib_store_vptrs (CmmClass * cls)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || ! l->polymorphic) return;
   string vt = cpp_lib_vtable_symbol (cls);
   if (vt == "" || cpp_lib_vtable_bytes (cls) < 0)
      fail ("Virtual table of the library class " + cls->item_name + " is not known (asm)");
   load_this (rax);
   lib_store_vptrs_at (cls, rax);
}

/* the same, the address of the object is in the register r (not rcx) */
void AsmModule::lib_store_vptrs_at (CmmClass * cls, int r)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || ! l->polymorphic) return;
   lib_lea_vtable (rcx, cls);
   a_op_ri (OP_ADD, rcx, 16);
   Memory m = mem_reg (r);
   a_store (m, rcx);
   Sequence <CmmClass *> sc;
   Sequence <int> so;
   Sequence <int> sp;
   cpp_lib_secondary_vptrs (cls, sc, so, sp);
   for (int k = 0; k < sc.size (); k ++)
   {
      lib_lea_vtable (rcx, cls);
      a_op_ri (OP_ADD, rcx, sp [k]);
      Memory sm = mem_reg (r);
      sm.offset = so [k];
      a_store (sm, rcx);
   }
}

/* a member of a base that is not at the start of the object (the second base): its offset in
   an object of the class obj; the offset of a member is the one in its own class */
long AsmModule::lib_member_shift (CmmClass * obj, CmmSimpleDecl * field)
{
   if (cmm_lib_main == "" || obj == nullptr || field == nullptr) return 0;
   obj = complete_class (obj);
   // a member of an anonymous union or struct: the offset of the union in its class
   // (complete_class finds a class by its name - not one without a name)
   long anon = 0;
   CmmClass * mc = member_class (field);
   if (mc != nullptr && mc->item_name == "")
   {
      // (not found: the class of struct { ... } name; - the member name has the offset)
      if (obj != nullptr && ! cmm_lib_named_member.contains (mc) && cpp_lib_anon_offset (obj, mc, anon)) return anon;
      return 0;
   }
   mc = complete_class (mc);
   if (obj == nullptr || mc == nullptr) return 0;
   if (obj == mc) return anon;
   if (! is_cpp_class (obj) || ! is_cpp_class (mc)) return anon;
   long shift = cpp_base_offset (obj, mc);
   return anon + (shift > 0 ? shift : 0);
}

/* symbol with another kind of a constructor or destructor: _ZN1TC1Ei => _ZN1TC2Ei */
string lib_special_variant (string sym, string from, string to)
{
   size_t pos = sym.find (from + "E");
   if (pos == string::npos) return "";
   return sym.substr (0, pos) + to + sym.substr (pos + from.length ());
}

/* a struct of a header that is only numbers and pointers (no bases, constructors, methods with
   a table, arrays or objects): its members in their order */
bool AsmModule::lib_plain_struct (CmmClass * sc, Sequence <CmmSimpleDecl *> & parts)
{
   sc = complete_class (sc);
   if (sc == nullptr || sc->members == nullptr || ! is_cpp_class (sc)) return false;
   LibLayout * l = cpp_lib_layout (sc);
   if (l == nullptr || l->state != LL_OK || l->polymorphic || l->is_union || l->bases.size () > 0) return false;
   Sequence <CmmSimpleDecl *> ctors;
   cpp_candidates (sc, "", true, ctors);
   if (ctors.size () > 0) return false;
   for (CmmItem * item = sc->members->first; item != nullptr; item = item->next)
   {
      if (item->toClass () != nullptr) return false;
      CmmSimpleDecl * f = item->toSimpleDecl ();
      if (f == nullptr || ! is_field (f)) continue;
      if (is_ref_decl (f) || is_aggregate (f->item_type) || class_of_type (f->item_type) != nullptr || is_real_type (f->item_type)) return false;
      parts.add (f);
   }
   return parts.size () > 0;
}

/* size of an array of numbers or pointers (one dimension, a constant number of items); 0 = another type */
long AsmModule::lib_scalar_array (CmmType * type)
{
   CmmArrayDeclarator * arr = type != nullptr ? type->toArrayDeclarator () : nullptr;
   if (arr == nullptr || arr->type_from == nullptr || arr->lim == nullptr) return 0;
   CmmType * et = arr->type_from;
   if (et->toArrayDeclarator () != nullptr || class_of_type (et) != nullptr || is_real_type (et)) return 0;
   long es = is_pointer_type (et) ? 8 : c_type_size (et);
   long long n = 0;
   if (es <= 0 || es > 8 || ! const_value (arr->lim, n) || n <= 0) return 0;
   return n * es;
}

void AsmModule::code_lib_ctor (CmmClass * cls, CmmSimpleDecl * defn, string sym, bool weak)
{
   LibLayout * layout = cpp_lib_layout (cls);
   CmmCtorInitializer * init = nullptr;
   if (CmmConstructorDecl * c = defn->toConstructorDecl ()) init = c->ctor_init;
   string sym2 = lib_special_variant (sym, "C1", "C2");
   if (sym2 == "") fail ("Constructor of " + cls->item_name + ": unexpected symbol " + sym);

   bool delegating = false;
   // every initializer of the list must name a base or a member of the class itself: one that
   // is not found would be left out without a word (a member of an anonymous union: d of QHash
   // <K, V>; a base named as an instance of a template: QList <QString> (other))
   for (CmmMemberInitializer * mi = init != nullptr ? init->first : nullptr; mi != nullptr; mi = mi->next)
   {
      bool known = false;
      string iname = mi->simp_name != nullptr ? mi->simp_name->id : string ("");
      // a delegating constructor, T (...) : T (other arguments) { }: the only initializer
      if (iname == cls->item_name && iname != "" && mi == init->first && mi->next == nullptr) { known = true; delegating = true; }
      for (int i = 0; i < layout->bases.size () && iname != ""; i ++)
         if (layout->bases.get (i)->item_name == iname || (mi->targs != nullptr && lib_tpl_name (layout->bases.get (i)) == iname)) known = true;
      for (CmmItem * item = cls->members->first; item != nullptr && iname != "" && ! known; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field) && field->item_name == iname) known = true;
      // a scalar member of an anonymous union with one value (d of QList <T>): made after the members
      if (! known && iname != "")
         if (CmmSimpleDecl * af = lib_anon_field (cls, iname))
         {
            int count = 0;
            if (mi->params != nullptr)
               for (CmmItem * a = mi->params->first; a != nullptr; a = a->next) count ++;
            if (count == 1 && class_of_type (af->item_type) == nullptr && ! is_aggregate (af->item_type) && ! is_ref_decl (af)) known = true;
            // a struct of numbers with its values (bits {0, 0, quint32 (horizontal), ...} of QSizePolicy)
            Sequence <CmmSimpleDecl *> parts;
            if (count >= 1 && ! is_ref_decl (af) && lib_plain_struct (class_of_type (af->item_type), parts) && count <= parts.size ()) known = true;
         }
      if (! known) fail ("Constructor of " + cls->item_name + ": initializer of " + (iname != "" ? iname : string ("a base or member with a compound name")) + " is not supported");
   }

   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = cls;
   cpp_current_const = false;
   cpp_abi_params = true;
   frame_size = frame_of (defn, defn->body, true, params, cls, init);
   // place for the temporaries of the constructors of bases and members
   long extra = 64;
   for (int i = 0; i < layout->bases.size (); i ++)
   {
      Sequence <CmmExpr *> args;
      bool found = false;
      lib_init_args (init, layout->bases.get (i)->item_name, args, found, lib_tpl_name (layout->bases.get (i)));
      if (found) extra = extra + cpp_plan_temp_bytes (cpp_plan_ctor (layout->bases.get (i), args));
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
         {
            Sequence <CmmExpr *> args;
            bool found = false;
            lib_field_args (init, field, args, found);
            CmmClass * fc = class_of_type (field->item_type);
            if (found && fc != nullptr && is_cpp_class (fc) && copy_init_field (field, init) == nullptr)
               extra = extra + cpp_plan_temp_bytes (cpp_plan_ctor (fc, args));
         }
   if (delegating)
   {
      Sequence <CmmExpr *> args;
      bool found = false;
      lib_init_args (init, cls->item_name, args, found);
      extra = extra + cpp_plan_temp_bytes (cpp_plan_ctor (cls, args));
   }
   cpp_temp_base -= extra;
   cpp_temp_size += extra;
   frame_size = (frame_size + extra + 15) / 16 * 16;

   cur_result = nullptr;
   cur_ref = false;
   flags_result = false;
   func_local = false;
   func_weak = weak;
   int l1 = lib_symbol_labels.contains (sym) ? lib_symbol_labels.get (sym) : named_label (sym, true);
   int l2 = lib_symbol_labels.contains (sym2) ? lib_symbol_labels.get (sym2) : named_label (sym2, true);
   lib_symbol_labels.store (sym, l1);
   lib_symbol_labels.store (sym2, l2);
   a_func_begin (l1, label_text [l1]);   // the complete object constructor: the same code
   a_jmp (l2);
   func_prologue (l2, label_text [l2]);
   store_params (params, true);
   ret_label = new_label ();

   if (delegating)
   {
      // QColor (const char * aname) : QColor (QLatin1String (aname)) { }: the other constructor
      // makes the whole object (bases, tables, members)
      Sequence <CmmExpr *> args;
      bool found = false;
      lib_init_args (init, cls->item_name, args, found);
      for (int k = 0; k < args.size (); k ++) count_expr (args.get (k));
      int mark = cpp_full_begin ();
      CppNode * n = cpp_plan_ctor (cls, args);
      if (n->symbol == "" || n->symbol == sym || n->symbol == sym2) fail ("Constructor of " + cls->item_name + ": the constructor it delegates to is not known");
      string dsym = lib_special_variant (n->symbol, "C1", "C2");
      if (dsym != "") n->symbol = dsym;
      CmmThisExpr * self = new CmmThisExpr;
      self->kind = thisExpr;
      CmmPointerDeclarator * pt = new CmmPointerDeclarator;
      pt->type_from = cls;
      self->item_type = pt;
      CppNode * sn = new CppNode;
      sn->kind = CN_VALUE;
      sn->expr = self;
      sn->offset = 0;
      n->self = sn;
      cpp_call_node (n, cpp_none_off, ALL_REGS);
      cpp_full_end (mark, false);
      if (defn->body != nullptr) code_stat (defn->body);
      a_bind (ret_label);
      func_epilogue ();
      this_var = nullptr;
      return;
   }

   /* bases, in the order of the class */
   for (int i = 0; i < layout->bases.size (); i ++)
   {
      CmmClass * base = complete_class (layout->bases.get (i));
      Sequence <CmmExpr *> args;
      bool found = false;
      lib_init_args (init, base->item_name, args, found, lib_tpl_name (base));
      if (! found && ! cpp_needs_default_ctor (base)) continue;
      for (int k = 0; k < args.size (); k ++) count_expr (args.get (k));
      int mark = cpp_full_begin ();
      CppNode * n = cpp_plan_ctor (base, args);
      if (n->symbol != "")
      {
         string bsym = lib_special_variant (n->symbol, "C1", "C2");   // the base object constructor
         if (bsym != "") n->symbol = bsym;
         CmmThisExpr * self = new CmmThisExpr;
         self->kind = thisExpr;
         CmmPointerDeclarator * pt = new CmmPointerDeclarator;
         pt->type_from = cls;
         self->item_type = pt;
         CppNode * sn = new CppNode;
         sn->kind = CN_VALUE;
         sn->expr = self;
         sn->offset = layout->base_offsets.get (i);
         n->self = sn;
         cpp_call_node (n, cpp_none_off, ALL_REGS);
      }
      cpp_full_end (mark, false);
   }

   lib_store_vptrs (cls);

   /* members, in the order of the class */
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            Sequence <CmmExpr *> args;
            bool found = false;
            lib_field_args (init, field, args, found);
            CmmExpr * lim = nullptr;
            CmmClass * fc = class_of_type (field->item_type);
            bool object = fc != nullptr && ! is_ref_decl (field);
            if (! found && ! (object && cpp_needs_default_ctor (fc)))
            {
               long long acount = 0;
               if (! found && cpp_array_class (field->item_type, acount) != nullptr)
               {
                  ObjLoc aloc;
                  aloc.in_this = true;
                  aloc.off = field_offset (field);
                  construct_object (aloc, field->item_type, args);   // array of objects
               }
               continue;   // not initialized (as in C++)
            }
            ObjLoc loc;
            loc.in_this = true;
            loc.off = field_offset (field);
            if (is_ref_decl (field))
            {
               if (args.size () != 1) fail ("Constructor of " + cls->item_name + ": reference " + field->item_name + " needs one value");
               count_expr (args.get (0));
               gen_addr (args.get (0), rax, ALL_REGS);
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               a_store (m, rax);
            }
            // (a member of a class of C++ - def (d) with a QFontDef in the constructor of
            // QFontCache::Key: its copy constructor, also the implicit one, construct_object below;
            // the bytes were copied and the counts of uses of its QStrings were wrong)
            else if (object && ! is_cpp_class (complete_class (fc)) && copy_init_field (field, init) != nullptr)
            {
               CmmExpr * src = copy_init_field (field, init);
               count_expr (src);
               gen (src, rax, ALL_REGS);   // address of the source
               a_mov_rr (r12, rax);
               load_this (rbx);
               Memory m = mem_reg (rbx); m.offset = loc.off;
               a_lea (rbx, m);
               copy_value (rbx, r12, field->item_type, rax);
            }
            else if (object)
               construct_object (loc, field->item_type, args);
            else if (args.size () == 1)
            {
               CmmExpr * e = args.get (0);
               if (is_aggregate (field->item_type)) fail ("Unsupported field initialization: " + field->item_name);
               count_expr (e);
               gen (e, rax, ALL_REGS);
               convert (rax, e->item_type, field->item_type);
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               long bo = 0, bs = 0, bsh = 0, bw = 0;
               if (c_bit_field (field, bo, bs, bsh, bw)) store_bits (m, rax, field);
               else store (m, rax, field->item_type);
            }
            else if (args.size () == 0 && ! is_aggregate (field->item_type))
            {
               // x () - value initialization of a scalar
               a_mov_ri (rax, 0);
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               long bo = 0, bs = 0, bsh = 0, bw = 0;
               if (c_bit_field (field, bo, bs, bsh, bw)) store_bits (m, rax, field);
               else store (m, rax, field->item_type);
            }
            else if (field->item_type != nullptr && field->item_type->toArrayDeclarator () != nullptr && (args.size () > 0 || found) &&
                     lib_scalar_array (field->item_type) > 0)
            {
               // array {a1, a2, ...} - an array of numbers or pointers with its items (ushort array [5]
               // of QColor::CT); the items without a value are zero
               CmmType * et = field->item_type->toArrayDeclarator ()->type_from;
               long es = is_pointer_type (et) ? 8 : c_type_size (et);
               long total = lib_scalar_array (field->item_type);
               if ((long) args.size () * es > total) fail ("Constructor of " + cls->item_name + ": too many values of " + field->item_name);
               if (args.size () == 0)
               {
                  // buf () - the whole array is zero (char buf [max] of TextBlock)
                  a_mov_ri (rax, 0);
                  load_this (rcx);
                  for (long off = 0; off < total; )
                  {
                     int n = total - off >= 8 ? 8 : total - off >= 4 ? 4 : total - off >= 2 ? 2 : 1;
                     Memory zm = mem_reg (rcx); zm.offset = loc.off + off; zm.size = n;
                     a_store (zm, rax);
                     off += n;
                  }
               }
               else
               for (long k = 0; k * es < total; k ++)
               {
                  if (k < args.size ())
                  {
                     count_expr (args.get (k));
                     gen (args.get (k), rax, ALL_REGS);
                     convert (rax, args.get (k)->item_type, et);
                  }
                  else a_mov_ri (rax, 0);
                  load_this (rcx);
                  Memory m = mem_reg (rcx); m.offset = loc.off + k * es;
                  store (m, rax, et);
               }
            }
            else
               fail ("Constructor of " + cls->item_name + ": unsupported initialization of " + field->item_name);
         }

   /* scalar members of anonymous unions (checked above) */
   for (CmmMemberInitializer * mi = init != nullptr ? init->first : nullptr; mi != nullptr; mi = mi->next)
   {
      CmmSimpleDecl * af = mi->simp_name != nullptr ? lib_anon_field (cls, mi->simp_name->id) : nullptr;
      if (af == nullptr || mi->params == nullptr || mi->params->first == nullptr) continue;
      bool direct = false;
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field) && field->item_name == af->item_name) direct = true;
      if (direct) continue;
      Sequence <CmmSimpleDecl *> parts;
      if (lib_plain_struct (class_of_type (af->item_type), parts))
      {
         // the bytes of the struct are zero first (members without a value; a bit field is
         // written into its unit), then the members in their order
         long base = field_offset (af) + lib_member_shift (cls, af);
         long total = cpp_class_exact (complete_class (class_of_type (af->item_type)));
         a_mov_ri (rax, 0);
         load_this (rcx);
         for (long off = 0; off < total; )
         {
            int n = total - off >= 8 ? 8 : total - off >= 4 ? 4 : total - off >= 2 ? 2 : 1;
            Memory zm = mem_reg (rcx); zm.offset = base + off; zm.size = n;
            a_store (zm, rax);
            off += n;
         }
         int k = 0;
         for (CmmItem * a = mi->params->first; a != nullptr; a = a->next, k ++)
         {
            CmmExpr * v = a->toExpr ();
            if (v == nullptr || k >= parts.size ()) fail ("Constructor of " + cls->item_name + ": unsupported initialization of " + af->item_name);
            CmmSimpleDecl * part = parts.get (k);
            count_expr (v);
            gen (v, rax, ALL_REGS);
            convert (rax, v->item_type, part->item_type);
            load_this (rcx);
            Memory pm = mem_reg (rcx);
            pm.offset = base + field_offset (part);
            long bo = 0, bs = 0, bsh = 0, bw = 0;
            if (c_bit_field (part, bo, bs, bsh, bw)) store_bits (pm, rax, part);
            else store (pm, rax, part->item_type);
         }
         continue;
      }
      CmmExpr * e = mi->params->first->toExpr ();
      if (e == nullptr) fail ("Constructor of " + cls->item_name + ": unsupported initialization of " + af->item_name);
      count_expr (e);
      gen (e, rax, ALL_REGS);
      convert (rax, e->item_type, af->item_type);
      load_this (rcx);
      Memory m = mem_reg (rcx);
      m.offset = field_offset (af) + lib_member_shift (cls, af);
      store (m, rax, af->item_type);
   }

   if (defn->body != nullptr) code_stat (defn->body);
   a_bind (ret_label);
   func_epilogue ();
   this_var = nullptr;
}

/* the member with this name in an anonymous union or struct of the class (one level) */
CmmSimpleDecl * AsmModule::lib_anon_field (CmmClass * cls, string name)
{
   if (cls == nullptr || cls->members == nullptr) return nullptr;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmClass * inner = item->toClass ())
         if (inner->item_name == "" && inner->members != nullptr && ! cmm_lib_named_member.contains (inner))
            for (CmmItem * m = inner->members->first; m != nullptr; m = m->next)
               if (CmmSimpleDecl * f = m->toSimpleDecl ())
                  if (is_field (f) && f->item_name == name) return f;
   return nullptr;
}

void AsmModule::code_lib_dtor (CmmClass * cls, CmmSimpleDecl * defn, string sym, bool weak)
{
   LibLayout * layout = cpp_lib_layout (cls);
   string sym2 = lib_special_variant (sym, "D1", "D2");
   string sym0 = lib_special_variant (sym, "D1", "D0");
   if (sym2 == "") fail ("Destructor of " + cls->item_name + ": unexpected symbol " + sym);

   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = cls;
   cpp_current_const = false;
   cpp_abi_params = true;
   frame_size = frame_of (defn, defn->body, true, params);
   cur_result = nullptr;
   cur_ref = false;
   flags_result = false;
   func_local = false;
   func_weak = weak;
   int l1 = lib_symbol_labels.contains (sym) ? lib_symbol_labels.get (sym) : named_label (sym, true);
   int l2 = lib_symbol_labels.contains (sym2) ? lib_symbol_labels.get (sym2) : named_label (sym2, true);
   lib_symbol_labels.store (sym, l1);
   lib_symbol_labels.store (sym2, l2);
   a_func_begin (l1, label_text [l1]);   // the complete object destructor: the same code
   a_jmp (l2);
   func_prologue (l2, label_text [l2]);
   store_params (params, true);
   ret_label = new_label ();

   lib_store_vptrs (cls);   // virtual calls in the body: this class
   if (defn->body != nullptr) code_stat (defn->body);
   a_bind (ret_label);

   /* members and bases in the reverse order */
   Sequence <CmmSimpleDecl *> fields;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
            fields.add (field);
   for (int i = fields.size (); i > 0; i --)
   {
      CmmSimpleDecl * field = fields [i - 1];
      CmmExpr * lim = nullptr;
      CmmClass * fc = class_of_type (field->item_type);
      if (fc == nullptr)
      {
         long long acount = 0;
         if (cpp_array_class (field->item_type, acount) != nullptr)
         {
            ObjLoc aloc;
            aloc.in_this = true;
            aloc.off = field_offset (field);
            destruct_object (aloc, field->item_type);   // array of objects
         }
         continue;
      }
      if (! cpp_needs_dtor (fc)) continue;
      load_this (rdi);
      a_op_ri (OP_ADD, rdi, field_offset (field));
      cpp_dtor_at (complete_class (fc), rdi);
   }
   for (int i = layout->bases.size (); i > 0; i --)
   {
      CmmClass * base = complete_class (layout->bases.get (i - 1));
      if (! cpp_needs_dtor (base)) continue;
      string bsym = cpp_special_symbol (base, "D2Ev");
      if (bsym == "") fail ("Destructor of " + cls->item_name + ": no symbol of the destructor of " + base->item_name);
      if (cpp_dtor (base) == nullptr) lib_implicit_dtor (base);
      load_this (rdi);
      if (layout->base_offsets.get (i - 1) != 0) a_op_ri (OP_ADD, rdi, layout->base_offsets.get (i - 1));
      bool pad = (depth % 2) != 0;
      if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
      cpp_call_symbol (bsym);
      if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
   }
   func_epilogue ();
   this_var = nullptr;

   /* the deleting destructor: D1 and operator delete */
   if (sym0 != "" && layout->polymorphic)
   {
      int l0 = lib_symbol_labels.contains (sym0) ? lib_symbol_labels.get (sym0) : named_label (sym0, true);
      lib_symbol_labels.store (sym0, l0);
      func_weak = weak;
      a_func_begin (l0, label_text [l0]);
      a_push (rdi);                 // this, and the alignment of the stack
      a_call_label (l2);
      a_pop (rdi);
      a_op_ri (OP_SUB, rsp, 8);
      a_call_extern ("_ZdlPv");
      a_op_ri (OP_ADD, rsp, 8);
      a_ret ();
   }
}

/* ---- virtual tables, type information, thunks and implicit destructors, written by cmm ----

   The class of a header (--lib-headers: also a header of the program) is a class of C++; the
   compiler that compiles its key function writes the group of its virtual tables (_ZTV), its
   type information (_ZTI, _ZTS) and the thunks of its methods. A class without a key function
   (and the type information of a class without virtual methods) is written as weak symbols by
   every unit that uses it - as g++ does. */

/* does the main file define the function f of the class */
static bool lib_defined_here (CmmClass * cls, CmmSimpleDecl * f)
{
   string sym = is_dtor_decl (f) ? string ("") : cpp_lib_symbol (f);
   for (int k = 0; k < cls->implementation_list.size (); k ++)
   {
      CmmSimpleDecl * defn = cls->implementation_list.get (k);
      if (defn->body == nullptr || cmm_lib_file (defn->src_file) || defn->template_decl != nullptr) continue;
      if (is_dtor_decl (f)) { if (is_dtor_decl (defn)) return true; }
      else if (! is_ctor_decl (defn) && ! is_dtor_decl (defn) && sym != "" && cpp_lib_symbol (defn) == sym) return true;
   }
   return false;
}

/* 0: another object has the tables of the class, 1: this unit (it defines the key function),
   2: this unit, weak (no key function), 3: only the type information, weak (no virtual methods) */
int AsmModule::lib_tables_of (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cmm_lib_main == "") return 0;
   if (lib_tables_state.contains (cls)) return lib_tables_state.get (cls);
   int state = 0;
   string vt = cpp_lib_vtable_symbol (cls);
   LibLayout * l = cls->members != nullptr && cpp_header_kind (cls) && vt.length () > 4 ? cpp_lib_layout (cls) : nullptr;
   if (l != nullptr && l->state == LL_OK && ! l->is_union)
   {
      if (! l->polymorphic) state = 3;
      else
      {
         CmmSimpleDecl * key = cpp_lib_key_function (cls);
         if (key == nullptr) state = 2;
         else if (lib_defined_here (cls, key)) state = 1;
         if (state > 0)
         {
            Sequence <LibVtItem *> items;
            Sequence <LibThunk *> thunks;
            bool implicit = false;
            if (! cpp_lib_vtable_items (cls, items, thunks, implicit)) state = 0;
         }
      }
   }
   lib_tables_state.store (cls, state);
   if (state > 0)
   {
      if (state != 3) lib_vt_labels [cls] = named_label (vt, false);
      lib_ti_labels [cls] = named_label ("_ZTI" + vt.substr (4), false);
      lib_tables_pending.add (cls);
   }
   return state;
}

void AsmModule::lib_lea_vtable (int r, CmmClass * cls)
{
   cls = complete_class (cls);
   int state = lib_tables_of (cls);
   if (state == 1 || state == 2)
   {
      Memory m; m.base = NO_REG; m.label = lib_vt_labels [cls];
      a_lea (r, m);
   }
   else a_lea_extern (r, cpp_lib_vtable_symbol (cls));
}

void AsmModule::lib_lea_typeinfo (int r, CmmClass * cls)
{
   cls = complete_class (cls);
   if (lib_tables_of (cls) > 0)
   {
      Memory m; m.base = NO_REG; m.label = lib_ti_labels [cls];
      a_lea (r, m);
   }
   else a_lea_extern (r, "_ZTI" + cpp_lib_vtable_symbol (cls).substr (4));
}

void AsmModule::lib_data_typeinfo (CmmClass * cls)
{
   cls = complete_class (cls);
   if (lib_tables_of (cls) > 0) a_data_q_label (lib_ti_labels [cls]);
   else a_data_q_extern ("_ZTI" + cpp_lib_vtable_symbol (cls).substr (4));
}

/* thunks of the methods of a class that this unit compiles (also its implicit destructor):
   this -= delta, jump. A thunk belongs to the code of its method - a table written by another
   object names it; weak, as the unit that writes the table can make it too. */
void AsmModule::code_lib_thunks (Sequence <LibThunk *> & thunks)
{
   bool save_local = func_local;
   bool save_weak = func_weak;
   for (int k = 0; k < thunks.size (); k ++)
   {
      LibThunk * th = thunks.get (k);
      if (lib_symbol_labels.contains (th->symbol) || ! lib_symbol_labels.contains (th->target)) continue;
      bool sret = false;
      if (th->decl != nullptr)
      {
         // (also a trivial object returned in memory and QFlags <E> of Qt 4, returned by address
         // here - Qt::Orientations QBoxLayout::expandingDirections () const called by its
         // QLayoutItem: the thunk moved the place of the result, not this)
         sret = cpp_result_hidden (th->decl);   // this is in rsi
      }
      func_local = false;
      func_weak = true;
      int tl = named_label (th->symbol, true);
      lib_symbol_labels.store (th->symbol, tl);
      a_func_begin (tl, label_text [tl]);
      a_op_ri (OP_SUB, sret && ! a_sret_in_x8 () ? rsi : rdi, th->delta);   // (ARM64: this stays in x0)
      lib_lazy_use (th->target);
      a_jmp (lib_symbol_labels.get (th->target));
   }
   func_local = save_local;
   func_weak = save_weak;
}

void AsmModule::code_lib_tables ()
{
   // the classes with methods defined in this unit: the thunks of these methods (a table of
   // another object names them), and the tables when the key function is among them.
   // (code_program calls this in a loop until nothing is pending - thousands of rounds with the
   // headers of Qt and --lib-inline: the classes are looked for once, not in every round)
   if (! lib_here_scanned)
   {
      lib_here_scanned = true;
      for (int i = 0; i < cpp_classes.size (); i ++)
      {
         CmmClass * cls = complete_class (cpp_classes [i]);
         if (cls == nullptr || cls->members == nullptr || ! cpp_header_kind (cls)) continue;
         bool here = false;
         for (int k = 0; k < cls->implementation_list.size () && ! here; k ++)
            here = cls->implementation_list.get (k)->body != nullptr && ! cmm_lib_file (cls->implementation_list.get (k)->src_file);
         LibLayout * l = here ? cpp_lib_layout (cls) : nullptr;
         if (l == nullptr || l->state != LL_OK || ! l->polymorphic) continue;
         lib_here_classes.add (cls);
      }
   }
   for (int i = 0; i < lib_here_classes.size (); i ++)
   {
      CmmClass * cls = lib_here_classes.get (i);
      Sequence <LibVtItem *> items;
      Sequence <LibThunk *> thunks;
      bool implicit = false;
      if (cpp_lib_vtable_items (cls, items, thunks, implicit)) code_lib_thunks (thunks);
      lib_tables_of (cls);
   }
   while (lib_tables_done < lib_tables_pending.size ())   // (the list can grow: type information of the bases)
   {
      CmmClass * cls = lib_tables_pending.get (lib_tables_done ++);
      int state = lib_tables_state.get (cls);
      bool is_weak = state != 1;
      LibLayout * l = cpp_lib_layout (cls);
      string type = cpp_lib_vtable_symbol (cls).substr (4);
      if (state != 3)
      {
         Sequence <LibVtItem *> items;
         Sequence <LibThunk *> thunks;
         bool implicit = false;
         cpp_lib_vtable_items (cls, items, thunks, implicit);
         if (implicit)
         {
            lib_implicit_dtor (cls);
            if (! lib_symbol_labels.contains (cpp_special_symbol (cls, "D0Ev")))
               fail ("Implicit destructor of " + cls->item_name + " for its virtual table cannot be made (asm)");
         }
         code_lib_thunks (thunks);
         int vl = lib_vt_labels [cls];
         a_data_begin (vl, true);
         if (is_weak) a_data_weak (vl);
         for (int k = 0; k < items.size (); k ++)
         {
            LibVtItem * it = items.get (k);
            if (it->kind == LV_NUMBER) a_data_q (it->value);
            else if (it->kind == LV_TYPEINFO) a_data_q_label (lib_ti_labels [cls]);
            else if (lib_symbol_labels.contains (it->symbol))
            {
               lib_lazy_use (it->symbol);
               a_data_q_label (lib_symbol_labels.get (it->symbol));
            }
            else a_data_q_extern (it->symbol);
         }
      }
      /* the name of the type and the type information: no base, one public base at the offset 0,
         or the list of the bases (offset << 8 | flags: 2 public) */
      int nl = named_label ("_ZTS" + type, false);
      a_data_begin (nl, true);
      if (is_weak) a_data_weak (nl);
      a_data_string (type);
      Sequence <bool> is_public;
      CmmBaseItem * bi = cls->base_list != nullptr ? cls->base_list->first : nullptr;
      for (int k = 0; k < l->bases.size (); k ++)
      {
         bool pub = cls->style == structStyle;
         if (bi != nullptr)
         {
            if (bi->access == publicBase) pub = true;
            else if (bi->access != unknownBase) pub = false;
            bi = bi->next;
         }
         is_public.add (pub);
      }
      int tl = lib_ti_labels [cls];
      bool single = l->bases.size () == 1 && l->base_offsets.get (0) == 0 && is_public.get (0);
      // (before the data of this class: a label of a base made here is a new data block)
      for (int k = 0; k < l->bases.size (); k ++) lib_tables_of (l->bases.get (k));
      a_data_begin (tl, true);
      if (is_weak) a_data_weak (tl);
      if (l->bases.size () == 0)
      {
         a_data_q_extern_off ("_ZTVN10__cxxabiv117__class_type_infoE", 16);
         a_data_q_label (nl);
      }
      else if (single)
      {
         a_data_q_extern_off ("_ZTVN10__cxxabiv120__si_class_type_infoE", 16);
         a_data_q_label (nl);
         lib_data_typeinfo (l->bases.get (0));
      }
      else
      {
         a_data_q_extern_off ("_ZTVN10__cxxabiv121__vmi_class_type_infoE", 16);
         a_data_q_label (nl);
         a_data_q ((long long) l->bases.size () << 32);   // flags (0), number of the bases
         for (int k = 0; k < l->bases.size (); k ++)
         {
            lib_data_typeinfo (l->bases.get (k));
            a_data_q ((l->base_offsets.get (k) << 8) | (is_public.get (k) ? 2 : 0));
         }
      }
   }
}

/* members and bases with destructors, in the order of the destruction; false: cannot be made here */
bool AsmModule::implicit_dtor_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols, Sequence <CmmClass *> & classes)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (cls->members == nullptr || l == nullptr || l->state != LL_OK || l->is_union) return false;
   Sequence <CmmSimpleDecl *> fields;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
            fields.add (field);
   for (int i = fields.size (); i > 0; i --)
   {
      CmmSimpleDecl * field = fields [i - 1];
      CmmClass * fc = class_of_type (field->item_type);
      if (fc == nullptr)
      {
         long long acount = 0;
         CmmClass * ac = cpp_array_class (field->item_type, acount);
         if (ac != nullptr && cpp_needs_dtor (ac))
         {
            // an array of objects (QDockAreaLayoutInfo docks [4]): the elements from the last one
            ac = complete_class (ac);
            LibLayout * al = cpp_lib_layout (ac);
            CmmSimpleDecl * ad = cpp_dtor (ac);
            string asym = ad != nullptr ? cpp_symbol (ad) : cpp_special_symbol (ac, "D1Ev");
            long aoff = l->field_offsets.contains (field) ? l->field_offsets.get (field) : -1;
            if (! is_cpp_class (ac) || asym == "" || aoff < 0 || al == nullptr || al->state != LL_OK || acount <= 0) return false;
            for (long long e = acount - 1; e >= 0; e --)
            {
               offsets.add (aoff + e * al->size);
               symbols.add (asym);
               classes.add (ad == nullptr ? ac : nullptr);
            }
         }
         continue;
      }
      fc = complete_class (fc);
      if (! is_cpp_class (fc)) return false;
      if (! cpp_needs_dtor (fc)) continue;
      CmmSimpleDecl * d = cpp_dtor (fc);
      string sym = d != nullptr ? cpp_symbol (d) : cpp_special_symbol (fc, "D1Ev");
      long off = l->field_offsets.contains (field) ? l->field_offsets.get (field) : -1;
      if (sym == "" || off < 0) return false;
      offsets.add (off);
      symbols.add (sym);
      classes.add (d == nullptr ? fc : nullptr);
   }
   for (int i = l->bases.size (); i > 0; i --)
   {
      CmmClass * base = complete_class (l->bases.get (i - 1));
      if (! cpp_needs_dtor (base)) continue;
      string sym = cpp_special_symbol (base, "D2Ev");
      if (sym == "") return false;
      offsets.add (l->base_offsets.get (i - 1));
      symbols.add (sym);
      classes.add (cpp_dtor (base) == nullptr ? base : nullptr);
   }
   return true;
}

/* A class without a declared destructor: its implicit one (D1, D2, with virtual methods D0) is
   made by this unit as a weak symbol - a compiler of C++ makes it only where it is used. */
void AsmModule::lib_implicit_dtor (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cmm_lib_main == "" || implicit_dtor_refused.contains (cls)) return;
   string sym = cpp_special_symbol (cls, "D1Ev");
   if (sym == "" || lib_symbol_labels.contains (sym)) return;
   Sequence <long> offsets;
   Sequence <string> symbols;
   Sequence <CmmClass *> classes;
   LibLayout * l = cpp_lib_layout (cls);
   bool refused = cpp_dtor (cls) != nullptr || ! cpp_header_kind (cls) || ! implicit_dtor_parts (cls, offsets, symbols, classes);
   // an instance of a class template: not with a class of the C++ standard library inside
   // (Dictionary <int, Edit *> with a std::map: cmm has only its replacement declaration), not
   // with a class defined in the source as an argument (left to the compiler of the library)
   if (! refused && cmm_lib_inst_name.contains (cls))
   {
      if (lib_local_class_symbol (sym)) refused = true;
      for (int k = 0; k < symbols.size (); k ++)
         if (cmm_imacros == "" && (symbols.get (k).substr (0, 5) == "_ZNSt" || symbols.get (k).substr (0, 6) == "_ZNKSt")) refused = true;   // (not with the real libstdc++)
   }
   if (refused)
   {
      implicit_dtor_refused.store (cls, true);
      return;
   }
   lib_symbol_labels.store (sym, named_label (sym, true));
   lib_symbol_labels.store (cpp_special_symbol (cls, "D2Ev"), named_label (cpp_special_symbol (cls, "D2Ev"), true));
   if (l->polymorphic) lib_symbol_labels.store (cpp_special_symbol (cls, "D0Ev"), named_label (cpp_special_symbol (cls, "D0Ev"), true));
   implicit_dtor_pending.add (cls);
}

void AsmModule::code_implicit_dtors ()
{
   while (implicit_dtor_done < implicit_dtor_pending.size ())   // (the list can grow)
   {
      CmmClass * cls = implicit_dtor_pending.get (implicit_dtor_done ++);
      LibLayout * l = cpp_lib_layout (cls);
      Sequence <long> offsets;
      Sequence <string> symbols;
      Sequence <CmmClass *> classes;
      implicit_dtor_parts (cls, offsets, symbols, classes);
      for (int k = 0; k < classes.size (); k ++)
         if (classes.get (k) != nullptr) lib_implicit_dtor (classes.get (k));
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = lib_symbol_labels.get (cpp_special_symbol (cls, "D1Ev"));
      int l2 = lib_symbol_labels.get (cpp_special_symbol (cls, "D2Ev"));
      a_func_begin (l1, label_text [l1]);
      a_jmp (l2);
      func_prologue (l2, label_text [l2]);
      a_mov_rr (r13, rdi);
      for (int k = 0; k < offsets.size (); k ++)
      {
         Memory m = mem_reg (r13); m.offset = offsets.get (k);
         a_lea (rdi, m);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         cpp_call_symbol (symbols.get (k));
         a_op_ri (OP_ADD, rsp, 8);
      }
      func_epilogue ();
      if (l->polymorphic)
      {
         int l0 = lib_symbol_labels.get (cpp_special_symbol (cls, "D0Ev"));
         a_func_begin (l0, label_text [l0]);
         a_push (rdi);                 // this, and the alignment of the stack
         a_call_label (l2);
         a_pop (rdi);
         a_op_ri (OP_SUB, rsp, 8);
         a_call_extern ("_ZdlPv");
         a_op_ri (OP_ADD, rsp, 8);
         a_ret ();
      }
      func_weak = false;
   }
}

/* bases and members with default constructors, in the order of the construction; false: the
   constructor cannot be made here (default values of parameters, values of members) */
/* arguments of a default constructor with default values of its parameters (QGraphicsEllipseItem
   (QGraphicsItem * parent = nullptr)): only integer constants and null pointers - a text "v1 v2 "
   for the registers; false: other values */
bool AsmModule::implicit_ctor_args (CppNode * plan, string & text)
{
   text = "";
   if (plan->args.size () > 5 || plan->varargs) return false;
   for (int i = 0; i < plan->args.size (); i ++)
   {
      CppNode * a = plan->args.get (i);
      long long v = 0;
      if (a->by_value || a->spill || a->ptype.kind == T_REAL || (a->ptype.kind == T_CLASS && a->ptype.ptr == 0)) return false;
      if (a->kind == CN_ZERO && a->cls == nullptr) v = 0;
      else if (a->kind == CN_VALUE && a->expr != nullptr && a->offset == 0 && const_value (a->expr, v)) { }
      else return false;
      text = text + IntToStr ((int) v) + " ";
   }
   return true;
}

void AsmModule::implicit_ctor_load (string text)
{
   static const int regs [5] = { rsi, rdx, rcx, r8, r9 };
   int n = 0;
   while (text != "" && n < 5)
   {
      size_t sp = text.find (' ');
      long v = 0;
      bool ok = false;
      StrToLong (text.substr (0, sp), v, ok);
      a_mov_ri (regs [n ++], v);
      text = text.substr (sp + 1);
   }
}

bool AsmModule::implicit_ctor_parts (CmmClass * cls, Sequence <long> & base_offsets, Sequence <string> & base_symbols,
                                     Sequence <long> & offsets, Sequence <string> & symbols)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (cls->members == nullptr || l == nullptr || l->state != LL_OK || l->is_union) return false;
   Sequence <CmmExpr *> none;
   for (int i = 0; i < l->bases.size (); i ++)
   {
      CmmClass * base = complete_class (l->bases.get (i));
      if (! cpp_needs_default_ctor (base)) continue;
      CppNode * plan = cpp_plan_ctor (base, none);
      string sym = plan->symbol != "" ? lib_special_variant (plan->symbol, "C1", "C2") : string ("");
      string values;
      if (sym == "" || ! implicit_ctor_args (plan, values)) return false;
      base_offsets.add (l->base_offsets.get (i));
      base_symbols.add (values + sym);   // (constant arguments before the symbol)
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (is_ref_decl (field) || cmm_lib_special.contains (field)) return false;   // (int x = 1; - the value was not read)
            CmmClass * fc = class_of_type (field->item_type);
            if (fc == nullptr)
            {
               long long acount = 0;
               CmmClass * ac = cpp_array_class (field->item_type, acount);
               if (ac != nullptr && cpp_needs_default_ctor (ac))
               {
                  // an array of objects (QDockAreaLayoutInfo docks [4]): each element by its constructor
                  ac = complete_class (ac);
                  LibLayout * al = cpp_lib_layout (ac);
                  if (! is_cpp_class (ac) || al == nullptr || al->state != LL_OK || acount <= 0 || field->init != nullptr) return false;
                  CppNode * aplan = cpp_plan_ctor (ac, none);
                  long aoff = l->field_offsets.contains (field) ? l->field_offsets.get (field) : -1;
                  string avalues;
                  if (aplan->symbol == "" || ! implicit_ctor_args (aplan, avalues) || aoff < 0) return false;
                  for (long long e = 0; e < acount; e ++)
                  {
                     offsets.add (aoff + e * al->size);
                     symbols.add (avalues + aplan->symbol);
                  }
                  continue;
               }
               // a value in the class (T * p = nullptr; int n = -1;): constants only, stored by
               // code_implicit_ctors
               if (field->init != nullptr)
               {
                  long long cv = 0; double cd = 0;
                  CmmExpr * value = simple_init (field);
                  if (value == nullptr || is_aggregate (field->item_type) || ! (const_value (value, cv) || const_double (value, cd))) return false;
               }
               continue;
            }
            if (field->init != nullptr) return false;   // (an object with a value in the class)
            fc = complete_class (fc);
            if (! is_cpp_class (fc)) return false;
            if (! cpp_needs_default_ctor (fc)) continue;
            CppNode * plan = cpp_plan_ctor (fc, none);
            long off = l->field_offsets.contains (field) ? l->field_offsets.get (field) : -1;
            string values;
            if (plan->symbol == "" || ! implicit_ctor_args (plan, values) || off < 0) return false;
            offsets.add (off);
            symbols.add (values + plan->symbol);
         }
   return true;
}

/* A class without a declared constructor whose bases, members or virtual tables need one: the
   implicit default constructor (C1, C2) is made by this unit as a weak symbol. */
void AsmModule::lib_implicit_ctor (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cmm_lib_main == "" || implicit_ctor_refused.contains (cls)) return;
   string sym = cpp_special_symbol (cls, "C1Ev");
   string sym2 = cpp_special_symbol (cls, "C2Ev");
   if (sym == "" || lib_symbol_labels.contains (sym)) return;
   Sequence <long> base_offsets, offsets;
   Sequence <string> base_symbols, symbols;
   LibLayout * l = cpp_lib_layout (cls);
   bool ok = cpp_header_kind (cls) && implicit_ctor_parts (cls, base_offsets, base_symbols, offsets, symbols);
   if (ok && cmm_lib_inst_name.contains (cls))   // (an instance of a class template: as its implicit destructor)
   {
      if (lib_local_class_symbol (sym)) ok = false;
      for (int k = 0; k < symbols.size (); k ++)
         if (cmm_imacros == "" && symbols.get (k).find ("_ZNSt") != string::npos) ok = false;   // (not with the real libstdc++)
      for (int k = 0; k < base_symbols.size (); k ++)
         if (cmm_imacros == "" && base_symbols.get (k).find ("_ZNSt") != string::npos) ok = false;
   }
   // (the tables of the class: written by this unit, or by the object with its key function)
   if (ok && l->polymorphic && (cpp_lib_vtable_symbol (cls).length () <= 4 || cpp_lib_vtable_bytes (cls) < 0)) ok = false;
   // an object with a value written in the class (string lang = ""; of CmmSwitches): the
   // constructor is made as one declared with an empty body, T () { } - code_lib_ctor stores
   // the values of the members (lib_field_args)
   bool by_body = false;
   if (! ok && implicit_ctor_valued (cls)) { ok = true; by_body = true; }
   if (! ok)
   {
      implicit_ctor_refused.store (cls, true);
      return;
   }
   lib_symbol_labels.store (sym, named_label (sym, true));
   lib_symbol_labels.store (sym2, named_label (sym2, true));
   if (by_body) implicit_ctor_body.store (cls, true);
   implicit_ctor_pending.add (cls);
}

/* a class of a header of the program without a declared constructor and with a member that is
   an object with a value written in the class - the only thing implicit_ctor_parts cannot do
   with constants and symbols */
bool AsmModule::implicit_ctor_valued (CmmClass * cls)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (! cpp_header_kind (cls) || cmm_lib_inst_name.contains (cls) || cls->members == nullptr) return false;
   if (l == nullptr || l->state != LL_OK || l->is_union) return false;
   if (l->polymorphic && (cpp_lib_vtable_symbol (cls).length () <= 4 || cpp_lib_vtable_bytes (cls) < 0)) return false;
   bool valued = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (is_ref_decl (field) || cmm_lib_special.contains (field)) return false;
            if (field->init != nullptr && class_of_type (field->item_type) != nullptr && is_cpp_class (complete_class (class_of_type (field->item_type))))
               valued = true;
         }
   return valued;
}

void AsmModule::code_implicit_ctors ()
{
   while (implicit_ctor_done < implicit_ctor_pending.size ())   // (the list can grow)
   {
      CmmClass * cls = implicit_ctor_pending.get (implicit_ctor_done ++);
      if (implicit_ctor_body.contains (cls))
      {
         // T () { } - a declaration made here, not a part of the class
         CmmConstructorDecl * defn = new CmmConstructorDecl;
         defn->kind = constructorDecl;
         defn->item_name = cls->item_name;
         defn->is_function = true;
         defn->is_constructor = true;
         defn->src_file = cls->src_file; defn->src_line = cls->src_line; defn->src_col = cls->src_col;
         CmmCompoundStat * body = new CmmCompoundStat;
         body->body = new CmmItemSect;
         body->src_file = cls->src_file; body->src_line = cls->src_line; body->src_col = cls->src_col;
         defn->body = body;
         code_lib_ctor (cls, defn, cpp_special_symbol (cls, "C1Ev"), true);
         func_weak = false;
         continue;
      }
      Sequence <long> base_offsets, offsets;
      Sequence <string> base_symbols, symbols;
      implicit_ctor_parts (cls, base_offsets, base_symbols, offsets, symbols);
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = lib_symbol_labels.get (cpp_special_symbol (cls, "C1Ev"));
      int l2 = lib_symbol_labels.get (cpp_special_symbol (cls, "C2Ev"));
      a_func_begin (l1, label_text [l1]);
      a_jmp (l2);
      func_prologue (l2, label_text [l2]);
      a_mov_rr (r13, rdi);
      for (int k = 0; k < base_offsets.size (); k ++)
      {
         Memory m = mem_reg (r13); m.offset = base_offsets.get (k);
         a_lea (rdi, m);
         string bs = base_symbols.get (k);
         size_t bp = bs.rfind (' ');
         if (bp != string::npos) { implicit_ctor_load (bs.substr (0, bp + 1)); bs = bs.substr (bp + 1); }
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         cpp_call_symbol (bs);
         a_op_ri (OP_ADD, rsp, 8);
      }
      lib_store_vptrs_at (cls, r13);
      for (int k = 0; k < offsets.size (); k ++)
      {
         Memory m = mem_reg (r13); m.offset = offsets.get (k);
         a_lea (rdi, m);
         string ms = symbols.get (k);
         size_t mp = ms.rfind (' ');
         if (mp != string::npos) { implicit_ctor_load (ms.substr (0, mp + 1)); ms = ms.substr (mp + 1); }
         a_op_ri (OP_SUB, rsp, 8);
         cpp_call_symbol (ms);
         a_op_ri (OP_ADD, rsp, 8);
      }
      // the constant values of members written in the class (checked by implicit_ctor_parts)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field) && field->init != nullptr && class_of_type (field->item_type) == nullptr)
               if (CmmExpr * value = simple_init (field))
               {
                  LibLayout * l = cpp_lib_layout (cls);
                  count_expr (value);
                  gen (value, rax, ALL_REGS & ~ bit (r13));
                  convert (rax, value->item_type, field->item_type);
                  Memory m = mem_reg (r13);
                  m.offset = l->field_offsets.contains (field) ? l->field_offsets.get (field) : field_offset (field);
                  long bo = 0, bs = 0, bsh = 0, bw = 0;
                  if (c_bit_field (field, bo, bs, bsh, bw)) store_bits (m, rax, field);
                  else store (m, rax, field->item_type);
               }
      func_epilogue ();
      func_weak = false;
   }
}

/* ---- inline methods of the classes of the headers of the program (bodies read on demand) ---- */

/* the unit uses the symbol: when it is a method of a header with a body, its code is made here */
void AsmModule::lib_lazy_use (string symbol)
{
   if (! lib_lazy_decls.contains (symbol)) return;
   CmmSimpleDecl * m = lib_lazy_decls.get (symbol);
   if (lib_lazy_used.contains (m)) return;
   lib_lazy_used.store (m, true);
   lib_lazy_pending.add (m);
}

/* a method is a local function of the unit (as an inline function of C++ that is not inlined);
   a constructor and a destructor are weak symbols */
void AsmModule::code_lib_lazy ()
{
   while (lib_lazy_done < lib_lazy_pending.size ())
   {
      CmmSimpleDecl * m = lib_lazy_pending.get (lib_lazy_done ++);
      CmmClass * cls = lib_lazy_class.contains (m) ? lib_lazy_class.get (m) : nullptr;
      CmmSimpleDecl * mdecl = cls != nullptr ? lib_lazy_decl_of.get (m) : m;   // the declaration in the class
      bool ctor = cls != nullptr && is_ctor_decl (m);
      bool dtor = cls != nullptr && is_dtor_decl (m);
      string sym = cls == nullptr ? m->item_name : cpp_lib_symbol (ctor || dtor ? m : mdecl);   // (a function: its name is the symbol already)
      // a method of an atomic integer of Qt (its body is QAtomicOps <T>::ref (_q_value), a template
      // over std::atomic that cannot be compiled - and no library has the method): the
      // instructions of the generator
      int aop = 0, abytes = 0;
      if (cls != nullptr && ! ctor && ! dtor && lib_symbol_labels.contains (sym) && lib_atomic_op (sym, aop, abytes))
      {
         lib_atomic_pending.add (sym);
         continue;
      }
      // the labels of the function - when its code cannot be made, they are calls of the library
      Sequence <int> labels;
      labels.add (lib_symbol_labels.get (sym));
      if (ctor) labels.add (lib_symbol_labels.get (lib_special_variant (sym, "C1", "C2")));
      if (dtor)
      {
         labels.add (lib_symbol_labels.get (lib_special_variant (sym, "D1", "D2")));
         string s0 = lib_special_variant (sym, "D1", "D0");
         if (lib_symbol_labels.contains (s0)) labels.add (lib_symbol_labels.get (s0));
      }
      code_late_functions ();   // (those asked for before: not a part of what can be taken back)
      late_coded_now.clear ();
      void * mark = a_code_mark ();
      jmp_buf s_jump;
      memcpy (s_jump, error_jump, sizeof (jmp_buf));
      bool s_ready = error_jump_ready;
      int s_late = cpp_late_functions.size ();
      disable_error_messages ();
      error_jump_ready = true;
      bool ok = false;
      lib_lazy_coding = true;
      if (setjmp (error_jump) == 0)
      {
         if (ctor) code_lib_ctor (cls, m, sym, true);
         else if (dtor) code_lib_dtor (cls, m, sym, true);
         else if (cls != nullptr) code_method (cls, mdecl, m);
         else code_function (m);
         // the functions without a symbol that it calls (instances of function templates, friend
         // operators): their code now - when one cannot be made, this function is not compiled either
         code_late_functions ();
         ok = true;
      }
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      error_jump_ready = s_ready;
      enable_error_messages ();
      func_weak = false;
      lib_lazy_coding = false;
      if (! ok)
      {
         // the code made so far is taken back; the state of the generator is set by the next function.
         // The functions without a symbol made for it: the one that failed is never compiled, the
         // others are made again when other code calls them
         late_labels ();
         // (also one asked for in an earlier attempt that was taken back and made again here)
         for (int k = 0; k < late_coded_now.size (); k ++)
         {
            CmmSimpleDecl * lf = late_coded_now.get (k);
            if (! late_coded_set.contains (lf) || ! late_coded_set.get (lf)) continue;
            if (lf == late_current)
            {
               lib_failed_symbols.store (lf->item_name, true);
               if (func_labels.contains (lf->item_name)) labels.add (func_labels.get (lf->item_name));
            }
            else { late_coded_set.store (lf, false); late_coded --; late_retry = true; }
         }
         late_current = nullptr;
         if (! a_code_rollback (mark, labels)) fail ("Function of a header cannot be compiled: " + last_error_msg);
         inplace_params.clear ();
         this_var = nullptr;
         ret_var = nullptr;
         depth = 0;
         lib_lazy_failed ++;
         not_compiled ("function of a header " + sym + " (a call of the library): " + last_error_msg);
      }
   }
}

/* ---- atomic integers of Qt ----

   QBasicAtomicInteger <T>::ref () is QAtomicOps <T>::ref (_q_value), a function template over
   std::atomic <T> - nothing cmm can read. The methods the inline code of Qt uses for its
   reference counts are a few instructions, written here (the object is the integer itself). */
bool AsmModule::lib_atomic_op (string symbol, int & op, int & bytes)
{
   // Qt 4 uses QBasicAtomicInt with native inline assembly. Its two operations
   // have fixed Itanium symbols; emit the same lock inc/dec instructions as for
   // the std::atomic based Qt 5 classes below.
   if (symbol == "_ZN15QBasicAtomicInt3refEv") { op = 0; bytes = 4; return true; }
   if (symbol == "_ZN15QBasicAtomicInt5derefEv") { op = 1; bytes = 4; return true; }
   // (the other operations of qatomic_x86_64.h of Qt 4 are inline assembly of gcc too:
   // testAndSet... is lock cmpxchg, fetchAndAdd... lock xadd, fetchAndStore... xchg - for
   // QBasicAtomicInt and for every QBasicAtomicPointer <T>, where the symbol ends with the
   // name of the method and its parameters; Q_GLOBAL_STATIC uses testAndSetOrdered)
   if (symbol.substr (0, 20) == "_ZN15QBasicAtomicInt")
   {
      string m = symbol.substr (20);
      if (m == "17testAndSetOrderedEii" || m == "17testAndSetRelaxedEii" || m == "17testAndSetAcquireEii" || m == "17testAndSetReleaseEii")
      { op = 5; bytes = 4; return true; }
      if (m == "18fetchAndAddOrderedEi" || m == "18fetchAndAddRelaxedEi" || m == "18fetchAndAddAcquireEi" || m == "18fetchAndAddReleaseEi")
      { op = 6; bytes = 4; return true; }
      if (m == "20fetchAndStoreOrderedEi" || m == "20fetchAndStoreRelaxedEi" || m == "20fetchAndStoreAcquireEi" || m == "20fetchAndStoreReleaseEi")
      { op = 7; bytes = 4; return true; }
   }
   if (symbol.substr (0, 25) == "_ZN19QBasicAtomicPointerI")
   {
      // (two parameters T *, T * - not testAndSetOrdered (T *, T *, T * &) of Qt 5, whose
      // parameters end with a reference)
      const char * tas [] = { "E17testAndSetOrderedEP", "E17testAndSetRelaxedEP", "E17testAndSetAcquireEP", "E17testAndSetReleaseEP" };
      for (int k = 0; k < 4; k ++)
      {
         size_t pos = symbol.rfind (tas [k]);
         if (pos != string::npos && symbol.find ('R', pos + strlen (tas [k])) == string::npos) { op = 5; bytes = 8; return true; }
      }
      const char * fas [] = { "E20fetchAndStoreOrderedEP", "E20fetchAndStoreRelaxedEP", "E20fetchAndStoreAcquireEP", "E20fetchAndStoreReleaseEP" };
      for (int k = 0; k < 4; k ++)
         if (symbol.rfind (fas [k]) != string::npos) { op = 7; bytes = 8; return true; }
   }

   // QMapNode <K, V>::destroySubTree () for a key and a value without destructors (int, pointers):
   // callDestructorIfNecessary and doDestroySubTree (std::false_type) do nothing - the choice is
   // made by std::integral_constant <bool, QTypeInfo <T>::isComplex || ...>, which cmm does not
   // evaluate. (With a class as the key or the value the symbol stays a call of the library.)
   const string map_end = "E14destroySubTreeEv";
   if (symbol.substr (0, 13) == "_ZN8QMapNodeI" && symbol.length () > 13 + map_end.length () &&
       symbol.substr (symbol.length () - map_end.length ()) == map_end)
   {
      string args = symbol.substr (13, symbol.length () - 13 - map_end.length ());
      size_t pos = 0;
      int count = 0;
      bool scalar = true;
      while (pos < args.length () && scalar)
      {
         bool pointer = false;
         while (pos < args.length () && (args [pos] == 'P' || args [pos] == 'K')) { if (args [pos] == 'P') pointer = true; pos ++; }
         if (pos >= args.length ()) { scalar = false; break; }
         char c = args [pos];
         if (string ("ijlmxysthcab").find (c) != string::npos) pos ++;
         else if (pointer && c >= '1' && c <= '9')
         {
            size_t len = 0;
            while (pos < args.length () && args [pos] >= '0' && args [pos] <= '9') { len = 10 * len + (size_t) (args [pos] - '0'); pos ++; }
            if (pos + len > args.length ()) scalar = false;
            pos += len;
         }
         else scalar = false;
         count ++;
      }
      if (scalar && count == 2) { op = 4; bytes = 8; return true; }
      return false;
   }
   if (symbol.length () < 30 || symbol.substr (0, 3) != "_ZN") return false;
   bool is_const = symbol.substr (0, 4) == "_ZNK";
   string rest = symbol.substr (is_const ? 4 : 3);
   bool pointer = false;
   if (rest.substr (0, 22) == "19QBasicAtomicIntegerI") rest = rest.substr (21);        // from the I
   else if (rest.substr (0, 22) == "19QBasicAtomicPointerI") { rest = rest.substr (21); pointer = true; }
   else return false;
   if (symbol.substr (0, 3) != "_ZN") return false;
   // the argument of the template: one letter of a builtin type for an integer
   size_t end = rest.find ("E");
   if (pointer)
   {
      // (the name of the class has substitutions and nested names: the method is found by its name)
      bytes = 8;
      end = string::npos;
      const char * names [] = { "E11loadRelaxedEv", "E11loadAcquireEv", "E12storeRelaxedE", "E12storeReleaseE" };
      for (int k = 0; k < 4 && end == string::npos; k ++)
      {
         size_t pos = rest.rfind (names [k]);
         if (pos != string::npos && (k < 2 ? pos + strlen (names [k]) == rest.length () : true)) end = pos;
      }
      if (end == string::npos) return false;
   }
   else
   {
      if (end != 2) return false;   // "I" letter "E"
      char c = rest [1];
      if (c == 'i' || c == 'j') bytes = 4;
      else if (c == 'l' || c == 'm' || c == 'x' || c == 'y') bytes = 8;
      else return false;
   }
   string method = rest.substr (end + 1);
   if (method == "3refEv" && ! pointer && ! is_const) op = 0;
   else if (method == "5derefEv" && ! pointer && ! is_const) op = 1;
   else if ((method == "11loadRelaxedEv" || method == "11loadAcquireEv") && is_const) op = 2;
   else if ((method.substr (0, 15) == "12storeRelaxedE" || method.substr (0, 15) == "12storeReleaseE") && ! is_const) op = 3;
   // the default constructor (= default in Qt, trivial: g++ has no code for it; called by the
   // implicit constructor of a class with such a member, QtPrivate::RefCount): nothing
   else if ((method == "C1Ev" || method == "C2Ev") && ! pointer && ! is_const) op = 4;
   else return false;
   return true;
}

void AsmModule::code_lib_atomics ()
{
   while (lib_atomic_done < lib_atomic_pending.size ())
   {
      string symbol = lib_atomic_pending.get (lib_atomic_done ++);
      int op = 0, bytes = 0;
      lib_atomic_op (symbol, op, bytes);
      func_local = false;
      func_weak = true;
      int l = lib_symbol_labels.get (symbol);
      a_func_begin (l, label_text [l]);
      if (op != 4 && ! a_atomic (op, bytes)) fail ("Atomic integers of Qt are not supported by this backend");
      a_ret ();
      func_weak = false;
   }
}

/* new (p) T (x) (the parser and the text of an instance of a template write it as
   ((T *) (p))->__cm_construct (x)): the constructor of T for the object at p; the value is p */
bool AsmModule::lib_placement_new (CmmCallExpr * call, int t, int avail)
{
   if (call->left != nullptr)
      if (CmmAccessExpr * ca = call->left->toAccessExpr ())
         if (ca->field_name != nullptr && ca->item_decl == nullptr && ca->field_name->item_decl == nullptr &&
             get_simple_name (ca->field_name) == "__cm_construct" && ca->left != nullptr && ca->kind == ptrFieldExpr)
         {
            CmmClass * cc = complete_class (class_of_ptr (ca->left->item_type));
            // new (p) T (other); new (p) T; with a type that is no class (T named by a typedef of a
            // pointer to a function - a method of QList <QtPluginInstanceFunction>): the value is
            // stored at p (zero without an argument)
            if (cc == nullptr)
               if (CmmType * et = elem_type (ca->left->item_type))
                  if (class_of_type (et) == nullptr && ! is_real_type (et) && ! is_aggregate (et))
                  {
                     CmmExpr * src = nullptr;
                     int sn = 0;
                     if (call->param_list != nullptr)
                        for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next, sn ++) src = a->toExpr ();
                     if (sn == 0 || (sn == 1 && src != nullptr))
                     {
                        count_expr (ca->left);
                        if (src != nullptr) count_expr (src);
                        gen (ca->left, rax, avail | CALLER);
                        a_push (rax); depth ++;
                        if (src != nullptr) gen (src, rax, avail | CALLER);
                        else a_mov_ri (rax, 0);
                        a_mov_rr (r11, rax);
                        a_pop (rax); depth --;
                        store (mem_reg (rax), r11, et);
                        if (t != rax) a_mov_rr (t, rax);
                        return true;
                     }
                  }
            // new (p) T (other) of a class of the source without a constructor (a method of
            // QList <UsageInfo>): a copy of the object at p
            if (cc != nullptr && ! is_cpp_class (cc) && ! needs_ctor (cc) && call->param_list != nullptr &&
                call->param_list->first != nullptr && call->param_list->first->next == nullptr)
               if (CmmExpr * src = call->param_list->first->toExpr ())
                  if (src->item_type != nullptr && ! is_pointer_type (src->item_type) &&
                      complete_class (class_of_type (src->item_type)) == cc)
                  {
                     int pool = (avail | CALLER) & CALLEE;
                     int rp = pick (pool, -1);
                     int rs = pick (pool & ~ bit (rp), -1);
                     if (rp < 0 || rs < 0) { rp = rbx; rs = r12; }
                     count_expr (ca->left);
                     count_expr (src);
                     gen (ca->left, rax, avail | CALLER);
                     a_push (rax); depth ++;
                     gen_addr (src, rax, avail | CALLER);
                     a_mov_rr (r11, rax);
                     a_pop (rax); depth --;
                     copy_object (rax, r11, class_size (cc), rdx);
                     if (t != rax) a_mov_rr (t, rax);
                     return true;
                  }
            // new (p) T (other) of a class of the source with constructors, none of them the copy
            // constructor (a method of QList <QModifKeyName>): a copy of the object, member by member
            if (cc != nullptr && ! is_cpp_class (cc) && needs_ctor (cc) && user_copy_ctor (cc) == nullptr &&
                call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next == nullptr)
               if (CmmExpr * src = call->param_list->first->toExpr ())
                  if (src->item_type != nullptr && ! is_pointer_type (src->item_type) &&
                      complete_class (class_of_type (src->item_type)) == cc)
                  {
                     int rp = pick (avail & CALLEE, -1);
                     int rs = rp >= 0 ? pick (avail & CALLEE & ~ bit (rp), -1) : -1;
                     int tmp = rs >= 0 ? pick (avail & ~ bit (rp) & ~ bit (rs), -1) : -1;
                     if (rp < 0 || rs < 0 || tmp < 0) fail ("No register available (placement new)");
                     count_expr (ca->left);
                     count_expr (src);
                     gen (ca->left, rp, avail);
                     gen_addr (src, rs, avail & ~ bit (rp));
                     copy_value (rp, rs, cc, tmp);
                     if (t != rp) a_mov_rr (t, rp);
                     return true;
                  }
            // new (p) T; new (p) T (a, b) of a class of the source (QVector <QWizardField>::realloc,
            // QVarLengthArray <QT_PointF>): its constructor for the object at p, nothing for a
            // class without constructors and without arguments
            if (cc != nullptr && ! is_cpp_class (cc))
            {
               Sequence <CmmExpr *> sargs;
               if (call->param_list != nullptr)
                  for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
                     if (CmmExpr * x = a->toExpr ()) sargs.add (x);
               if (needs_ctor (cc) || sargs.size () == 0)
               {
                  int rp = pick (avail & CALLEE, -1);
                  if (rp < 0) fail ("No register available (placement new)");
                  count_expr (ca->left);
                  for (int i = 0; i < sargs.size (); i ++) count_expr (sargs.get (i));
                  gen (ca->left, rp, avail);
                  if (needs_ctor (cc))
                  {
                     SelfArg pself;
                     pself.mode = SELF_REG;
                     pself.reg = rp;
                     call_ctor (cc, pself, sargs, call, nullptr, avail & ~ bit (rp));
                  }
                  if (t != rp) a_mov_rr (t, rp);
                  return true;
               }
            }
            if (cc == nullptr || ! is_cpp_class (cc)) fail ("Placement new: the class of the object is not known");
            Sequence <CmmExpr *> cargs;
            if (call->param_list != nullptr)
               for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ())
                  {
                     if (CmmExpr * moved = cpp_lib_move_arg (x)) x = moved;   // new (p) T (std::move (copy))
                     cargs.add (x);
                  }
            for (int i = 0; i < cargs.size (); i ++) count_expr (cargs.get (i));
            count_expr (ca->left);
            int mark = cpp_full_begin ();
            CppNode * n = cpp_plan_ctor (cc, cargs);
            if (n->symbol == "" && cargs.size () == 1 && n->args.size () == 1)
            {
               // a class copied as bytes (new (d->end ()) T (t) of QVector <QPointF>): the place
               // first, then the address of the object
               long keep = cpp_alloc_bytes (8);
               gen (ca->left, rax, avail | CALLER);
               Memory km = cpp_frame (keep);
               a_store (km, rax);
               gen_addr (cargs.get (0), rax, avail | CALLER);
               Memory rm = cpp_frame (keep);
               a_load (rdx, rm);
               copy_object (rdx, rax, cpp_class_exact (cc), r11);
               a_mov_rr (rax, rdx);
               cpp_full_end (mark, true);
               if (t != rax) a_mov_rr (t, rax);
               return true;
            }
            if (n->symbol == "" && cargs.size () == 0)
            {
               // new (p) T; of a class without constructors (a struct of C: QLayoutStruct,
               // HB_GlyphAttributes in QVector <T>::realloc, QVarLengthArray): only the place
               gen (ca->left, rax, avail | CALLER);
               cpp_full_end (mark, true);
               if (t != rax) a_mov_rr (t, rax);
               return true;
            }
            if (n->symbol == "") fail ("Placement new: no constructor of " + cc->item_name + " for these arguments");
            // the place is evaluated once (new (d->allocateNode (...)) Node (...), new (dst ++) T (* src ++)),
            // before the arguments; its value is kept in the frame for the call and for the result
            long keep = cpp_alloc_bytes (8);
            gen (ca->left, rax, avail | CALLER);
            Memory km = cpp_frame (keep);
            a_store (km, rax);
            long save_ptr = cpp_self_ptr;
            cpp_self_ptr = keep;
            cpp_call_node (n, cpp_ptr_off, avail | CALLER);
            cpp_self_ptr = save_ptr;
            Memory rm = cpp_frame (keep);
            a_load (rax, rm);
            cpp_full_end (mark, true);   // (the temporaries of the arguments; rax is kept)
            if (t != rax) a_mov_rr (t, rax);
            return true;
         }
   return false;
}
