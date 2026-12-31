
# cproduct.py

from __future__ import print_function

import os

if __name__ == "__main__" :
   import sys
   work_dir = os.path.abspath (sys.path [0])
   # podpurne moduly generatoru: grm/code (v projektu), jinak ../code (simple-view)
   code_dir = os.path.join (work_dir, "code")
   if os.path.isdir (code_dir) :
      sys.path.insert (1, code_dir)
   sys.path.insert (1, os.path.join (work_dir, "..", "code"))

from grammar import Grammar, Rule, Expression, Alternative, Ebnf, Nonterminal, Terminal, Directive, Assign, Style, New, Execute
from code_output import CodeOutput, pascal_fixup
from input import quoteString

# --------------------------------------------------------------------------

class CProduct (CodeOutput) :

   def enumItem (self, grammar, name) :
       if self.csharp or self.java :
          if name in grammar.enum_item_dict :
             return grammar.enum_item_dict [name] + "." + name
          else :
             return name
       elif self.rust :
          if name in grammar.enum_item_dict :
             return grammar.enum_item_dict [name] + "::" + name
          else :
             return name
       else :
          return name

   # -----------------------------------------------------------------------

   def subst (self, grammar, type_name) :
       if type_name in grammar.struct_dict :
          name = grammar.struct_dict [type_name].subst_name
          if name != "" :
             return name
       return type_name

   def rustTypeId (self, grammar, type_name) :
       # must match CParser.rustTypeId (same struct_list order)
       if not hasattr (self, "rust_type_ids") :
          self.rust_type_ids = { }
          for inx, type in enumerate (grammar.struct_list) :
              self.rust_type_ids [type.type_name] = inx + 1
       return self.rust_type_ids.get (type_name, 0)

   def composeStructures (self, grammar) :
       # The same composition as CParser.composeStructures (): every
       # subtype is folded into its root (CmmBasic). In the test framework
       # the parser has already run it on the shared grammar; the CLI
       # generates the product in a separate process, so run it here too.
       for type in grammar.struct_list :
           if type.subst_name != type.type_name :
              return # already composed
       # conv_list of the hierarchy root lists its subtypes (CParser.add_conv)
       for type in grammar.struct_list :
           if type.super_type != None :
              target = type
              while target.super_type != None :
                 target = target.super_type
              target.conv_list.append (type.type_name)
       for type in grammar.struct_list :
           for sub_type_name in type.conv_list :
               sub_type = grammar.struct_dict [sub_type_name]
               sub_type.subst_name = type.type_name
               sub_type.skip_decl = True
               for field in sub_type.field_list :
                   name = field.field_name
                   add = True
                   if name in type.fields :
                      if field.field_type == type.fields [name].field_type :
                         add = False
                      else :
                         if sub_type.tag_value != "" :
                            name = name + "_from_" + sub_type.tag_value
                         else :
                            name = name + "_from_" + sub_type.type_name
                   if add :
                      field.composed_name = name
                      type.fields [name] = field
                      type.field_list.append (field)

   def productType (self, grammar, type_name) :
       # Rust structures are composed into the base record (see
       # CParser.composeStructures); the product borrows it
       if self.rust :
          return "& " + self.subst (grammar, type_name)
       return self.pointer (type_name)

   def fieldName (self, name) :
       # escaped the same way as the field declaration (CParser: r#type)
       return self.identifier (name)

   def fieldItem (self, grammar, owner_type, name) :
       # Rust composes all subtypes into the base record; a field name may
       # exist in several subtypes under different types, so the composed
       # name (value_from_CmmInitializer, ...) must be resolved through
       # the declaring type
       if self.rust and owner_type != "" and grammar != None :
          type = grammar.struct_dict.get (owner_type, None)
          while type != None and name not in type.fields :
             type = type.super_type
          if type != None :
             return self.identifier (type.fields [name].composed_name)
       return self.identifier (name)

   def lastOwner (self) :
       rule = getattr (self, "last_rule", None)
       if self.rust and rule != None :
          return rule.rule_type
       return ""

   def borrowField (self, expr) :
       # an Option <Box <record>> field used as a function argument
       if self.rust :
          return expr + ".as_ref ().unwrap ()"
       return expr

   # -----------------------------------------------------------------------

   def conditionFromAlternative (self, grammar, alt, strict = False) :
       # strict (the last alternative, gram): a group that may be absent - ( ... )? or ( ... )* -
       # does not decide; for ( ';' ( cond )? ';' ( step )? ) there is no condition: plain else
       nested = [ ]
       for item in alt.items :
           if isinstance (item, Nonterminal) :
              if item.variable != "" :
                 return self.actual_object + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable) + self.unequal + self.null
              elif item.add :
                 return "inx < cnt"
           elif isinstance (item, Terminal) :
              if item.multiterminal_name != "" :
                 return self.actual_object + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable) + self.unequal + self.quote ("")
           elif isinstance (item, Ebnf) :
              # ( ';' ( <add> item )? )* - condition of the nested optional part
              cond = self.conditionFromExpression (grammar, item.expr)
              if cond == "inx < cnt" :
                 return cond
              if strict and item.mark in ('?', '*') :
                 continue
              # An optional group can contain several nested groups with flags
              # (declaration specifiers): all of them decide whether it is present.
              if cond not in ("", "false", "unknown") and cond not in nested :
                 nested.append (cond)
           elif isinstance (item, Assign) :
              value = item.value
              if value == "True" :
                 return self.actual_object + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable)
              elif value == "False" :
                 return self.log_not + " " + "param" + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable)
              else :
                 return self.actual_object + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable) + self.equal + self.enumItem (grammar, value)
       if len (nested) > 0 :
          if len (nested) > 1 :
             nested = [ self.pascal_paren (c) for c in nested ]
          return self.log_or.join (nested)
       # return "unknown"
       return "false"
       # grammar.error ("Cannot find condition")

   def pascal_paren (self, cond) :
       "Pascal: comparison joined by or / and in parentheses (they bind tighter than =, <>, <)"
       if self.pascal :
          return "(" + cond + ")"
       return cond

   def conditionFromExpression (self, grammar, expr) :
       parts = [ ]
       for alt in expr.alternatives :
           parts.append (self.conditionFromAlternative (grammar, alt))
       if len (parts) > 1 :
          parts = [ self.pascal_paren (c) for c in parts ]
       return self.log_or.join (parts)

   def conditionIsUnknown (self, cond) :
       # return (cond == "unknown")
       return False # !?

   def conditionIsLoop (self, grammar, expr) :
       result = False
       for alt in expr.alternatives :
           cond = self.conditionFromAlternative (grammar, alt)
           if cond == "inx < cnt" :
              result = True
       return result

   # -----------------------------------------------------------------------

   def productFromRules (self, grammar) :
       self.last_rule = None
       for rule in grammar.rules :
           self.setupGroup (grammar, rule)
       for rule in grammar.rules :
           if rule.hide_group == None :
              self.productFromRule (grammar, rule)

   def headerFromRule (self, rule) :
       # virtual: potomek (ToCpp, ToC, ...) prepisuje send_<pravidlo> pomoci override
       self.put_func ("send_" + rule.name, cls = self.class_name, virtual = True)
       self.put_param ("param", self.pointer (rule.rule_type))
       self.put_func_decl ()

   def productFromRule (self, grammar, rule) :
       grammar.updatePosition (rule)
       self.last_rule = rule

       if rule.rule_mode != "" :
          grammar.charLineNum = rule.src_line # !?
          grammar.charColNum = rule.src_column
          self.put_func ("send_" + rule.name, cls = self.class_name)
          self.put_param ("param", self.productType (grammar, rule.rule_type))
          self.put_func_body ()
          # jako gram: assert na vstupni parametr (ukazatel); dispatche ze
          # skupin (send_expr, send_artificial), multiterminaly (hodnotovy
          # param) a artificial (prazdne telo) asert nemaji
          if self.gram_compat and (self.cpp or self.c) :
             self.putLn ("assert (param != NULL);")
          if rule.add_used :
             if self.old_lists and self.cpp :
                # gram: seznam je intruzivni (first/next); polozky pridavaji
                # i pruchody snizovani, ktere plni first/next (ne items)
                elem = self.addElemType (rule)
                if elem == "" :
                   elem = "CmmItem"
                self.put_local (self.pointer (elem), "subitem",
                                "param" + self.arrow + self.fieldItem (grammar, rule.rule_type, "first"))
             else :
                self.put_local ("int", "inx", "0")
                self.put_local ("int", "cnt", self.vector_length ("param" + self.arrow + self.fieldItem (grammar, rule.rule_type, "items")))
          if rule.rule_mode == "select" :
             self.codeSelect (grammar, rule)
          else :
             self.productFromExpression (grammar, rule, rule.expr)
          self.put_func_end ()

   def productFromExpression (self, grammar, rule, expr, independent = False) :
       cnt = len (expr.alternatives)
       alternatives = expr.alternatives
       if cnt > 1 and not independent :
          # gram: the one alternative without a condition of its own parts - ( '=' ... )? ';'
          # of constructor_declaration - is the last one, the plain else (otherwise its
          # optional group decides, and T (); without = prints no ';')
          tails = [ alt for alt in alternatives
                    if self.conditionFromAlternative (grammar, alt, strict = True) in ("", "false", "unknown") ]
          if len (tails) == 1 :
             alternatives = [ alt for alt in alternatives if alt is not tails [0] ] + tails
       inx = 0
       for alt in alternatives :
           if cnt > 1 :
              cond = self.conditionFromAlternative (grammar, alt)
              # posledni alternativa bez podminky = tail (gram): plain else
              # (napr. for (init; cond; step) - druha forma cyklu for)
              if inx == len (alternatives) - 1 and not independent and \
                 (cond in ("", "false", "unknown") or self.conditionFromAlternative (grammar, alt, strict = True) in ("", "false", "unknown")) :
                 self.send ("else")
                 cond = ""
                 self.put_begin ()
                 self.productFromAlternative (grammar, rule, alt)
                 self.put_end ()
                 inx = inx + 1
                 continue
              if self.conditionIsUnknown (cond) :
                 if inx < len (alternatives) - 1 :
                    grammar.error ("Cannot find condition (rule: " + self.last_rule.name+ ")")
                 else :
                    self.send ("else")
              else :
                 if inx != 0 and not independent :
                    self.send ("else")
                 self.put_if ()
                 self.send (cond)
                 self.put_then ()
              self.put_begin ()
           self.productFromAlternative (grammar, rule, alt)
           if cnt > 1  or expr.continue_expr :
              self.put_end ()
           inx = inx + 1

   def productFromAlternative (self, grammar, rule, alt) :
       grammar.updatePosition (alt)
       for item in alt.items :
           self.productFromItem (grammar, rule, item)

   def productFromItem (self, grammar, rule, item) :
       if isinstance (item, Terminal) :
          self.productFromTerminal (grammar, item)
       elif isinstance (item, Nonterminal) :
          self.productFromNonterminal (grammar, item)
       elif isinstance (item, Ebnf) :
          self.productFromEbnf (grammar, rule, item)
       elif isinstance (item, Style) :
          self.productFromStyle (grammar, item)
       elif isinstance (item, Directive) :
          pass
       else :
          raise Exception ("Unknown alternative item")

   def productFromEbnf (self, grammar, rule, ebnf) :
       grammar.updatePosition (ebnf)
       block = False
       independent = False

       cond = self.conditionFromExpression (grammar, ebnf.expr)
       if self.old_lists and self.cpp and cond == "inx < cnt" :
          # intruzivni seznam (gram): prvky first/next, ne items [inx]
          cond = "subitem" + self.unequal + "NULL"
       if ebnf.mark == '?' and cond == "false" :
          # gram: a group without a field - ( ';' )? after the class - is always printed
          # (if (false) left out the ';' after a nested class of an instance of a template:
          # struct _Deque_impl_data { ... } struct _Deque_impl ... was read as one declaration)
          block = True
       elif ebnf.mark == '?' :
          self.put_if ()
          self.send (cond)
          self.put_then ()
          block = True
       if ebnf.mark == '*' or ebnf.mark == '+' :
          loop = self.conditionIsLoop (grammar, ebnf.expr)
          if loop :
             self.put_while ()
             self.send (cond)
             self.put_do ()
          else :
             # Repeated flags (inline virtual static ...): every stored flag
             # needs its own output, not an exclusive else-if chain.
             independent = True
             self.put_if ()
             self.send (cond)
             self.put_then ()
          block = True

       if block :
          self.put_begin ()

       self.productFromExpression (grammar, rule, ebnf.expr, independent)

       if block :
          self.put_end ()

   def productFromNonterminal (self, grammar, item) :
       grammar.updatePosition (item)
       proc = self.ruleOrGroupName (grammar, item.rule_name)
       if getattr (self, "start_dispatch", None) != None :
          proc = self.ruleOrGroupName (grammar, self.start_dispatch)

       self.send (self.access + "send_" + proc)
       self.send ("(")

       if self.rust :
          # all records are one composed type: no conv_ chain, just a
          # borrow of the stored Option <Box <...>> or of the list element
          if self.actual_field != "" :
             self.put (self.actual_object + self.arrow +
                       self.borrowField (self.fieldItem (grammar, self.actual_owner_type,
                                                         self.actual_field)))
          elif item.variable :
             self.put (self.actual_object + self.arrow +
                       self.borrowField (self.fieldItem (grammar, self.lastOwner (),
                                                         item.variable)))
          elif item.add :
             self.put ("& " + self.actual_object + self.arrow +
                       self.fieldItem (grammar, self.lastOwner (), "items") +
                       self.vector_item ("inx"))
          else :
             self.put (self.actual_object)
          self.send (")")
          self.putLn (";")
          if item.add :
             self.put_inc ("inx")
          return

       if item.add and self.old_lists and self.cpp :
          # intruzivni seznam (gram): prvek je lokalni subitem
          self.put ("subitem")
          elem = item.rule_ref.rule_type if item.rule_ref != None else ""
          base = self.addElemType (self.last_rule) if self.last_rule != None else ""
          if elem != "" and base != "" and elem != base :
             self.put (self.arrow + "conv_" + elem + " ()")
       else :
          self.send (self.actual_object)
          if self.actual_field != "" :
             self.put (self.arrow + self.fieldItem (grammar, self.actual_owner_type,
                                                    self.actual_field))
             dst = item.rule_ref.rule_type if item.rule_ref != None else ""
             src = self.fieldType (grammar, self.actual_owner_type, self.actual_field)
             if dst != "" and src != "" and dst != src and \
                   self.isTypeDerived (grammar, dst, src) :
                self.put (self.arrow + "conv_" + dst + " ()")
          elif item.variable :
             self.put (self.arrow + self.fieldItem (grammar, self.lastOwner (),
                                                    item.variable))
             dst = ""
             src = ""
             if item.rule_ref != None :
                dst = item.rule_ref.rule_type
             if self.last_rule != None :
                src = self.fieldType (grammar, self.last_rule.rule_type, item.variable)
             if dst != "" and src != "" and dst != src and \
                   self.isTypeDerived (grammar, dst, src) :
                self.put (self.arrow + "conv_" + dst + " ()")
          elif item.add :
             self.put (self.arrow + "items" + self.vector_item ("inx"))
          else :
             dst = ""
             src = ""
             if item.rule_ref != None :
                dst = item.rule_ref.rule_type
             if self.last_rule != None :
                src = self.last_rule.rule_type
             if dst != "" and src != "" and dst != src and \
                   self.isTypeDerived (grammar, dst, src) :
                self.put (self.arrow + "conv_" + dst + " ()")

       self.send (")")
       self.putLn (";")

       if item.add :
          if self.old_lists and self.cpp :
             self.putLn ("subitem = subitem->next;")
          else :
             self.put_inc ("inx")

   def productFromTerminal (self, grammar, item) :
       if item.multiterminal_name != "" :
          if item.variable != "" :
             # send_<primitiva> (identifier, number, ...) - virtualni, jako v cecko/cmm
             expr = self.actual_object + self.arrow + self.fieldItem (grammar, self.lastOwner (), item.variable)
             # send_<primitiva> is a Product method (not an Output one)
             recv = self.access if self.rust else self.nested
             if self.rust :
                # the value is a String field of a borrowed record
                expr = "& " + expr
             self.putLn (recv + "send_" + item.multiterminal_name + " (" +
                         expr + ");")
       else :
          self.putLn (self.nested + "send (" + self.quote (item.text) + ");")

   def productFromStyle (self, grammar, item) :
       self.putLn (self.nested + "style_" + item.name + " ();")

 # --------------------------------------------------------------------------

   def condOrType (self, grammar, cond, type_name) :
       if cond != "" :
          cond = cond + self.log_or
       rule_type = grammar.struct_dict [type_name]
       if len (getattr (rule_type, "sub_types", [ ])) > 0 :
           # typ ma podtypy (napr. CmmName -> templateName): rozhoduje rodina
           # (conv_CmmName () != null), ne presna hodnota kind (gram type_condition)
           cond = cond + self.is_class (self.actual_object, type_name)
       elif rule_type.tag_name != "" :
           tag_test = self.actual_object + self.arrow + self.fieldItem (grammar, type_name, rule_type.tag_name) + self.equal + self.enumItem (grammar, rule_type.tag_value)
           if self.pascal :
              # an object without its own tag (TStructExpr) has the default (first) tag value -
              # the type must match too
              tag_test = "(" + tag_test + ") and (" + self.actual_object + self.arrow + "conv_" + type_name + " <> nil)"
           cond = cond + self.pascal_paren (tag_test)
       elif self.rust :
           # no grammar tag: compare the synthetic runtime type id that the
           # parser stores in the composed record (CParser.composeStructures)
           cond = cond + self.actual_object + self.arrow + "type_tag" + self.equal + str (self.rustTypeId (grammar, type_name))
       else :
           cond = cond + self.is_class (self.actual_object, type_name)
       return cond

   def condOrNonterm (self, grammar, cond, nonterm) :
       return self.condOrType (grammar, cond, nonterm.rule_ref.rule_type)

   def condOrAssign (self, grammar, cond, assign) :
       if cond != "" :
          cond = cond + self.log_or
       cond = cond + self.pascal_paren (self.actual_object + self.arrow + assign.variable + self.equal + self.enumItem (grammar, ssign.value))
       return cond

   def condSelectionAlternative (self, grammar, sel_alt) :
       cond = ""
       if not sel_alt.select_independent or sel_alt.select_ebnf == None:
          cond = self.condOrNonterm (grammar, cond, sel_alt.select_nonterm)

       for cnt_alt in sel_alt.select_branches :
          if cnt_alt.continue_nonterm != None :
             cond = self.condOrNonterm (grammar, cond, cnt_alt.continue_nonterm)
          else :
             if cnt_alt.continue_assign != None :
                cond = self.condOrAssign (self, grammar, cnt_alt.continue_assign)
             for spec_alt in cnt_alt.continue_branches :
                 if spec_alt.specific_assign != None :
                    cond = self.condOrAssign (self, grammar, spec_alt.specific_assign)

       return cond

   def codeSelect (self, grammar, rule) :
       reorder_start = [ ]
       reorder_next = [ ]
       reorder_last = [ ]
       for sel_alt in rule.expr.alternatives :
           next = False
           last = False
           if sel_alt.select_ebnf == None :
              rule_ref = sel_alt.select_nonterm.rule_ref
              rule_type = grammar.struct_dict [rule_ref.rule_type]
              # if rule_ref.rule_mode == "select" :
              if rule_type.tag_value == "" :
                 next = True
              # alternativa stejneho typu jako select (stat <select CmmItem>: flexible_stat
              # s typem CmmItem) pokryva vsechny potomky: jeji tag (itemKind) neni tag
              # potomku, takze ma byt az posledni (else)
              if rule_ref.rule_type == rule.rule_type :
                 next = True
                 last = True
           if last :
              reorder_last.append (sel_alt)
           elif next :
              reorder_next.append (sel_alt)
           else :
              reorder_start.append (sel_alt)
       reorder = reorder_start + reorder_next + reorder_last

       # posledni nulovatelna alternativa (napr. continue_declarator u declarator) je
       # vsechno, co neodpovida predchozim: jako else, stejne jako cparser.py (fd8c58a)
       self.catch_all_alt = None
       if reorder and getattr (reorder [-1], "nullable", False) :
          self.catch_all_alt = reorder [-1]
       if reorder and reorder [-1].select_ebnf == None and reorder [-1].select_nonterm.rule_ref.rule_type == rule.rule_type :
          self.catch_all_alt = reorder [-1]

       self.if_cnt = 0
       for sel_alt in reorder :
           self.codeSelectionAlternative (grammar, rule, sel_alt)

   def codeSelectGroup (self, grammar, rule) :
       for sel_alt in rule.expr.alternatives :
           self.codeSelectionAlternative (grammar, rule, sel_alt, code_group = True)

   def codeSelectionAlternative (self, grammar, rule, sel_alt, code_group = False) :
       if sel_alt.select_ebnf == None :
          if not code_group :
             self.codeSimpleSelection (grammar, rule, sel_alt)
       else :
          start_items = [ ]
          stop_items = [ ]
          stop = False
          for item in sel_alt.items :
              if item == sel_alt.select_ebnf :
                 stop = True
              elif not stop :
                 start_items.append (item)
              else :
                 stop_items.append (item)

          for cnt_alt in sel_alt.select_branches :
              self.codeContinue (grammar, rule, cnt_alt, start_items, stop_items, code_group)

          if not code_group :
             if not sel_alt.select_independent :
                if self.if_cnt != 0 :
                   self.send ("else")
                   self.put_begin ()
                for item in start_items :
                    self.productFromItem (grammar, rule, item)
                if self.if_cnt != 0 :
                   self.put_end ()

   def addElse (self) :
       if self.if_cnt > 0 :
          self.send ("else")
       self.if_cnt = self.if_cnt + 1

   def codeSimpleSelection (self, grammar, rule, sel_alt) :
       if sel_alt is getattr (self, "catch_all_alt", None) and self.if_cnt > 0 :
          self.send ("else")
          self.put_begin ()
       else :
          self.addElse ()
          self.put_if ()
          cond = self.condSelectionAlternative (grammar, sel_alt)
          self.send (cond)
          self.put_then ()
          self.put_begin ()
       self.codeChangeType (sel_alt.select_nonterm.rule_ref.rule_type)
       for item in sel_alt.items :
           self.productFromItem (grammar, rule, item)
       self.actual_object = "param"
       self.put_end ()

   def codeContinue (self, grammar, rule, cnt_alt, start_items, stop_items, code_group) :
       grammar.updatePosition (cnt_alt)
       head_items = [ ]
       tail_items = [ ]
       stop = False
       for item in cnt_alt.items :
           if item == cnt_alt.continue_ebnf :
              stop = True
           elif not stop :
              head_items.append (item)
           else :
              tail_items.append (item)

       if cnt_alt.continue_ebnf == None :
          if cnt_alt.continue_assign == None :
             if not code_group or cnt_alt.continue_nonterm == None :
                self.codeSimpleContinue (grammar, rule, cnt_alt, start_items)
          else :
             self.codeSpecific (grammar, rule, cnt_alt, cnt_alt.continue_assign,
                                start_items, stop_items, head_items, tail_items, [])
       else :
          for spec_alt in cnt_alt.continue_branches :
              self.codeSpecific (grammar, rule, cnt_alt, spec_alt.specific_assign,
                                 start_items, stop_items, head_items, tail_items, spec_alt.items)

   def codeSimpleContinue (self, grammar, rule, cnt_alt, start_items) :
       self.addElse ()
       self.put_if ()
       cond = ""
       if cnt_alt.continue_nonterm != None :
          cond = self.condOrNonterm (grammar, cond, cnt_alt.continue_nonterm)
       elif cnt_alt.continue_new != None :
          cond = self.condOrType (grammar, cond, cnt_alt.continue_new.new_type)
       self.send (cond)
       self.put_then ()
       self.put_begin ()
       self.codeContinueStart (grammar, rule, cnt_alt, start_items)
       for item in cnt_alt.items :
           self.productFromItem (grammar, rule, item)
       self.actual_object = "param"
       self.put_end ()

   def codeSpecific (self, grammar, rule, cnt_alt, assign, start_items, stop_items, head_items, tail_items, spec_items) :
       if assign == None :
          grammar.error ("Missing tag value")
       self.addElse ()
       self.put_if ()
       self.send ("param" + self.arrow + self.fieldItem (grammar, rule.rule_type, assign.variable) + self.equal + self.enumItem (grammar, assign.value))
       self.put_then ()
       self.put_begin ()

       self.codeContinueStart (grammar, rule, cnt_alt, start_items)

       items = head_items + spec_items + tail_items + stop_items
       for item in items:
           if item == assign :
              pass
           elif isinstance (item, New) :
              pass
           else :
              self.productFromItem (grammar, rule, item)

       self.actual_object = "param"
       self.put_end ()

   def codeContinueStart (self, grammar, rule, cnt_alt, start_items) :
       if cnt_alt.continue_nonterm != None :
          self.actual_field = cnt_alt.continue_nonterm.rule_ref.store_name
          self.actual_owner_type = cnt_alt.continue_nonterm.rule_ref.rule_type
          self.codeChangeType (cnt_alt.continue_nonterm.rule_ref.rule_type)

       if cnt_alt.continue_new != None :
          self.actual_field = cnt_alt.continue_new.store_name
          self.actual_owner_type = cnt_alt.continue_new.new_type
          self.codeChangeType (cnt_alt.continue_new.new_type)

       skip = False
       if cnt_alt.continue_nonterm != None :
          # self.putLn ("# " + str ( len (cnt_alt.continue_nonterm.rule_ref.store_orig)))
          if len (cnt_alt.continue_nonterm.rule_ref.store_orig) == 1 :
             skip = True

       if not skip :
          for item in start_items :
              # zacatek pokracovani (int a[2][3]): stored inner je take pokracovani
              # tohoto pravidla (pole v poli), ne jen zacatek - posli ho pres send_<pravidlo>,
              # ktere se rozhodne podle kind (send_entry_declarator to nezvladne)
              if item.rule_ref != None and item.rule_ref.rule_type == rule.rule_type :
                 self.start_dispatch = rule.name
              self.productFromItem (grammar, rule, item)
              self.start_dispatch = None

       self.actual_field = ""

   def codeChangeType (self, type) :
       if self.pascal :
          self.actual_object = "param.conv_" + type
       else :
          self.actual_object = "param0"
          ptr_type = self.pointer (type)
          self.put_local (ptr_type, "param0", self.type_cast (type, "param"))

  # -----------------------------------------------------------------------

   def isTypeDerived (self, grammar, type_name, base_name) :
       type = grammar.struct_dict.get (type_name, None)
       while type != None and type.type_name != base_name :
          type = type.super_type
       return type != None

   def isDerivedType (self, grammar, rule, target_name) :
       result = False
       if rule.rule_type != "" :
          type = grammar.struct_dict.get (rule.rule_type, None)
          while type != None and type.type_name != target_name :
             type = type.super_type
          if type != None :
             result = True
       return result

   def setupGroup (self, grammar, rule) :
       cnt = 0
       for group in grammar.group_list :
           result = False
           # grammar.info ("Testing " + rule_name + " : " + group.group_name + " : " + str (group.rule_list))

           if group.rewrite_items :
              result = self.isDerivedType (grammar, rule, group.from_type)
              if rule.name in group.include_list :
                 result = True
              if rule.name in group.exclude_list :
                 result = False
              if result  :
                 cnt = cnt + 1
                 if rule.name in group.call_list :
                    rule.reuse_group = group # reuse complicated rule
                 else :
                    rule.hide_group = group
                    rule.rewrite_group = group
                    rule.subst_group = group

           if not group.rewrite_items :
              if rule.name in group.include_list :
                 cnt = cnt + 1
                 rule.hide_group = group
                 rule.subst_group = group
              else :
                 result = self.isDerivedType (grammar, rule, group.from_type)
                 if rule.name in group.exclude_list :
                    result = False
                 if result :
                    cnt = cnt + 1
                    rule.reuse_group = group

       if cnt > 1 :
          grammar.error ("Rule " + rule.name + " is in two groups")

   def ruleOrGroupName (self, grammar, rule_name) :
       rule = grammar.rule_dict [rule_name]
       group = rule.subst_group
       if group != None :
          proc = group.group_name
       else :
          proc = rule_name
       return proc

   def productFromGroups (self, grammar) :
       for group in grammar.group_list :
           self.productFromGroup (grammar, group)

   def groupType (self, group) :
       type = group.from_type
       if type == "" :
          type = group.ctrl_type
       return type

   def headerFromGroup (self, group) :
       self.putLn ("virtual void " + "send_" + group.group_name + " (" + self.groupType (group) + " * param);")

   def productFromGroup (self, grammar, group) :
       proc = "send_" + group.group_name
       self.put_func (proc, cls = self.class_name)
       self.put_param ("param", self.productType (grammar, self.groupType (group)))
       self.put_func_body ()

       self.if_cnt = 0

       for rule in grammar.rules :
           if rule.name in group.priority_list :
              self.ruleFromGroup (grammar, group, rule)

       for rule in grammar.rules :
           if rule.name not in group.priority_list :
              self.ruleFromGroup (grammar, group, rule)

       self.artificialItems (grammar, group)

       self.put_func_end ()

       self.artificialFunctions (grammar, group)

   def ruleFromGroup (self, grammar, group, rule) :
       grammar.updatePosition (rule)
       grammar.charLineNum = rule.src_line # !?
       grammar.charColNum = rule.src_column
       # fieldItem resolves composed names through the current rule type
       self.last_rule = rule
       if rule.rule_mode != "" :
          if rule.reuse_group == group :
             self.ruleFromReuseGroup (grammar, group, rule)
          if rule.rewrite_group == group :
             self.ruleFromRewriteGroup (grammar, group, rule)

   def paramIsType (self, grammar, type) :
       owner = getattr (type, "type_name", "")
       if owner == "" :
          owner = getattr (type, "rule_type", "")
       if getattr (type, "tag_name", "") != "" :
          self.put ("param" + self.arrow + self.fieldItem (grammar, owner, type.tag_name) + self.equal + self.enumItem (grammar, type.tag_value))
       elif self.rust :
          # no grammar tag: the parser stores the synthetic runtime type id
          # (CParser.composeStructures) in the composed record
          self.put ("param" + self.arrow + "type_tag" + self.equal +
                    str (self.rustTypeId (grammar, owner)))
       else :
          self.put ("param" + self.arrow + "conv_" + getattr (type, "rule_type", "")  + "()" + self.unequal + self.null) # !?

   def ruleFromReuseGroup (self, grammar, group, rule) :
       proc = "send_" + group.group_name
       # proc = "send_expr" # !?
       if rule.rule_mode == "new" :
          self.addElse ()
          self.put_if ()
          self.paramIsType (grammar, rule)
          self.put_then ()
          self.put_begin ()
          self.codeChangeType (rule.rule_type)
          if rule.store_name != "" :
             self.codeMultiStore (grammar, rule)
          self.putLn (self.access + "send_" + rule.name + " (param0);")
          self.actual_object = "param"
          self.put_end ()

   def ruleFromRewriteGroup (self, grammar, group, rule) :
       proc = "send_" + group.group_name
       if rule.rule_mode == "new" :
          self.addElse ()
          self.put_if ()
          self.paramIsType (grammar, rule)
          self.put_then ()
          self.put_begin ()
          self.codeChangeType (rule.rule_type)
          if rule.add_used :
             self.put_local ("int", "inx", "0")
             self.put_local ("int", "cnt", self.vector_length ("param0" + self.arrow + self.fieldItem (grammar, rule.rule_type, "items")))
          if rule.store_name != "" :
             self.codeStore (grammar, rule)
          self.productFromExpression (grammar, rule, rule.expr)
          self.actual_object = "param"
          self.put_end ()
       elif rule.rule_mode == "select" :
          self.codeSelectGroup (grammar, rule)

   def addElemType (self, rule) :
      "typ prvku intruzivniho seznamu (podle <add> v pravidle)"
      def walk (expr) :
         for alt in expr.alternatives :
            for item in alt.items :
               if isinstance (item, Nonterminal) and item.add and item.rule_ref != None :
                  return item.rule_ref.rule_type
               if isinstance (item, Ebnf) :
                  result = walk (item.expr)
                  if result != "" :
                     return result
         return ""
      return walk (rule.expr)

   def fieldType (self, grammar, type_name, field_name) :
       "type of a struct field, following the super types"
       type = grammar.struct_dict.get (type_name, None)
       while type != None :
          fields = getattr (type, "fields", None)
          if fields != None and field_name in fields :
             return fields [field_name].field_type
          type = type.super_type
       return ""

   def storeFieldType (self, grammar, rule) :
       return self.fieldType (grammar, rule.rule_type, rule.store_name)

   def putStore (self, grammar, rule, r) :
       proc = self.ruleOrGroupName (grammar, r.name)
       expr = "param0" + self.arrow + self.fieldItem (grammar, rule.rule_type, rule.store_name)
       if self.rust :
          expr = self.borrowField (expr)
       else :
          # the field is usually stored with the base type (CmmDeclarator *);
          # send_<rule> wants the concrete rule type
          dst = getattr (r, "rule_type", "")
          src = self.storeFieldType (grammar, rule)
          if dst != "" and src != "" and dst != src and \
                self.isTypeDerived (grammar, dst, src) :
             expr = expr + self.arrow + "conv_" + dst + " ()"
       # self.access: Rust/JS volaji send_ metody pres self. (boef je C++,
       # kde je pristup prazdny)
       self.putLn (self.access + "send_" + proc + " (" + expr + ");")

   def storeGroup (self, grammar, store_type) :
      "skupina pro send_<group> podle typu ulozeneho pole (CmmExpr -> expr, CmmStat -> stat)"
      best = ""
      best_depth = -1
      for group in grammar.group_list :
          from_type = group.from_type
          if from_type == "" :
             continue
          # je store_type odvozeny od from_type? (nejblizsi skupina vyhrava)
          t = grammar.struct_dict.get (store_type, None)
          depth = 0
          while t != None :
              if t.type_name == from_type :
                 if depth > best_depth :
                    best = group.group_name
                    best_depth = depth
                 break
              t = t.super_type
              depth += 1
      return best

   def storeLines (self, grammar, rule, store_type, var = "param0") :
       "ulozena polozka: send_<rule/group> (var->pole)"
       if rule.store_from != None :
          self.putStore (grammar, rule, rule.store_from)
       elif len (rule.store_orig) > 0 :
          for r in rule.store_orig :
              self.putStore (grammar, rule, r)
       elif store_type != "" :
          # store_orig neni vyplneny: skupina podle typu ulozeneho pole
          group = self.storeGroup (grammar, store_type)
          if group != "" :
             expr = var + self.arrow + self.fieldItem (grammar, rule.rule_type, rule.store_name)
             if self.rust :
                expr = self.borrowField (expr)
             self.putLn (self.access + "send_" + group + " (" + expr + ");")

   def codeStore (self, grammar, rule) :
       # self.putLn ("// store all ")
       self.storeLines (grammar, rule, rule.store_type, "param0")

   def codeOneStore (self, grammar, rule) :
       if rule.store_from != None :
          self.putStore (grammar, rule, rule.store_from)
       elif len (rule.store_orig) == 1 :
          # self.putLn ("// store one")
          r = rule.store_orig [0]
          self.putStore (grammar, rule, r)

   def codeMultiStore (self, grammar, rule) :
       if rule.store_from != None :
          # gram ruleFromReuseGroup: ulozene pole pres send_<puvod>
          self.putStore (grammar, rule, rule.store_from)
       elif len (rule.store_orig) > 1 :
          for r in rule.store_orig :
              self.putStore (grammar, rule, r)

