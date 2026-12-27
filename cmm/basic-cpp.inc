/* basic-cpp.inc - tridy C++ (Qt5) v interpretu basic.cc; vlozeno na konec basic.cc

   Rozhodnuti (vyber pretizeni, konverze, sret, vtable) dela spolecna cast cpp-common.cc
   - plan volani (CppNode), stejny jako pro instr-asm-cpp.inc a llvm-ir-cpp.inc;
   interpret ho vykona pres libffi:
     - funkce C++ podle symbolu (asm_extern_symbol - knihovny z --load), virtualni
       metoda z vtable objektu (vindex), typy argumentu a vysledku podle deklarace
       (int 4 bajty, bool 1 bajt, double, trivialni objekt hodnotou jako struktura),
     - netrivialni vysledek (QString) - skryty prvni argument (sret),
     - docasne objekty na halde (calloc), destruktor a free na konci celeho vyrazu
       (prikaz, inicializace, return, podminka - cpp_full_begin / cpp_full_end),
     - promenne trid C++: konstrukce primo do promenne (cpp_plan_init), destruktor na konci
       bloku / funkce / main (destruct); kopie (parametr hodnotou, return) kopirovacim
       konstruktorem (atribut copy), trivialni trida po bajtech,
     - new T (...) pro tridu C++: operator new (_Znwm, presna velikost - Qt objekt smaze
       operatorem delete), delete mazacim destruktorem D0 z vtable, jinak D1 + _ZdlPv;
       objekt tridy C-- (i odvozene od Qt) calloc / free (D0 z vtable vola free),
     - trida C-- odvozena od tridy Qt: objekt baze C++ na zacatku, konstruktor baze C++,
       vlastni kopie skupiny tabulek baze (vtable, vtable_bytes), v niz jsou prepsane metody
       a destruktory D1 / D0 uzavery libffi volajici interpret (callback v basic.cc). */

/* plan vyrazu s tridou C++ (volani, operator, prirazeni objektu); nullptr - neni C++ */
CppNode * Basic::cpp_plan_of (CmmExpr * e)
{
   CmmKind kind = e->kind;
   if (kind != callExpr && kind != assignExpr && cpp_kind_op (kind) == "") return nullptr;
   if (cpp_plans.contains (e)) return cpp_plans.get (e);
   CppNode * plan = nullptr;
   if (cpp_is_cpp_expr (e)) plan = cpp_plan_expr (e, false);
   cpp_plans.store (e, plan);
   return plan;
}

bool Basic::is_cpp_object (CmmType * type)
{
   if (type == nullptr || strip_type (type) == nullptr || strip_type (type)->toPointerDeclarator () != nullptr) return false;
   if (is_array_type (type)) return false;
   CmmClass * cls = class_of_type (type);
   return cls != nullptr && is_cpp_class (cls);
}

/* Qt metaobject bridge: a separate shared library, called through libffi so the
   compiler itself has no Qt dependency. A null result means "not handled here"
   and the caller continues through the original C++ libffi backend. */
void * Basic::qt_dispatch (BasicQtCall & call)
{
   void * fn = asm_extern_symbol ("bqt_dispatch");
   if (fn == nullptr) return nullptr;
   BasicQtCall * arg = & call;
   ffi_type * types [1] = { & ffi_type_pointer };
   void * values [1] = { & arg };
   ffi_cif cif;
   if (ffi_prep_cif (& cif, FFI_DEFAULT_ABI, 1, & ffi_type_pointer, types) != FFI_OK)
      fail ("libffi: cannot prepare the Qt metaobject call");
   void * result = nullptr;
   ffi_call (& cif, FFI_FN (fn), & result, values);
   return result;
}

static bool basic_qobject_class (CmmClass * cls)
{
   for (CmmClass * c = cls; c != nullptr; c = complete_class (base_class (c)))
      if (c->item_name == "QObject") return true;
   return false;
}

