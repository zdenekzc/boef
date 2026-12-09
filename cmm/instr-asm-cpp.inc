/* instr-asm-cpp.inc - tridy C++ (Qt5) v generatoru x86-64 (pasm);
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
       primo do x), destruktor na konci bloku (dtor_vars, destruct_object),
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
            CmmClass * cls = complete_class (convClass (name->item_decl));
            if (is_cpp_class (cls))
            {
               Sequence <CmmExpr *> args;
               cpp_args (n->init_list, args);
               total = total + cpp_plan_temp_bytes (cpp_plan_ctor (cls, args));   // new T (...)
            }
         }
   if (CmmCallExpr * call = e->toCallExpr ())
   {
      // funkce C-- s parametrem tridy C++ hodnotou: kopie argumentu (cpp_arg_addr)
      CmmSimpleDecl * f = called_decl (call);
      CmmItemSect * plist = f != nullptr ? params_of (f) : nullptr;
      if (plist != nullptr)
         for (CmmItem * p = plist->first; p != nullptr; p = p->next)
            if (CmmSimpleDecl * pd = p->toSimpleDecl ())
            {
               CmmClass * pc = class_of_type (pd->item_type);
               if (pc != nullptr && is_cpp_class (pc) && ! is_ref_decl (pd) && pd->item_type->toPointerDeclarator () == nullptr)
                  total = total + cpp_class_bytes (pc);
            }
   }
   CppSubitems sub;
   e->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      total = total + cpp_expr_bytes (sub.nodes [i]);
   return total;
}

/* misto pro cele telo funkce: kazdy docasny objekt vlastni (bez opakovaneho pouziti) */
long AsmModule::cpp_stat_bytes (CmmItem * stat)
{
   if (stat == nullptr || cpp_classes.size () == 0) return 0;
   long total = cpp_expr_bytes (stat);
   // lokalni objekty trid C++: konstruktor a jeho argumenty (T x = "text")
   if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      CmmClass * cls = class_of_type (d->item_type);
      if (cls != nullptr && is_cpp_class (cls) && ! is_ref_decl (d))
      {
         Sequence <CmmExpr *> cons;
         for (int i = 0; i < d->construction_list.size (); i++) cons.add (d->construction_list.get (i));
         CppNode * plan = cpp_plan_init (cls, simple_init (d), cons);
         total = total + cpp_plan_temp_bytes (plan) + cpp_class_bytes (cls);
      }
   }
   // return objekt tridy C++ (cpp_return): misto pro vysledek
   if (CmmReturnStat * r = stat->toReturnStat ())
      if (r->return_expr != nullptr)
      {
         CppArg a = cpp_arg (r->return_expr);
         if (a.kind == A_OBJ && is_cpp_class (a.cls)) total = total + cpp_class_bytes (a.cls);
      }
   CppSubitems sub;
   stat->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      if (CmmItem * s = sub.nodes [i]->toItem ())
         if (s->toExpr () == nullptr)
            total = total + cpp_stat_bytes (s);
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
   if (dtor == nullptr) return;
   if (addr_reg != rdi) a_mov_rr (rdi, addr_reg);
   bool pad = (depth % 2) != 0;
   if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
   a_call_extern (cpp_symbol (dtor));
   if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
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
      if (cpp_live_desc [i] != 0)
      {
         // vysledek volani (objekt C--, kontejner), ktery se nepresunul: cm_drop
         { int r = rax; a_lea (r, m); } rt_arg ();
         desc_arg (cpp_live_desc [i]);
         rt_finish ("cm_drop", 2);
         continue;
      }
      a_lea (rdi, m);
      cpp_dtor_at (cpp_live_cls [i], rdi);
   }
   if (keep_result) { a_pop (rax); depth --; }
   while (cpp_live_off.size () > mark)
   {
      cpp_live_off.pop ();
      cpp_live_cls.pop ();
      cpp_live_desc.pop ();
   }
}

/* konec deklarace: jen nepresunute vysledky volani s popisem cm_Type (objekty C--,
   kontejnery) - cm_drop; docasne objekty C++ zustanou (rusi je cpp_local) */
