
/* grm: grammar.g -> gram_data.cpp */

#include "gram_data.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* GrmBasic */

GramLocation GrmBasic::getFirstLocation ()
{
    return location;
}

GrmBasic::~GrmBasic ()
{ }

GrmBasic::GrmBasic ():
   location ( NULL)
{ }

/* GrmBlock */

void GrmBlock::link_item (GrmAlternative * item, GrmAlternative * bef, GrmAlternative * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prev == NULL);
   assert (item->next == NULL);
   assert (item->up == NULL);


   item->prev = bef;
   item->next = aft;
   item->up = this;

   if (bef == NULL)
      this->first = item;
   else
      bef->next = item;

   if (aft == NULL)
      this->last = item;
   else
      aft->prev = item;
}

void GrmBlock::insertFirst (GrmAlternative * item)
{
   assert (this != NULL);
   link_item (item, NULL, first);
}

void GrmBlock::add (GrmAlternative * item)
{
   assert (this != NULL);
   link_item (item, last, NULL);
}

void GrmBlock::removeAll ()
{
   GrmAlternative * p = first;
   while (p != NULL)
   {
      GrmAlternative * t = p;
      p = p->next;
      t->remove ();
      delete t;
   }
   first = NULL;
   last = NULL;
}

GrmBlock::~GrmBlock ()
{
   if (additional != NULL)
       delete additional;
   removeAll ();
}

GrmBlock::GrmBlock ():
   additional (NULL),
   select_block (false),
   continue_block (false),
   block_link (NULL),
   first (NULL),
   last (NULL)
{ }

/* GrmAlternative */

void GrmAlternative::link_item (GrmAltItem * item, GrmAltItem * bef, GrmAltItem * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prev == NULL);
   assert (item->next == NULL);
   assert (item->up == NULL);


   item->prev = bef;
   item->next = aft;
   item->up = this;

   if (bef == NULL)
      this->first = item;
   else
      bef->next = item;

   if (aft == NULL)
      this->last = item;
   else
      aft->prev = item;
}

void GrmAlternative::insertFirst (GrmAltItem * item)
{
   assert (this != NULL);
   link_item (item, NULL, first);
}

void GrmAlternative::add (GrmAltItem * item)
{
   assert (this != NULL);
   link_item (item, last, NULL);
}

void GrmAlternative::removeAll ()
{
   GrmAltItem * p = first;
   while (p != NULL)
   {
      GrmAltItem * t = p;
      p = p->next;
      t->remove ();
      delete t;
   }
   first = NULL;
   last = NULL;
}

void GrmAlternative::insertBefore (GrmAlternative * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, prev, this);
}

void GrmAlternative::insertAfter (GrmAlternative * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, this, next);
}

void GrmAlternative::remove ()
{
   assert (this != NULL);
   assert (up != NULL);

   if (prev == NULL)
      up->first = next;
   else
      prev->next = next;

   if (next == NULL)
      up->last = prev;
   else
      next->prev = prev;

   prev = NULL;
   next = NULL;
   up = NULL;
}

GrmAlternative::~GrmAlternative ()
{
   if (up != NULL)
      remove ();
   removeAll ();
}

GrmAlternative::GrmAlternative ():
   directed (false),
   empty (false),
   silent (NULL),

   select_alt (false),
   select_nonterm (NULL),
   select_independent (false),
   select_ebnf (NULL),

   continue_alt (false),
   continue_nonterm (NULL),
   continue_new (NULL),
   continue_store (NULL),
   continue_ebnf (NULL),
   continue_assign (NULL),
   continue_link (NULL),

   specific_alt (false),
   specific_assign (NULL),
   specific_link (NULL),

   return_alt (false),

   level (0),
   local_cond (),
   loop_cond (),
   counter_cond (),
   assign_cond (),

   first (NULL),
   last (NULL),
   prev (NULL),
   next (NULL),
   up (NULL)
{ }

/* GrmAltItem */

void GrmAltItem::insertBefore (GrmAltItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, prev, this);
}

void GrmAltItem::insertAfter (GrmAltItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, this, next);
}

void GrmAltItem::remove ()
{
   assert (this != NULL);
   assert (up != NULL);

   if (prev == NULL)
      up->first = next;
   else
      prev->next = next;

   if (next == NULL)
      up->last = prev;
   else
      next->prev = prev;

   prev = NULL;
   next = NULL;
   up = NULL;
}

GrmAltItem::~GrmAltItem ()
{
   if (up != NULL)
      remove ();
}

GrmAltItem::GrmAltItem ():
   note_index (0),
   index_allocated (false),
   prev (NULL),
   next (NULL),
   up (NULL)
{ }

/* GrmNonterminal */

const int GrmNonterminal::name_loc_inx = 0;

GrmNonterminal::GrmNonterminal ():
   kind (anonymous_field),
   sequence_name (),
   temporary_variable (),
   field_label (),
   insert_label (),
   assign_label (),
   name (),
   rule_ref (NULL),
   item_link (NULL)
{ }