/* new QObject (...): QUiLoader first, then QMetaObject::newInstance and the
   small factory set in basicqt.cc. Only a default constructor or one QObject /
   QWidget parent is delegated; all other constructors keep the libffi path. */
char * Basic::cpp_qt_create (CppNode * n)
{
   if (n == nullptr || n->kind != CN_CTOR || n->cls == nullptr || n->args.size () > 1) return nullptr;
   if (! basic_qobject_class (n->cls)) return nullptr;
   if (n->args.size () == 1 && (n->args [0]->ptype.ptr == 0 || n->args [0]->ptype.cls == nullptr)) return nullptr;
   BasicQtCall call;
   memset (& call, 0, sizeof (call));
   call.operation = BQT_CREATE;
   call.class_name = n->cls->item_name.c_str ();
   if (n->args.size () == 1) call.object = (void *) cpp_exec (n->args [0], nullptr);
   return (char *) qt_dispatch (call);
}

static CmmSimpleDecl * basic_member_argument (CppNode * n)
{
   if (n == nullptr || n->kind != CN_VALUE || n->expr == nullptr) return nullptr;
   CmmExpr * e = strip_parens (n->expr);
   CmmAddrExpr * a = e != nullptr ? e->toAddrExpr () : nullptr;
   return a != nullptr && a->param != nullptr ? convSimpleDecl (a->param->item_decl) : nullptr;
}

/* QObject::connect (sender, &QtClass::signal, receiver, &CmmClass::method).
   The signal is resolved by QMetaMethod; CmmReceiver invokes a libffi closure
   of the interpreted method. */
value_t Basic::cpp_qt_connect (CppNode * n, bool & handled)
{
   handled = false;
   if (n == nullptr || n->kind != CN_CALL || n->func == nullptr || n->func->item_name != "connect" || n->args.size () < 4)
      return 0;
   CmmSimpleDecl * signal = basic_member_argument (n->args [1]);
   CmmSimpleDecl * slot = basic_member_argument (n->args [3]);
   if (signal == nullptr || slot == nullptr) return 0;
   CmmClass * slot_cls = member_class (slot);
   if (slot_cls == nullptr || is_cpp_class (slot_cls)) return 0;

   Sequence <CmmSimpleDecl *> params;
   bool varargs = false;
   param_list (slot, params, varargs);
   int callback_kind = -1;
   if (params.size () == 0) callback_kind = 0;
   else if (params.size () == 1)
   {
      CmmType * type = params [0]->item_type;
      CmmClass * cls = class_of_type (type);
      CmmSimpleType * simple = strip_type (type) != nullptr ? strip_type (type)->toSimpleType () : nullptr;
      int scalar_kind = ffi_kind (type);
      if (simple != nullptr && simple->a_bool) callback_kind = 3;
      else if (cls != nullptr && cls->item_name == "QString") callback_kind = 2;
      else if (scalar_kind == FK_INT32 || scalar_kind == FK_UINT32) callback_kind = 1;
   }
   if (callback_kind < 0) return 0;

   BasicQtCall call;
   memset (& call, 0, sizeof (call));
   call.operation = BQT_CONNECT;
   call.object = (void *) cpp_exec (n->args [0], nullptr);
   call.receiver = (void *) cpp_exec (n->args [2], nullptr);
   call.method_name = signal->item_name.c_str ();
   call.callback = cpp_method_closure (slot_cls, slot, slot, 0);
   call.callback_kind = callback_kind;
   if (qt_dispatch (call) == nullptr) return 0;
   handled = true;
   return n->cls != nullptr ? (value_t) cpp_temp (n->cls) : 1;
}

/* ---------------------------------------------------------------------- */

/* docasne objekty */

int Basic::cpp_full_begin ()
{
   return cpp_live.size ();
}