void AsmModule::cpp_full_end_desc (int mark)
{
   int keep = mark;
   for (int i = mark; i < cpp_live_off.size (); i++)
   {
      if (cpp_live_desc [i] != 0)
      {
         Memory m = cpp_frame (cpp_live_off [i]);
         { int r = rax; a_lea (r, m); } rt_arg ();
         desc_arg (cpp_live_desc [i]);
         rt_finish ("cm_drop", 2);
         continue;
      }
      cpp_live_off [keep] = cpp_live_off [i];
      cpp_live_cls [keep] = cpp_live_cls [i];
      cpp_live_desc [keep] = cpp_live_desc [i];
      keep ++;
   }
   while (cpp_live_off.size () > keep)
   {
      cpp_live_off.pop ();
      cpp_live_cls.pop ();
      cpp_live_desc.pop ();
   }
}

/* pocet osmibajtu trivialniho objektu (ABI: v registrech do 16 bajtu); real - polozky double */
int AsmModule::cpp_eightbytes (CmmClass * cls, bool & real)
{
   cls = complete_class (cls);
   long size = cpp_class_bytes (cls);
   real = false;
   bool any = false;
   bool all_real = true;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f))
            {
               any = true;
               if (! is_real_type (f->item_type)) all_real = false;
            }
   real = any && all_real;
   if (size > 16) fail ("C++ object larger than 16 bytes passed by value is not supported (asm): " + cls->item_name);
   return size > 8 ? 2 : 1;
}

/* hodnota argumentu na zasobnik; kinds: 0 registr celych cisel, 1 xmm */
void AsmModule::cpp_push_value (CppNode * n, int avail, Sequence <int> & kinds)
{
   if (n->by_value && n->ptype.cls != nullptr && is_cpp_class (n->ptype.cls))
   {
      // trivialni objekt hodnotou: osmibajty z adresy objektu
      cpp_exec (n, avail);
      bool real = false;
      int nb = cpp_eightbytes (n->ptype.cls, real);
      a_mov_rr (r11, rax);
      for (int k = 0; k < nb; k++)
      {
         Memory m = mem_reg (r11);
         m.offset = 8 * k;
         a_load (rax, m);
         a_push (rax); depth ++;
         kinds.add (real ? 1 : 0);
      }
      return;
   }
   cpp_exec (n, avail);
   bool real = false;
   if (n->kind == CN_VALUE)
   {
      if (n->ptype.kind == T_REAL && n->ptype.ptr == 0 && ! n->ptype.ref) real = true;
      else if (n->ptype.kind == T_VOID && n->ptype.ptr == 0 && n->expr != nullptr && is_real_type (n->expr->item_type))
         real = true;   // ... (printf ("%g", x))
   }
   a_push (rax); depth ++;
   kinds.add (real ? 1 : 0);
}

/* volani: self_off - this je docasny objekt / promenna v ramci (konstruktor), jinak n->self;
   into_off - vysledek-objekt do promenne v ramci (T x = f ()) */
static long cpp_none_off = 1;   // zadne misto (posuny v ramci jsou zaporne)

