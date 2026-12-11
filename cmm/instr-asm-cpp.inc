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
         total = total + cpp_class_bytes (cpp_stat_result) +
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
   CmmExpr * e = b->toExpr ();
   long n = 0;
   if (cond && e != nullptr && (e->kind == callExpr || e->kind == newExpr))
   {
      n = 1;
      if (CmmCallExpr * call = e->toCallExpr ())
         if (call->param_list != nullptr)
            for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) n ++;
   }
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
   cpp_live_desc.add (desc);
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
      if (cpp_live_desc [i] != 0)
      {
         // vysledek volani (objekt C--), ktery se nepresunul: cm_drop
         { int r = rax; a_lea (r, m); } rt_arg ();
         desc_arg (cpp_live_desc [i]);
         rt_finish ("cm_drop", 2);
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
      cpp_live_desc.pop ();
      cpp_live_flag.pop ();
   }
}

/* konec deklarace: jen nepresunute vysledky volani s popisem cm_Type (objekty C--)
   - cm_drop; docasne objekty C++ zustanou (rusi je cpp_local) */
void AsmModule::cpp_full_end_desc (int mark)
{
   int keep = mark;
   for (int i = mark; i < cpp_live_off.size (); i++)
   {
      if (cpp_live_desc [i] != 0)
      {
         if (cpp_live_flag [i] != 0)
            fail ("Conditional object result in a declaration is not supported (asm)");
         Memory m = cpp_frame (cpp_live_off [i]);
         { int r = rax; a_lea (r, m); } rt_arg ();
         desc_arg (cpp_live_desc [i]);
         rt_finish ("cm_drop", 2);
         continue;
      }
      cpp_live_off [keep] = cpp_live_off [i];
      cpp_live_cls [keep] = cpp_live_cls [i];
      cpp_live_desc [keep] = cpp_live_desc [i];
      cpp_live_flag [keep] = cpp_live_flag [i];
      keep ++;
   }
   while (cpp_live_off.size () > keep)
   {
      cpp_live_off.pop ();
      cpp_live_cls.pop ();
      cpp_live_desc.pop ();
      cpp_live_flag.pop ();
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
   bool flags = n->kind == CN_CALL && n->res == CR_FLAGS;
   bool sret = (n->kind == CN_CALL && n->res == CR_SRET) || flags;
   if (sret)
   {
      if (flags) sret_off = cpp_alloc_bytes (8);
      else sret_off = n->offset != 0 && n->offset < 0 ? n->offset : cpp_alloc_temp (n->cls);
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
      // (no argument: an object of a class without constructors - nothing to do)
      if (n->cls != nullptr && n->args.size () > 0) copy_object (rdi, rsi, cpp_class_bytes (n->cls), r11);
      a_mov_rr (rax, rdi);
   }
   else
      cpp_call_symbol (n->symbol);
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
         a_movq_rx (rax, 0);
         break;
      case CR_REF:
         if (! n->keep_addr && ! cpp_is_object (n->rtype) && n->func != nullptr)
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
         if (n->spill)
         {
            Memory sm = cpp_frame (cpp_alloc_bytes (8));
            a_store (sm, rax);
            a_lea (rax, sm);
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
            copy_object (rdi, rsi, cpp_class_bytes (n->cls), r11);
         }
         else
            cpp_call_node (n, off, avail);
         if (n->offset == 0 || n->offset > 0)
            if (cpp_dtor (n->cls) != nullptr)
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
   CmmExpr * value = simple_init (decl);
   if (value != nullptr) count_expr (value);
   int mark = cpp_full_begin ();
   CppNode * plan = cpp_plan_init (cls, value, cons);
   plan->offset = off;              // cil: promenna (konstruktor, sret, trivialni vysledek)
   cpp_exec (plan, ALL_REGS);
   cpp_full_end (mark, false);   // destruktor (D1): CmmDestroyStat (lower-lifetime.cc)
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
   (rusi volajici na konci vyrazu, volany parametr nerusi) - jako cpp_user_arg v c2c-cpp.cc */
void AsmModule::cpp_arg_addr (CmmExpr * arg, CmmClass * copy_cls, int r, int avail)
{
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
   cpp_call_symbol (plan->symbol);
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
         // vysledek objektem netrivialni tridy (QVariant inputMethodQuery): metoda C-- ma skryty
         // ukazatel na vysledek jako prvni argument pred this - stejne jako sret ABI Itanium
         Memory ml; ml.base = NO_REG; ml.label = method_label (cls, m);
         a_lea (rax, ml);
         Memory slot = table;
         slot.offset = 8 * (cpp_vindex (f) + 2);
         a_store (slot, rax);
      }
   // sekundarni baze (QPaintDevice): polozky od adresniho bodu jeji tabulky, mezifunkce s posunem this
   Sequence <CmmClass *> sc;
   Sequence <int> so;
   Sequence <int> sp;
   cpp_secondary_vptrs (base, sc, so, sp);
   for (int k = 0; k < sc.size (); k++)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
         {
            if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
            CmmSimpleDecl * f = cpp_overridden (sc [k], m);
            if (f == nullptr) continue;
            Memory ml; ml.base = NO_REG;
            ml.label = cpp_thunk_label (cls->item_name + "_cm_b" + IntToStr (so [k]) + "_" + m->item_name);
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
   CmmClass * base = cpp_base_class_common (cls);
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
            CppType rt = cpp_result_type (m);
            bool sret = cpp_is_object (rt) && ! rt.ref && cpp_nontrivial (rt.cls);   // this az v rsi
            int l = cpp_thunk_label (cls->item_name + "_cm_b" + IntToStr (so [k]) + "_" + m->item_name);
            a_func_begin (l, label_text [l]);
            a_op_ri (OP_SUB, sret ? rsi : rdi, so [k]);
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
   if (cleanup != nullptr && cleanup->first != nullptr)
   {
      a_mov_rr (r13, rax);
      run_cleanup (cleanup);   // CmmReturnCleanStat (lower-lifetime.cc)
      a_mov_rr (rax, r13);
   }
   a_jmp (ret_label);
   return true;
}

/* ---- constructors and destructors of library classes defined in the main file (--lib-headers) ---- */

/* arguments of the initializer "name (args)" of a constructor */
void AsmModule::lib_init_args (CmmCtorInitializer * init, string name, Sequence <CmmExpr *> & args, bool & found)
{
   found = false;
   if (init == nullptr) return;
   for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
      if (m->simp_name != nullptr && m->simp_name->id == name)
      {
         found = true;
         if (m->params != nullptr)
            for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ())
                  args.add (x);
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
   a_lea_extern (rcx, vt);
   a_op_ri (OP_ADD, rcx, 16);
   Memory m = mem_reg (rax);
   a_store (m, rcx);
   Sequence <CmmClass *> sc;
   Sequence <int> so;
   Sequence <int> sp;
   cpp_lib_secondary_vptrs (cls, sc, so, sp);
   for (int k = 0; k < sc.size (); k ++)
   {
      a_lea_extern (rcx, vt);
      a_op_ri (OP_ADD, rcx, sp [k]);
      Memory sm = mem_reg (rax);
      sm.offset = so [k];
      a_store (sm, rcx);
   }
}

/* symbol with another kind of a constructor or destructor: _ZN1TC1Ei => _ZN1TC2Ei */
static string lib_special_variant (string sym, string from, string to)
{
   size_t pos = sym.find (from + "E");
   if (pos == string::npos) return "";
   return sym.substr (0, pos) + to + sym.substr (pos + from.length ());
}

void AsmModule::code_lib_ctor (CmmClass * cls, CmmSimpleDecl * defn, string sym)
{
   LibLayout * layout = cpp_lib_layout (cls);
   CmmCtorInitializer * init = nullptr;
   if (CmmConstructorDecl * c = defn->toConstructorDecl ()) init = c->ctor_init;
   string sym2 = lib_special_variant (sym, "C1", "C2");
   if (sym2 == "") fail ("Constructor of " + cls->item_name + ": unexpected symbol " + sym);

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
      lib_init_args (init, layout->bases.get (i)->item_name, args, found);
      if (found) extra = extra + cpp_plan_temp_bytes (cpp_plan_ctor (layout->bases.get (i), args));
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
         {
            Sequence <CmmExpr *> args;
            bool found = false;
            lib_init_args (init, field->item_name, args, found);
            CmmClass * fc = class_of_type (field->item_type);
            if (found && fc != nullptr && is_cpp_class (fc) && copy_init_field (field, init) == nullptr)
               extra = extra + cpp_plan_temp_bytes (cpp_plan_ctor (fc, args));
         }
   cpp_temp_base -= extra;
   cpp_temp_size += extra;
   frame_size = (frame_size + extra + 15) / 16 * 16;

   cur_result = nullptr;
   cur_ref = false;
   flags_result = false;
   func_local = false;
   func_weak = false;
   int l1 = named_label (sym, true);
   int l2 = named_label (sym2, true);
   lib_symbol_labels.store (sym, l1);
   lib_symbol_labels.store (sym2, l2);
   a_func_begin (l1, label_text [l1]);   // the complete object constructor: the same code
   a_jmp (l2);
   func_prologue (l2, label_text [l2]);
   store_params (params, true);
   ret_label = new_label ();

   /* bases, in the order of the class */
   for (int i = 0; i < layout->bases.size (); i ++)
   {
      CmmClass * base = complete_class (layout->bases.get (i));
      Sequence <CmmExpr *> args;
      bool found = false;
      lib_init_args (init, base->item_name, args, found);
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
            lib_init_args (init, field->item_name, args, found);
            CmmExpr * lim = nullptr;
            CmmClass * fc = class_of_type (field->item_type);
            bool object = fc != nullptr && ! is_ref_decl (field);
            if (! found && ! (object && cpp_needs_default_ctor (fc)))
            {
               if (! found && class_of_array (field->item_type, lim) != nullptr &&
                   cpp_needs_default_ctor (class_of_array (field->item_type, lim)))
                  fail ("Constructor of " + cls->item_name + ": array of objects " + field->item_name + " is not supported (asm)");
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
            else if (object && copy_init_field (field, init) != nullptr)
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
               store (m, rax, field->item_type);
            }
            else if (args.size () == 0 && ! is_aggregate (field->item_type))
            {
               // x () - value initialization of a scalar
               a_mov_ri (rax, 0);
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               store (m, rax, field->item_type);
            }
            else
               fail ("Constructor of " + cls->item_name + ": unsupported initialization of " + field->item_name);
         }

   if (defn->body != nullptr) code_stat (defn->body);
   a_bind (ret_label);
   func_epilogue ();
   this_var = nullptr;
}

void AsmModule::code_lib_dtor (CmmClass * cls, CmmSimpleDecl * defn, string sym)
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
   func_weak = false;
   int l1 = named_label (sym, true);
   int l2 = named_label (sym2, true);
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
         if (class_of_array (field->item_type, lim) != nullptr && cpp_needs_dtor (class_of_array (field->item_type, lim)))
            fail ("Destructor of " + cls->item_name + ": array of objects " + field->item_name + " is not supported (asm)");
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
      int l0 = named_label (sym0, true);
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