void Basic::cpp_full_end (int mark)
{
   while (cpp_live.size () > mark)
   {
      BasicTemp t = cpp_live.last ();
      cpp_live.pop ();
      if (t.cls != nullptr && is_cpp_class (t.cls)) cpp_dtor_at (t.cls, t.addr);   // objekt C++
      else if (t.type != nullptr && ! t.moved) destruct (t.addr, t.type);       // objekt C--, nepresunuty
      free (t.addr);
   }
}

/* docasne misto (objekt C-- typu type, nullptr - hodnota pro referenci): na konci
   celeho vyrazu destruktor (neni-li presunuty) a free */
void Basic::own_temp (char * p, CmmType * type)
{
   BasicTemp t;
   t.addr = p;
   t.cls = nullptr;
   t.type = type;
   t.moved = false;
   cpp_live.add (t);
}

/* objekt do neinicializovaneho mista dst: z docasneho objektu presun (bajty, bez kopie
   a destruktoru - jako vynechani kopie v C++), jinak kopie */
void Basic::move_or_copy (char * dst, char * src, CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && src != dst)
      for (int i = cpp_live.size () - 1; i >= 0; i--)
         if (cpp_live [i].addr == src && cpp_live [i].type != nullptr && ! cpp_live [i].moved &&
             class_of_type (cpp_live [i].type) == cls)
         {
            memmove (dst, src, class_size (cls));
            set_vptr (dst, cls);
            cpp_live [i].moved = true;
            return;
         }
   copy_value (dst, src, type);
}

/* docasny objekt tridy C++ (vynulovany) - zrusi se na konci celeho vyrazu */
char * Basic::cpp_temp (CmmClass * cls)
{
   cls = complete_class (cls);
   char * p = (char *) calloc (1, cpp_class_bytes (cls) + 16);
   BasicTemp t;
   t.addr = p;
   t.cls = cls;
   t.type = nullptr;
   t.moved = false;
   cpp_live.add (t);
   return p;
}

/* vysledek funkce C-- objektem (temp_object v return): docasny objekt volajiciho -
   trida C++ (destruktor C++), trida C-- (destruktor, neni-li presunuty) */
value_t Basic::cpp_own_result (CmmSimpleDecl * func, value_t r)
{
   CmmType * rt = func != nullptr ? decl_result_type (func) : nullptr;
   if (r == 0 || rt == nullptr || rt->toReferenceDeclarator () != nullptr) return r;
   if (is_cpp_object (rt))
   {
      BasicTemp t;
      t.addr = (char *) r;
      t.cls = complete_class (class_of_type (rt));
      t.type = nullptr;
      t.moved = false;
         cpp_live.add (t);
   }
   else if (is_object_type (rt))
      own_temp ((char *) r, rt);
   return r;
}

/* ---------------------------------------------------------------------- */

/* volani funkce C++ symbolem (bez planu): destruktor, kopirovaci konstruktor */
static void cpp_call_ptrs (string symbol, void * fn, int n, char * a0, char * a1)
{
   if (fn == nullptr) fn = asm_extern_symbol (symbol);
   if (fn == nullptr) error ("Unknown C++ function " + symbol + " (basic, --load?)");
   ffi_type * types [2];
   void * values [2];
   types [0] = &ffi_type_pointer;
   types [1] = &ffi_type_pointer;
   values [0] = &a0;
   values [1] = &a1;
   ffi_cif cif;
   if (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, n, &ffi_type_void, types) != FFI_OK)
      error ("libffi: cannot call " + symbol + " (basic)");
   ffi_call (&cif, FFI_FN (fn), nullptr, values);
}