# --------------------------------------------------------------------------

   def artificialItems (self, grammar, group) :
       # start = True
       for artificial in group.artificial_list :
              type = grammar.struct_dict.get (artificial.struct_name, None)
              if type == None :
                 grammar.error ("Unknown stucture: " +  artificial.struct_name)

              self.put_if ()
              self.paramIsType (grammar, type)
              self.put_then ()

              if self.rust :
                 # Rust needs a block; the composed record needs no cast
                 self.put_begin ()
                 self.putLn (self.access + "send_" + artificial.call_name + " (param);")
                 self.put_end ()
              elif self.js :
                 # dynamically typed: no cast (and no C-style cast syntax)
                 self.incIndent ()
                 self.putLn (self.access + "send_" + artificial.call_name + " (param);")
                 self.decIndent ()
              elif self.csharp or self.java :
                 # Managed references use the generated conversion method,
                 # not a C pointer cast.
                 self.incIndent ()
                 self.putLn (self.access + "send_" + artificial.call_name +
                             " (param.conv_" + artificial.struct_name + " ());")
                 self.decIndent ()
              else :
                 self.incIndent ()
                 self.putLn (self.access + "send_" + artificial.call_name + " ((" + artificial.struct_name + " *) param);")
                 self.decIndent ()

   def artificialFunctions (self, grammar, group) :
       for artificial in group.artificial_list :
           self.put_func("send_" + artificial.call_name, cls = self.class_name)
           self.put_param ("param", self.productType (grammar, artificial.struct_name))
           self.put_func_body ()
           func = artificial.func_name
           if func != "" :
              self.send (self.nested + func)
              self.send ("(")
              if func in ["put", "send"] :
                 if self.rust :
                    self.put ("& param" + self.arrow + "text")
                 else :
                    self.put ("param" + self.arrow + "text") # !?
              self.send (")")
              self.send (";")
              self.putEol ()
           self.put_func_end ()

   # -----------------------------------------------------------------------

   def __init__ (self) :
       super (CProduct, self).__init__ ()
       self.actual_field = ""
       self.actual_owner_type = ""
       self.actual_object = "param"
       self.if_cnt = 0 # local
       self.gram_compat = False # cleny trid z gramatiky (class_members_dict)
       self.old_lists = False   # intruzivni seznamy first/last/prev/next (gram) - plni je pruchody

       self.parser_header = "parser.h"
       self.product_header = "product.h"
       self.super_name = "Output"
       self.class_name = "Product"
       self.base_name = "CmmBasic"   # structure base for Rust/Pascal
       # projektove volby (prikazova radka)
       self.members_dir = ""      # adresar s <Class>.inc (rucne psane cleny)
       self.members_include = ""  # cesta do #include (od adresare hlavicky)
       self.ns_open = ""          # napr. OPEN_NAMESPACE
       self.ns_close = ""         # napr. CLOSE_NAMESPACE

   # -----------------------------------------------------------------------

   def productCSharp (self, grammar) :

       self.putLn ("using System.Collections.Generic;")
       self.empty_line ()

       self.send ("namespace")
       self.send (self.ns)
       self.putEol ()
       self.put_begin ()

       self.put_class (self.class_name, above = self.super_name)

       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       self.multiterminalFunctions (grammar)

       self.put_method_declarations (self.class_name)
       self.put_class_end ()

       self.empty_line ()
       self.put_end () # end of namespace

   # -----------------------------------------------------------------------

   def productJava (self, grammar) :

       self.send ("package")
       self.send (self.ns)
       self.send (";")
       self.putEol ()

       self.empty_line ()

       self.put_class (self.class_name, above = self.super_name)

       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       self.multiterminalFunctions (grammar)

       self.put_method_declarations (self.class_name)
       self.put_class_end ()

   # -----------------------------------------------------------------------

   def productPascal (self, grammar) :

       self.send ("unit")
       self.send (self.ns)
       self.send (";")
       self.putEol ()
       self.empty_line ()

       self.putLn ("interface")
       self.empty_line ()

       self.send ("uses")
       self.send ("LexerUnit")   # Output
       self.no_space ()
       self.send (",")
       self.send (self.parser_header)
       self.send (";")
       self.putEol ()
       self.empty_line ()

       self.putLn ("type")
       self.put_class (self.class_name, above = self.super_name)
       self.put_public ()

       for rule in grammar.rules :
          self.headerFromRule (rule);

       for group in grammar.group_list :
           self.headerFromGroup (group)
           for artificial in group.artificial_list :
               # send_<artificial> is called from send_<group> in the
               # .cpp; the declaration has to be here (the implementations
               # come from artificialFunctions () in productFromGroups).
               self.putLn ("void send_" + artificial.call_name +
                           " (" + self.groupType (group) + " * param);")

       self.multiterminalFunctions (grammar)
       self.put_method_declarations (self.class_name)

       self.put_class_end ()

       self.empty_line ()
       self.putLn ("implementation")
       self.empty_line ()

       self.productFromRules (grammar)
       self.productFromGroups (grammar)

       self.put_method_implementations (self.class_name)

       self.empty_line ()
       self.putLn ("end.")

   # -----------------------------------------------------------------------

   def productJavaScript (self, grammar) :

       self.put_class (self.class_name, above = self.super_name)

       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       self.multiterminalFunctions (grammar)

       self.put_method_declarations (self.class_name)
       self.put_class_end ()

   # -----------------------------------------------------------------------

   def productVala (self, grammar) :

       if self.ns != "" :
          self.send ("namespace")
          self.send (self.ns)
          self.putEol ()
          self.put_begin ()

       self.put_class (self.class_name, above = self.super_name)

       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       self.multiterminalFunctions (grammar)

       self.put_method_declarations (self.class_name)
       self.put_class_end ()

       if self.ns != "" :
          self.empty_line ()
          self.put_end () # end of namespace

   # -----------------------------------------------------------------------

   def productRust (self, grammar) :

       self.composeStructures (grammar)

       # the product is a module of the crate: the scanner provides Output,
       # the parser module provides the composed record and its enums
       self.putLn ("use crate::lexer::*;")
       self.putLn ("use crate::" + self.parser_header + "::*;")
       if self.base_name not in grammar.struct_dict :
          self.putLn ("use crate::" + self.base_name + ";")
       self.empty_line ()

       # struct fields are declared once; the methods live in impl (Rust
       # has no way to put method bodies inside a struct definition)
       self.put_class (self.class_name, above = self.super_name)
       self.put_class_end ()

       self.send ("impl")
       self.send (self.class_name)
       self.new_line ()
       self.put_begin ()

       # constructor: Product { inner: Output::new () }
       self.put_func (self.class_name, cls = self.class_name, constructor = True)
       self.put_func_body ()
       self.put_func_end ()

       # the product composes Output instead of inheriting it: forward the
       # result accessor the mains use
       self.putLn ("pub fn toString (& self) -> String { self.inner.toString () }")
       self.putLn ("")

       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       self.multiterminalFunctions (grammar)

       self.put_method_declarations (self.class_name)
       self.put_class_end ()

   # -----------------------------------------------------------------------

   def productHeader (self, grammar, header_name = "") :
       # header_name = the header file being written (the CLI passes its
       # --header value; library users pass their target name). It only
       # feeds the include-guard symbol.
       if header_name == "" :
          header_name = self.product_header
       header_symbol = self.get_header_symbol (header_name)
       self.put_header_ifdef (header_symbol)

       self.putLn ("#include " + quoteString (self.parser_header))
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       for rule in grammar.rules :
           self.setupGroup (grammar, rule)

       # if not self.c :
       self.put_class (self.class_name, above = self.super_name)
       self.put_public ()

       # send_<primitiva> (identifier, number, ...): registrace uz tady, aby
       # deklarace (put_method_declarations) i definice (put_method_implementations)
       # vysly prvni - jako v gramu; tela doplni multiterminalFunctions ()
       for name in grammar.multiterminals :
           self.put_func ("send_" + name, cls = self.class_name, virtual = True)
           self.put_param ("param", "string")
           self.put_func_decl ()

       for rule in grammar.rules :
           if rule.hide_group == None :
              self.headerFromRule (rule);

       for group in grammar.group_list :
           self.headerFromGroup (group)

       # send_<artificial> (word_stat, text_stat, ...) - deklarace s typem struktury
       # (jako tela z artificialFunctions); deklarace s typem skupiny (CmmArtificialStat *)
       # z grm by zustala bez tela - cmm by na ni pri vyberu pretizeni navazal volani
       # send_text_stat ((CmmTextStat *) param) a samopreklad by nesel slinkovat
       for group in grammar.group_list :
           for artificial in group.artificial_list :
              self.putLn ("   virtual void send_" + artificial.call_name +
                          " (" + artificial.struct_name + " * param);")

       self.put_method_declarations (self.class_name)

       # rucne psane cleny tridy produktu: --gram-compat je cte z class Jmeno { ... }
       # v gramatice, jinak soubor <Class>.inc
       if self.gram_compat :
          for text in grammar.class_members_dict.get (self.class_name, [ ]) :
             self.putLn (text)
          if len (grammar.class_members_dict.get (self.class_name, [ ])) > 0 :
             self.empty_line ()
       elif self.members_dir != "" :
          inc_file = os.path.join (self.members_dir, self.class_name + ".inc")
          if os.path.isfile (inc_file) :
             self.putLn ("#include " + self.quote (self.members_include + "/" + self.class_name + ".inc"))

       # if not self.c :
       self.put_class_end ()

       if self.ns_close != "" :
          self.putLn (self.ns_close)

       self.put_header_endif (header_symbol)

   def productCode (self, grammar) :
       "call productCode after productHeader"

       self.putLn ("#include " + quoteString (self.product_header))
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       # jako gram: multiterminaly na zacatku (v hlavicce uz jsou prvni)
       if self.gram_compat :
          self.multiterminalFunctions (grammar)
       self.productFromRules (grammar)
       self.productFromGroups (grammar)
       if not self.gram_compat :
          self.multiterminalFunctions (grammar)

       self.put_method_implementations (self.class_name)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

   def multiterminalFunctions (self, grammar) :
       # send_<primitiva>: zakladni vypis textu (prepsatelne v potomkovi)
       for name in grammar.multiterminals :
           self.put_func ("send_" + name, cls = self.class_name)
           if self.rust :
              self.put_param ("param", "& str")
           else :
              self.put_param ("param", "string")
           self.put_func_body ()
           self.putLn (self.nested + "send (param);")
           self.put_func_end ()