void AsmModule::cpp_call_node (CppNode * n, long self_off, int avail)
{
   Sequence <int> kinds;
   long sret_off = cpp_none_off;
   bool sret = n->kind == CN_CALL && n->res == CR_SRET;
   if (sret)
   {
      sret_off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
      Memory m = cpp_frame (sret_off);
      a_lea (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   if (self_off != cpp_none_off)
   {
      Memory m = cpp_frame (self_off);
      a_lea (rax, m);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   else if (n->self != nullptr)
   {
      cpp_exec (n->self, avail);
      a_push (rax); depth ++;
      kinds.add (0);
   }
   for (int i = 0; i < n->args.size (); i++)
      cpp_push_value (n->args [i], avail, kinds);

   int nxmm = 0;
   int drop = cpp_load_args (kinds, nxmm);   // registry, argumenty na zasobniku, zarovnani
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
      if (n->cls != nullptr) copy_object (rdi, rsi, cpp_class_bytes (n->cls), r11);
      a_mov_rr (rax, rdi);
   }
   else
      a_call_extern (n->symbol);
   a_op_ri (OP_ADD, rsp, 8 * drop);
   depth -= drop;

   if (n->kind == CN_CTOR) return;
   switch (n->res)
   {
      case CR_VOID:
         break;
      case CR_INT:
         if (n->func != nullptr) fit_int (rax, result_type (n->func), true);
         break;
      case CR_REAL:
         a_movq_rx (rax, 0);
         break;
      case CR_REF:
         if (! cpp_is_object (n->rtype) && n->func != nullptr)
         {
            // reference na skalar / ukazatel: hodnota (result_type - ukazatel na typ)
            CmmType * rt = result_type (n->func);
            CmmType * vt = rt != nullptr && rt->toPointerDeclarator () != nullptr ? rt->toPointerDeclarator ()->type_from : nullptr;
            if (vt != nullptr) { Memory m = mem_reg (rax); load (rax, m, vt); }
         }
         break;
      case CR_TRIVIAL:
      {
         long off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
         bool real = false;
         int nb = cpp_eightbytes (n->cls, real);
         Memory m = cpp_frame (off);
         if (real) a_movq_rx (rax, 0);
         a_store (m, rax);
         if (nb > 1)
         {
            Memory m2 = cpp_frame (off + 8);
            if (real) a_movq_rx (rdx, 1);
            a_store (m2, rdx);
         }
         a_lea (rax, m);
         break;
      }
      case CR_SRET:
      {
         Memory m = cpp_frame (sret_off);
         a_lea (rax, m);
         if (n->offset == 0 || n->offset > 0)   // docasny objekt (ne promenna): destruktor na konci vyrazu
         {
            cpp_live_off.add (sret_off);
            cpp_live_cls.add (n->cls);
            cpp_live_desc.add (0);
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
      if (kinds [i] == 1 && nxmm < 8) regs.add (100 + nxmm ++);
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
      if (regs [i] >= 100) { a_load (r11, src); a_movq_xr (regs [i] - 100, r11); }
      else if (regs [i] >= 0) a_load (regs [i], src);
   }
   return n + below;
}

int AsmModule::cpp_thunk_label (string name)
{
   if (! cpp_thunk_labels.contains (name))
      cpp_thunk_labels [name] = named_label (name, true);
   return cpp_thunk_labels [name];
}

/* vykonani uzlu planu, vysledek v rax (objekt: adresa) */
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
            a_op_ri (OP_ADD, rax, n->offset);
            a_bind (skip);
         }
         break;
      }
      case CN_ADDR:
         count_expr (n->expr);
         gen_addr (n->expr, rax, all);
         if (n->offset > 0) a_op_ri (OP_ADD, rax, n->offset);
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
         if (n->symbol == "")
         {
            // trivialni kopie z adresy argumentu
            cpp_exec (n->args [0], avail);
            a_mov_rr (rsi, rax);
            Memory m = cpp_frame (off);
            a_lea (rdi, m);
            copy_object (rdi, rsi, cpp_class_bytes (n->cls), r11);
         }
         else
            cpp_call_node (n, off, avail);
         if (n->offset == 0 || n->offset > 0)
            if (cpp_dtor (n->cls) != nullptr)
            {
               cpp_live_off.add (off);
               cpp_live_cls.add (n->cls);
               cpp_live_desc.add (0);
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
   CmmExpr * value = simple_init (decl);
   if (value != nullptr) count_expr (value);
   int mark = cpp_full_begin ();
   CppNode * plan = cpp_plan_init (cls, value, cons);
   plan->offset = off;              // cil: promenna (konstruktor, sret, trivialni vysledek)
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);
   if (cpp_dtor (cls) != nullptr)
   {
      DtorVar dv;
      dv.loc.mem = vm;
      dv.type = decl->item_type;
      dtor_vars.add (dv);
   }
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
   long tmp = cpp_alloc_temp (cls);
   CppNode * plan = cpp_plan_init (cls, value, cons);
   plan->offset = tmp;
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);
   Memory src = cpp_frame (tmp);
   a_lea (rsi, src);
   lea_loc (rdi, loc);
   copy_object (rdi, rsi, cpp_class_bytes (cls), r11);
}

/* argument funkce C-- pro parametr tridy C++ hodnotou (copy_cls): docasny objekt
   (vysledek volani) primo, jinak kopie kopirovacim konstruktorem do docasneho objektu
   (rusi volajici na konci vyrazu, volany parametr nerusi) */