/* operator new (vynulovana pamet) - objekt tridy C++ z new T (...) */
char * cpp_operator_new (long size)   // basic-impl.h
{
   void * fn = asm_extern_symbol ("_Znwm");
   if (fn == nullptr) error ("Unknown C++ function _Znwm (basic)");
   ffi_type * types [1];
   void * values [1];
   types [0] = &ffi_type_uint64;
   values [0] = &size;
   ffi_cif cif;
   if (ffi_prep_cif (&cif, FFI_DEFAULT_ABI, 1, &ffi_type_pointer, types) != FFI_OK)
      error ("libffi: cannot call _Znwm (basic)");
   char * p = nullptr;
   ffi_call (&cif, FFI_FN (fn), &p, values);
   memset (p, 0, size);
   return p;
}

/* destruktor objektu tridy C++ (D1, nevirtualne); trida bez destruktoru - baze */
void Basic::cpp_dtor_at (CmmClass * cls, char * obj)
{
   CmmSimpleDecl * dtor = cpp_dtor (cls);
   for (CmmClass * c = complete_class (base_class (cls)); c != nullptr && dtor == nullptr; c = complete_class (base_class (c)))
      dtor = cpp_dtor (c);
   string symbol = dtor != nullptr ? cpp_symbol (dtor) : string ("");
   void * fn = symbol != "" ? asm_extern_symbol (symbol) : nullptr;
   if (fn != nullptr) { cpp_call_ptrs (symbol, fn, 1, obj, nullptr); return; }

   BasicQtCall call;
   memset (& call, 0, sizeof (call));
   call.operation = BQT_DESTRUCT;
   call.class_name = cls->item_name.c_str ();
   call.object = obj;
   if (qt_dispatch (call) != nullptr) return;
   if (dtor != nullptr) fail ("Unknown C++ function " + symbol + " (--load?)");
}

/* kopie objektu tridy C++ do neinicializovaneho mista (kopirovaci konstruktor) */
void Basic::cpp_copy_object (char * dst, char * src, CmmClass * cls)
{
   cls = complete_class (cls);
   if (! cpp_nontrivial (cls))
   {
      memmove (dst, src, cpp_class_bytes (cls));
      return;
   }
   string copy = cpp_copy_symbol (cls, false);   // (a class of a library header: the symbol is computed)
   void * fn = copy != "" ? asm_extern_symbol (copy) : nullptr;
   if (fn != nullptr) { cpp_call_ptrs (copy, fn, 2, dst, src); return; }

   BasicQtCall call;
   memset (& call, 0, sizeof (call));
   call.operation = BQT_CONSTRUCT;
   call.class_name = cls->item_name.c_str ();
   call.object = dst;
   call.result = src;
   if (qt_dispatch (call) != nullptr) return;
   fail ("C++ class " + cls->item_name + " has no copy constructor");
}

/* T x = value;  T x (args);  T x; - objekt tridy C++ primo na adrese addr */
void Basic::cpp_init_object (char * addr, CmmClass * cls, CmmExpr * value, Sequence <CmmExpr *> & cons)
{
   int mark = cpp_full_begin ();
   CppNode * plan = cpp_plan_init (cls, value, cons);
   cpp_exec (plan, addr);
   cpp_full_end (mark);
}

/* delete p: mazaci destruktor D0 z vtable (i trida C-- odvozena od Qt), jinak D1 + free */
void Basic::cpp_delete_object (CmmClass * cls, char * obj)
{
   cls = complete_class (cls);
   string dtor = cpp_class_attr (cls, "dtor_vindex");
   long k = 0;
   bool ok = false;
   if (dtor != "") StrToLong (dtor, k, ok);
   if (ok)
   {
      void * * vt = nullptr;
      memcpy (&vt, obj, sizeof (void * *));
      cpp_call_ptrs ("D0", vt [k + 1], 1, obj, nullptr);
      return;
   }
   // a class found among the linked symbols (comp-foreign.cc): no index of the destructor in
   // the virtual table - the destructor of the class the object itself names
   if (cpp_class_attr (cls, "foreign") != "" || find_attr (cls->attr, "foreign") != nullptr)
   {
      char * whole = obj;
      void * fn = foreign_deleter (obj, whole);
      if (fn == nullptr) fail ("delete of an object of the class " + cls->item_name + ": its destructor is not among the linked symbols");
      cpp_call_ptrs ("D0", fn, 1, whole, nullptr);
      return;
   }
   cpp_dtor_at (cls, obj);
   cpp_call_ptrs ("_ZdlPv", nullptr, 1, obj, nullptr);   // operator delete
}