# --------------------------------------------------------------------------

if __name__ == "__main__" :

   import optparse

   options = optparse.OptionParser (usage = "usage: %prog [options] input_grammar_file")
   options.add_option ("--header", dest="header", default = "",    action="store",      help="Output header file name")
   options.add_option ("--code",   dest="code",   default = "",    action="store",      help="Output file name")
   options.add_option ("--cpp",    dest="cpp",    default = False, action="store_true", help="C++")
   options.add_option ("--c",      dest="c",      default = False, action="store_true", help="C")
   options.add_option ("--csharp", dest="csharp", default = False, action="store_true", help="C#")
   options.add_option ("--java",   dest="java",   default = False, action="store_true", help="Java")
   options.add_option ("--pascal", dest="pascal", default = False, action="store_true", help="Pascal")
   options.add_option ("--vala",   dest="vala",   default = False, action="store_true", help="Vala")
   options.add_option ("--js",     dest="js",     default = False, action="store_true", help="Java Script")
   options.add_option ("--rust",   dest="rust",   default = False, action="store_true", help="Rust")

   options.add_option ("--ns", "--namespace", "--package", "--unit", dest="ns", default = "", action="store", help="C# namespace, Java package")
   options.add_option ("--parser", "--parser-header", dest="parser", default = "", action="store", help="Parser header file name")
   options.add_option ("--class",  dest="class_name", default = "", action="store", help="Product class name")
   options.add_option ("--super",  dest="super_name", default = "", action="store", help="Base class of the product")
   options.add_option ("--gram-compat", dest="gram_compat", default = False, action="store_true", help="Read options { ... } from the grammar (gram format): class and output file names")

   # projektove volby (boef: trida CmmProduct nad TextOutput)
   options.add_option ("--members", dest="members_dir", default = "", action="store", help="Directory with per-class <Class>.inc members")
   options.add_option ("--namespace-open", dest="ns_open", default = "", action="store", help="Line after includes (e.g. OPEN_NAMESPACE)")
   options.add_option ("--namespace-close", dest="ns_close", default = "", action="store", help="Line before #endif / at end (e.g. CLOSE_NAMESPACE)")

   (opts, args) = options.parse_args ()

   if len (args) == 0 :
      options.error ("Missing input file name")
   if len (args) > 1 :
      options.error ("Too many input file names")

   inputFileName = args [0]
   headerFileName = opts.header
   codeFileName = opts.code

   grammar = Grammar ()
   grammar.gram_compat = opts.gram_compat   # jmena enumu a konvertoru jako gram (CmmBasic_kind, toBasic_kind)
   grammar.openFile (inputFileName)
   grammar.parseRules ()
   grammar.close ()
   grammar.addTags ()   # tag hodnoty trid bez vlastni hodnoty (jako gram add_tags)

   # nullable pro alternativy select (codeSelect): stejny vypocet jako cparser.py
   from symbols import nullableRules
   nullableRules (grammar)

   product = CProduct ()

   if opts.gram_compat :
      product.gram_compat = True
      product.old_lists = True   # gram: intruzivni seznamy (prvky first/next)
      # gram: volby z options { ... } v gramatice (CLI ma prednost)
      o = grammar.option_dict
      if opts.class_name == "" and "product_class" in o :
         product.class_name = o ["product_class"]
      if opts.super_name == "" and "product_super_class" in o :
         product.super_name = o ["product_super_class"]
      if headerFileName == "" and o.get ("product_name", "") != "" :
         headerFileName = o ["product_name"] + ".hpp"
         codeFileName = o ["product_name"] + ".cpp"
         product.product_header = os.path.basename (headerFileName)
      if opts.parser == "" and o.get ("parser_name", "") != "" :
         product.parser_header = o ["parser_name"] + ".hpp"

   if opts.class_name != "" :
      product.class_name = opts.class_name
   if opts.super_name != "" :
      product.super_name = opts.super_name

   if opts.csharp :
      product.csharp = True
   elif opts.java :
      product.java = True
   elif opts.pascal :
      product.pascal = True
   elif opts.vala :
      product.vala = True
   elif opts.js :
      product.js = True
   elif opts.rust :
      product.rust = True
   elif opts.c :
      product.c = True
   else :
     product.cpp = True
   product.set_consts ()

   if headerFileName != "" :
      product.product_header = os.path.basename (headerFileName)

   if opts.parser != "" :
      product.parser_header = os.path.basename (opts.parser)

   if opts.class_name != "" :
      product.class_name = opts.class_name
   if opts.super_name != "" :
      product.super_name = opts.super_name
   product.ns_open = opts.ns_open
   product.ns_close = opts.ns_close

   if opts.members_dir != "" :
      product.members_dir = opts.members_dir
      if headerFileName != "" :
         header_dir = os.path.dirname (os.path.abspath (headerFileName))
      else :
         header_dir = os.getcwd ()
      product.members_include = os.path.relpath (
         os.path.abspath (opts.members_dir), header_dir).replace (os.sep, "/")

   product.ns = ""
   if opts.ns != "" :
      product.ns = opts.ns

   if product.csharp :
      product.open (codeFileName)
      product.productCSharp (grammar)
      product.close ()
   elif product.java :
      product.open (codeFileName)
      product.productJava (grammar)
      product.close ()
   elif product.pascal :
      product.open (codeFileName)
      product.productPascal (grammar)
      product.close ()
      pascal_fixup (codeFileName)
   elif product.vala :
      product.open (codeFileName)
      product.productVala (grammar)
      product.close ()
   elif product.js :
      product.open (codeFileName)
      product.productJavaScript (grammar)
      product.close ()
   elif product.rust :
      product.open (codeFileName)
      product.productRust (grammar)
      product.close ()
   else :
      product.open (headerFileName)
      product.productHeader (grammar, headerFileName)
      product.close ()

      product.open (codeFileName)
      product.productCode (grammar)
      product.close ()

# --------------------------------------------------------------------------

# kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