/* GrmTerminal */

GrmTerminal::GrmTerminal ():
   symbol_index (0),
   value ()
{ }


/* GrmCustom */

void GrmCustom::link_item (GrmCustomItem * item, GrmCustomItem * bef, GrmCustomItem * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prev == NULL);
   assert (item->next == NULL);
   assert (item->up == NULL);


   item->prev = bef;
   item->next = aft;
   item->up = this;

   if (bef == NULL)
      this->first = item;
   else
      bef->next = item;

   if (aft == NULL)
      this->last = item;
   else
      aft->prev = item;
}

void GrmCustom::insertFirst (GrmCustomItem * item)
{
   assert (this != NULL);
   link_item (item, NULL, first);
}

void GrmCustom::add (GrmCustomItem * item)
{
   assert (this != NULL);
   link_item (item, last, NULL);
}

void GrmCustom::removeAll ()
{
   GrmCustomItem * p = first;
   while (p != NULL)
   {
      GrmCustomItem * t = p;
      p = p->next;
      t->remove ();
      delete t;
   }
   first = NULL;
   last = NULL;
}

GrmCustom::~GrmCustom ()
{
   removeAll ();
}

GrmCustom::GrmCustom ():
   first (NULL),
   last (NULL)
{ }

/* GrmCustomItem */

void GrmCustomItem::insertBefore (GrmCustomItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, prev, this);
}

void GrmCustomItem::insertAfter (GrmCustomItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link_item (item, this, next);
}

void GrmCustomItem::remove ()
{
   assert (this != NULL);
   assert (up != NULL);

   if (prev == NULL)
      up->first = next;
   else
      prev->next = next;

   if (next == NULL)
      up->last = prev;
   else
      next->prev = prev;

   prev = NULL;
   next = NULL;
   up = NULL;
}

GrmCustomItem::~GrmCustomItem ()
{
   if (up != NULL)
      remove ();
}

GrmCustomItem::GrmCustomItem ():
   name (),
   prev (NULL),
   next (NULL),
   up (NULL)
{ }

/* GrmRule */

GrmRule::~GrmRule ()
{
   if (env != NULL)
      remove ();
}

GrmRule::GrmRule ():
   name (),
   mode (primitive_mode), // !?
   primitive_identifier (false),
   primitive_symbol (""),
   primitive_function (""),
   custom (NULL),
   store (NULL),
   block (NULL),

   hide_group (NULL),
   reuse_group (NULL),
   rewrite_group (NULL),
   subst_group (NULL),

   store_from (NULL),

   nonterm_index (0),
   symbol_set (NULL),
   evaluating (false),
   rule_class (NULL),
   store_name (),
   store_class (NULL),
   choose_compatible_type (false),

   choose_store (NULL),

   custom_send (false),
   custom_no_send (false),
   custom_internal_send (false),
   custom_open_close_send (false),

   prev (NULL),
   next (NULL),
   env (NULL)
{ }

/* GrmEbnf */

GrmEbnf::GrmEbnf ():
   block (NULL),
   mark (question_mark)
{ }

/* GrmSyntacticPredicate */

GrmSyntacticPredicate::GrmSyntacticPredicate ():
   block (NULL)
{ }

GrmSyntacticPredicate::~GrmSyntacticPredicate ()
{
   if (block != NULL)
      delete block;
}

/* GrmSemanticPredicate */

GrmSemanticPredicate::GrmSemanticPredicate ():
   name (),
   param_type (),
   no_params (false)
{ }

/* ---------------------------------------------------------------------- */

/* GrmAdditionalOption */

GrmAdditionalOption::GrmAdditionalOption ():
   name ()
{ }

/* GrmNewOption */

GrmNewOption::GrmNewOption ():
   type_name (),
   super_name (),
   new_class (NULL)
{ }

/* GrmStoreOption */

GrmStoreOption::GrmStoreOption ():
   name (),
   type (),
   from (),
   store_class (NULL)
{ }

/* GrmSilentOption */

GrmSilentOption::GrmSilentOption ()
{ }

/* GrmSetOption */

GrmSetOption::GrmSetOption ():
   name (),
   value ()
{ }

/* GrmIncOption */

GrmIncOption::GrmIncOption ():
   name ()
{ }

/* GrmInvokeOption */

GrmInvokeOption::GrmInvokeOption ():
   name ()
{ }

/* GrmExecuteOption */

GrmExecuteOption::GrmExecuteOption ():
   name (),
   no_params (false)
{ }

/* GrmRedudantOption */

GrmRedudantOption::GrmRedudantOption ()
{ }

/* GrmLocationOption */

GrmLocationOption::GrmLocationOption ():
   name ()
{ }

/* GrmStyleOption */

GrmStyleOption::GrmStyleOption ():
   style (space_style)
{ }

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