/* ---------------------------------------------------------------------- */

/* vykonani uzlu planu; target - misto pro objekt (konstruktor, vysledek objektem),
   jinak docasny objekt; raw_ref - vysledek reference jako adresa (addr_of) */
value_t Basic::cpp_exec (CppNode * n, char * target, bool raw_ref)
{
   switch (n->kind)
   {
      case CN_VALUE:
      {
         value_t v = eval (n->expr);
         CmmType * t = type_of (n->expr);
         if (n->ptype.kind == T_REAL && n->ptype.ptr == 0 && ! n->ptype.ref && ! is_real_type (t))
            v = d2v (to_double (v, t));
         if (n->offset > 0 && v != 0) v += n->offset;   // ukazatel na bazi
         return v;
      }
      case CN_ADDR:
         return (value_t) addr_of (n->expr) + n->offset;
      case CN_ZERO:
         if (n->cls != nullptr) return (value_t) cpp_temp (n->cls);
         return 0;
      case CN_CTOR:
      {
         char * p = target != nullptr ? target : cpp_temp (n->cls);
         if (n->symbol == "")
            memmove (p, (char *) cpp_exec (n->args [0], nullptr), cpp_class_bytes (n->cls));   // trivialni kopie
         else
            cpp_call (n, p, nullptr, false);
         return (value_t) p;
      }
      case CN_CALL:
         return cpp_call (n, nullptr, target, raw_ref);
   }
   return 0;
}