void AsmModule::cpp_arg_addr (CmmExpr * arg, CmmClass * copy_cls, int r, int avail)
{
   if (copy_cls == nullptr || cpp_is_cpp_expr (arg))
   {
      gen_addr (arg, r, avail);
      return;
   }
   CppNode * n = new CppNode;
   n->kind = CN_CTOR;
   n->symbol = cpp_nontrivial (copy_cls) ? attr_value (copy_cls->attr, "copy") : "";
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
   CmmName * name = n->type1->type_spec->toName ();
   CmmClass * cls = name != nullptr ? complete_class (convClass (name->item_decl)) : nullptr;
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
   a_call_extern (plan->symbol);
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

   Trida C-- odvozena od tridy C++ (class B : public QPushButton):
   objekt baze C++ na zacatku, konstruktor baze C++, vlastni kopie vtable baze
   (prepsane metody, D1 / D0), destruktor C-- konci destruktorem baze (D1)

   ====================================================================== */

/* misto pro docasne objekty v argumentech konstruktoru baze C++ a polozek */
long AsmModule::cpp_ctor_init_bytes (CmmSimpleDecl * pdecl, CmmClass * cls)
{
   CmmClass * base = cpp_base_class_common (cls);
   if (base == nullptr || pdecl == nullptr) return 0;
   CmmConstructorDecl * c = pdecl->toConstructorDecl ();
   if (c == nullptr || c->ctor_init == nullptr) return 0;
   long total = 0;
   for (CmmMemberInitializer * m = c->ctor_init->first; m != nullptr; m = m->next)
      if (m->simp_name != nullptr && m->simp_name->id == base->item_name)
      {
         Sequence <CmmExpr *> args;
         if (m->params != nullptr)
            for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ())
                  args.add (x);
         total = total + cpp_plan_temp_bytes (cpp_plan_ctor (base, args));
      }
   return total;
}

/* data: kopie skupiny tabulek baze (vtable_bytes) a priznak inicializace */
static int cpp_vt_counter = 0;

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

   /* vlastni kopie vtable (pri prvnim konstruktoru) */
   string vt = cpp_class_attr (base, "vtable");
   string bytes_text = cpp_class_attr (base, "vtable_bytes");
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
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
      {
         if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
         CmmSimpleDecl * f = cpp_overridden (base, m);
         if (f == nullptr) continue;
         CppType rt = cpp_result_type (m);
         if (cpp_is_object (rt) && ! rt.ref && rt.ptr == 0 && cpp_nontrivial (rt.cls))
            fail ("Override of " + m->item_name + " with object result is not supported (C++ class " + base->item_name + ")");
         Memory ml; ml.base = NO_REG; ml.label = method_label (cls, m);
         a_lea (rax, ml);
         Memory slot = table;
         slot.offset = 8 * (cpp_vindex (f) + 2);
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
   CmmClass * base = cpp_base_class_common (cls);
   if (cpp_class_attr (base, "dtor_vindex") == "") return;
   bool save = func_local;
   func_local = true;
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
bool AsmModule::cpp_return (CmmExpr * e)
{
   if (cpp_classes.size () == 0 || cur_ref) return false;
   CmmClass * rc = class_of_type (cur_result);
   if (rc == nullptr || ! is_cpp_class (rc)) return false;
   rc = complete_class (rc);
   count_expr (e);
   int mark = cpp_full_begin ();
   long tmp = cpp_alloc_temp (rc);
   Sequence <CmmExpr *> none;
   CppNode * plan = cpp_plan_init (rc, e, none);
   plan->offset = tmp;
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);
   Memory src = cpp_frame (tmp);
   if (cpp_nontrivial (rc))
   {
      if (ret_var == nullptr) fail ("Internal error: missing result place (asm)");
      a_lea (rsi, src);
      Memory rm = var_mem (ret_var);
      a_load (rdi, rm);
      copy_object (rdi, rsi, cpp_class_bytes (rc), r11);
      a_mov_rr (rax, rdi);
   }
   else
   {
      bool real = false;
      int nb = cpp_eightbytes (rc, real);
      if (nb > 1) fail ("Function result of 16-byte C++ class is not supported (asm): " + rc->item_name);
      a_load (rax, src);
      if (real) a_movq_xr (0, rax);
   }
   if (dtor_vars.size () > 0)
   {
      a_mov_rr (r13, rax);
      emit_dtors (0);
      a_mov_rr (rax, r13);
   }
   a_jmp (ret_label);
   return true;
}