/* volani funkce C++ (CN_CALL, CN_CTOR - self je konstruovany objekt) pres libffi */
value_t Basic::cpp_call (CppNode * n, char * self, char * target, bool raw_ref)
{
   bool qt_handled = false;
   value_t qt_result = cpp_qt_connect (n, qt_handled);
   if (qt_handled) return qt_result;

   Sequence <CmmSimpleDecl *> params;
   if (n->func != nullptr) cpp_params (n->func, params);
   int count = n->args.size () + 2;
   ffi_type * * types = (ffi_type * *) calloc (count + 1, sizeof (ffi_type *));
   void * * values = (void * *) calloc (count + 1, sizeof (void *));
   value_t * slots = (value_t *) calloc (count + 1, sizeof (value_t));
   int k = 0;

   /* vysledek netrivialnim objektem: skryty prvni argument */
   bool sret = n->kind == CN_CALL && n->res == CR_SRET;
   char * result_obj = nullptr;
   if (sret)
   {
      result_obj = target != nullptr ? target : cpp_temp (n->cls);
      slots [k] = (value_t) result_obj;
      types [k] = &ffi_type_pointer;
      values [k] = &slots [k];
      k ++;
   }

   /* this */
   bool has_this = false;
   value_t this_value = 0;
   if (self != nullptr) { this_value = (value_t) self; has_this = true; }
   else if (n->self != nullptr) { this_value = cpp_exec (n->self, nullptr); has_this = true; }
   if (has_this)
   {
      slots [k] = this_value;
      types [k] = &ffi_type_pointer;
      values [k] = &slots [k];
      k ++;
   }

   /* argumenty */
   int fixed = k + params.size ();
   for (int i = 0; i < n->args.size (); i++)
   {
      CppNode * a = n->args [i];
      value_t v = cpp_exec (a, nullptr);
      if (a->by_value && a->ptype.cls != nullptr && is_cpp_class (a->ptype.cls))
      {
         types [k] = ffi_struct_type (a->ptype.cls);   // trivialni objekt hodnotou: z jeho adresy
         values [k] = (void *) v;
         k ++;
         continue;
      }
      int fk = FK_INT64;
      if (i < params.size ())
      {
         CppType pt = cpp_param_type (params [i]);
         fk = cpp_kind (pt, params [i]->item_type);
         if (fk == FK_STRUCT) fk = FK_PTR;
      }
      else if (a->kind == CN_VALUE && is_real_type (type_of (a->expr)))
         fk = FK_DOUBLE;   // ... (printf)
      else if (a->kind == CN_VALUE || a->kind == CN_ADDR || a->kind == CN_ZERO)
         fk = a->ptype.ptr > 0 || a->ptype.ref || a->kind == CN_ADDR ? FK_PTR : FK_INT64;
      else
         fk = FK_PTR;   // objekt (kopie, prirazeni): adresa
      if (a->kind == CN_VALUE)
      {
         CmmType * et = type_of (a->expr);
         bool real = is_real_type (et);
         if ((fk == FK_DOUBLE || fk == FK_FLOAT) && ! real) v = d2v (to_double (v, et));
         else if (fk != FK_DOUBLE && fk != FK_FLOAT && fk != FK_PTR && real) v = (value_t) v2d (v);
      }
      ffi_store_arg (fk, v, &slots [k]);
      types [k] = ffi_of_kind (fk, nullptr);
      values [k] = &slots [k];
      k ++;
   }

   /* trivialni kopie (x = y bez operatoru =) */
   if (n->kind == CN_CALL && n->symbol == "" && n->vindex < 0)
   {
      char * dst = (char *) this_value;
      if (n->cls != nullptr && k > 0) memmove (dst, (char *) slots [k - 1], cpp_class_bytes (n->cls));
      free (types); free (values); free (slots);
      return (value_t) dst;
   }

   /* adresa funkce: vtable (virtualni metoda), jinak symbol; chybejici symbol
      muze jeste obslouzit Qt metaobject nize */
   void * fn = nullptr;
   if (n->vindex >= 0)
   {
      void * * vt = nullptr;
      memcpy (&vt, (char *) this_value, sizeof (void * *));
      fn = vt [n->vindex];
   }
   else
      fn = asm_extern_symbol (n->symbol);

   /* druh vysledku */
   int rk = FK_VOID;
   CmmClass * rcls = nullptr;
   if (n->kind == CN_CALL)
      switch (n->res)
      {
         case CR_VOID: rk = FK_VOID; break;
         case CR_SRET: rk = FK_PTR; break;
         case CR_REF: rk = FK_PTR; break;
         case CR_TRIVIAL: rk = FK_STRUCT; rcls = n->cls; break;
         case CR_REAL:
         case CR_INT:
            if (n->func == nullptr) rk = FK_PTR;   // operator = (vysledek this)
            else rk = cpp_kind (n->rtype, decl_result_type (n->func));
            break;
      }

   char * rbuf = nullptr;
   char small [16];
   memset (small, 0, 16);
   if (rk == FK_STRUCT) rbuf = target != nullptr ? target : cpp_temp (rcls);
   else rbuf = small;

   /* Qt metaobject: value construction through QMetaType and invokable methods
      through QMetaObject. The argument values were already evaluated above;
      a method not present in the metaobject continues through libffi. */
   bool qt_called = false;
   CmmClass * call_cls = n->kind == CN_CTOR ? n->cls : (n->func != nullptr ? member_class (n->func) : nullptr);
   if (call_cls != nullptr && (n->kind == CN_CTOR ||
       (n->kind == CN_CALL && n->vindex < 0 && has_this && basic_qobject_class (call_cls))))
   {
      int arg_start = k - n->args.size ();
      void * * qargs = (void * *) calloc (n->args.size () + 1, sizeof (void *));
      for (int i = 0; i < n->args.size (); i++)
      {
         qargs [i] = values [arg_start + i];
         if (i < params.size ())
         {
            CppType pt = cpp_param_type (params [i]);
            if (pt.ref || (pt.kind == T_CLASS && pt.ptr == 0))
               qargs [i] = (void *) slots [arg_start + i];
         }
      }
      BasicQtCall call;
      memset (& call, 0, sizeof (call));
      call.class_name = call_cls->item_name.c_str ();
      call.object = (void *) this_value;
      call.result = rbuf;
      call.args = qargs;
      call.argc = n->args.size ();
      if (n->kind == CN_CTOR)
      {
         call.operation = BQT_CONSTRUCT;
         call.result = nullptr;   // for QMetaType: optional copy source, not the return value
         if (n->args.size () == 1 && params.size () == 1)
         {
            CppType pt = cpp_param_type (params [0]);
            if (pt.ptr > 0 && pt.base == "char")
               call.text = (const char *) slots [arg_start];
            else if (pt.kind == T_CLASS && pt.ptr == 0 && complete_class (pt.cls) == complete_class (n->cls))
               call.result = (void *) slots [arg_start];
         }
      }
      else
      {
         call.operation = BQT_INVOKE;
         call.method_name = n->func->item_name.c_str ();
      }
      qt_called = qt_dispatch (call) != nullptr;
      free (qargs);
   }

   if (! qt_called)
   {
      if (fn == nullptr) fail ("Unknown C++ function " + n->symbol + " (--load?)");
      ffi_cif cif;
      ffi_status status;
      if (n->varargs)
         status = ffi_prep_cif_var (&cif, FFI_DEFAULT_ABI, fixed, k, ffi_of_kind (rk, rcls), types);
      else
         status = ffi_prep_cif (&cif, FFI_DEFAULT_ABI, k, ffi_of_kind (rk, rcls), types);
      if (status != FFI_OK) fail ("libffi: cannot call " + n->symbol);
      ffi_call (&cif, FFI_FN (fn), rk == FK_VOID ? nullptr : rbuf, values);
   }
   free (types);
   free (values);
   free (slots);

   if (n->kind == CN_CTOR) return (value_t) self;
   switch (n->res)
   {
      case CR_VOID: return 0;
      case CR_SRET: return (value_t) result_obj;
      case CR_TRIVIAL: return (value_t) rbuf;
      case CR_REF:
      {
         value_t p = ffi_load (FK_PTR, rbuf);
         if (raw_ref || cpp_is_object (n->rtype) || n->func == nullptr) return p;
         // reference na skalar / ukazatel: hodnota
         CppType vt = n->rtype;
         vt.ref = false;
         CmmType * rt = decl_result_type (n->func);
         if (rt != nullptr && rt->toReferenceDeclarator () != nullptr) rt = rt->toReferenceDeclarator ()->type_from;
         return ffi_load (cpp_kind (vt, rt), (void *) p);
      }
      default: break;
   }
   return ffi_load (rk, rbuf);
}

/* ======================================================================

   Trida C-- odvozena od tridy C++ (class B : public QPushButton)

   ====================================================================== */

/* po konstruktoru baze C++: vptr na vlastni kopii tabulek baze (pri prvnim objektu
   tridy zkopirovana, prepsane metody a destruktory D1 / D0 nahrazeny uzavery) */
void Basic::cpp_derived_vtable (CmmClass * cls, char * obj)
{
   CmmClass * base = cpp_base_class_common (cls);
   if (! cpp_vtables.contains (cls))
   {
      string vt = cpp_class_attr (base, "vtable");
      string bytes_text = cpp_class_attr (base, "vtable_bytes");
      if (vt == "" || bytes_text == "")
         fail ("C++ base class " + base->item_name + " of " + cls->item_name + " is not polymorphic (no vtable)");
      long bytes = 0;
      bool ok = false;
      StrToLong (bytes_text, bytes, ok);
      void * src = asm_extern_symbol (vt);
      if (src == nullptr) fail ("Unknown vtable " + vt + " (--load?)");
      char * table = (char *) calloc (1, bytes + 8);
      memcpy (table, src, bytes);

      /* prepsane virtualni metody (polozka i tabulky = vptr [i - 2]) */
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
         {
            if (! m->is_function || is_ctor_decl (m) || is_dtor_decl (m) || is_static_decl (m)) continue;
            CmmSimpleDecl * f = cpp_overridden (base, m);
            if (f == nullptr) continue;
            void * code = cpp_method_closure (cls, m, f, 0);
            memcpy (table + 8 * (cpp_vindex (f) + 2), &code, sizeof (void *));
         }

      /* sekundarni baze (QPaintDevice::metric): polozky od adresniho bodu jeji tabulky,
         uzaver posune this z podobjektu baze na zacatek objektu */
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
               void * code = cpp_method_closure (cls, m, f, so [k]);
               memcpy (table + sp [k] + 8 * cpp_vindex (f), &code, sizeof (void *));
            }

      /* destruktory: D1 (uplny objekt), D0 (mazaci) */
      string dtor = cpp_class_attr (base, "dtor_vindex");
      long d = 0;
      bool dok = false;
      if (dtor != "") StrToLong (dtor, d, dok);
      if (dok)
         for (int j = 0; j < 2; j++)
         {
            BasicClosure * c = new BasicClosure;
            c->sret = false;
            c->adjust = 0;
            c->kind = j == 0 ? BC_D1 : BC_D0;
            c->func = nullptr;
            c->method = nullptr;
            c->cls = cls;
            Sequence <int> none;
            Sequence <CmmClass *> no_classes;
            void * code = make_closure (c, none, no_classes, FK_VOID, nullptr);
            memcpy (table + 8 * (d + 2 + j), &code, sizeof (void *));
         }
      cpp_vtables.store (cls, table);
   }
   char * vptr = cpp_vtables.get (cls) + 16;
   memcpy (obj, &vptr, sizeof (char *));
   Sequence <CmmClass *> sc;   // vptr sekundarnich bazi (konstruktor baze je nastavil na puvodni skupinu)
   Sequence <int> so;
   Sequence <int> sp;
   cpp_secondary_vptrs (base, sc, so, sp);
   for (int k = 0; k < sc.size (); k++)
   {
      char * sv = cpp_vtables.get (cls) + sp [k];
      memcpy (obj + so [k], &sv, sizeof (char *));
   }
}

/* uzaver prepsane metody m (prepisuje f tridy C++) pro tabulku; adjust - posun podobjektu
   sekundarni baze (this z Qt ukazuje na nej) */
void * Basic::cpp_method_closure (CmmClass * cls, CmmSimpleDecl * m, CmmSimpleDecl * f, int adjust)
{
   CppType rt = cpp_result_type (f);
   int rk = cpp_kind (rt, decl_result_type (f));
   BasicClosure * c = new BasicClosure;
   // vysledek objekt netrivialni tridy (QVariant inputMethodQuery): sret
   c->sret = cpp_is_object (rt) && ! rt.ref && cpp_nontrivial (rt.cls);
   c->adjust = adjust;
   c->kind = BC_METHOD;
   c->func = nullptr;
   c->method = m;
   c->cls = cls;
   Sequence <CmmSimpleDecl *> fp;
   cpp_params (f, fp);
   Sequence <int> kinds;
   Sequence <CmmClass *> classes;
   for (int i = 0; i < fp.size (); i++)
   {
      CppType pt = cpp_param_type (fp [i]);
      int k = cpp_kind (pt, fp [i]->item_type);
      kinds.add (k);
      classes.add (k == FK_STRUCT ? complete_class (pt.cls) : nullptr);
   }
   return make_closure (c, kinds, classes, rk, rk == FK_STRUCT || c->sret ? complete_class (rt.cls) : nullptr);
}
