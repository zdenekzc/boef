
# cparser.py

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

from grammar import Grammar, Rule, Expression, Alternative, Ebnf, Nonterminal, Terminal, Assign, Execute, New, Style, Field
from output import Output
from code_output import pascal_fixup
from symbols import Symbol, initSymbols
from input import quoteString
from code_cls import *

from toparser import ToParser

# --------------------------------------------------------------------------

class CParser (ToParser) :

   use_strings = False # True ... use symbol text (in parsing)

   # -----------------------------------------------------------------------

   def symbolItem (self, name) :
       if self.csharp or self.java :
          return self.symbol_name + "." + name
       elif self.rust :
          return self.symbol_name + "::" + name
       else :
          return name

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

   def fieldItem (self, grammar, type_name, name) :
       result = name

       if self.rust :
          # Structures are flattened into the base record; a field of the
          # same name may live in several subtypes under different types,
          # so resolve the composed name through the DECLARING type (the
          # one given by the rule), not through the substituted base.
          type = grammar.struct_dict.get (type_name, None)
          while type != None and name not in type.fields :
             type = type.super_type
          if type != None :
             result = type.fields [name].composed_name
          else :
             result = name

       # "params" (C#) / "type" (Rust) must be escaped at the use site,
       # consistently with the declaration in declareStruct ().
       return self.identifier (result)

   def newItem (self, grammar, type_name) :
       if self.rust :
          type_name = self.subst (grammar, type_name)
       result = self.new (type_name)
       return result

   def subst (self, grammar, type_name) :
       if type_name in grammar.struct_dict :
          type = grammar.struct_dict [type_name]
          type_name = type.subst_name
       return type_name

   # def newBox (self, param) :
   #     if self.rust :
   #        return "Box::new (" + param + ")"
   #     else :
   #        return param

   def storeLoc (self, grammar, param, type_name = "") :
       if self.rust :
          # Structures composed into the base record are stored in place;
          # a grammar with a real root (TBasic) keeps it in "inner".
          if type_name != "" and self.subst (grammar, type_name) == self.base_name :
             target = param
          else :
             target = param + ".inner"
          self.putLn (self.access + "storeLocation (& mut " + target + ");")
       else :
          self.putLn (self.access + "storeLocation (" + param + ");")

   # -----------------------------------------------------------------------

   def printKeywordItem (self, dictionary, inx, name) :
       self.put_begin ()
       self.incIndent ()
       if len (dictionary) == 0 :
          self.put_assign (self.access + self.token_name, self.symbolItem ("KEYWORD_" + name))
       else :
          self.printKeywordDictionary (dictionary, inx+1, name)
       self.decIndent ()
       self.put_end (semicolon = True)

   def printKeywordDictionary (self, dictionary, inx, name) :
       if self.pascal :
          base_inx = 1
       else :
          base_inx = 0
       if len (dictionary) == 1 :
          start_inx = inx
          substr = ""
          while len (dictionary) == 1:
             for c in sorted (dictionary.keys ()) : # only one
                 substr = substr + c
                 dictionary = dictionary [c]
                 inx = inx + 1
                 name = name + c
          inx = inx - 1
          self.put_if ()
          if start_inx == inx :
             self.send (self.string_item ("s", str (inx + base_inx)) + self.equal + self.quote_char (substr))
          else :
             if self.java :
                # Java substring (begin, end), others take (start, length)
                substr_end = inx + 1 + base_inx
             else :
                substr_end = inx + 1 - start_inx + base_inx
             if self.pascal :
                # copy (s, start, length) - start from 1, length without the base
                self.send (self.string_compare ("copy (s, " + str (start_inx+base_inx) + ", " + str (inx + 1 - start_inx) + ")", self.quote (substr)))
             else :
                self.send (self.string_compare ("s." + self.substr + " (" + str (start_inx+base_inx) + "," + str (substr_end) + ")", self.quote (substr)))
          self.put_then ()
          self.printKeywordItem (dictionary, inx, name)
       else :
           first_item = True
           for c in sorted (dictionary.keys ()) :
               if not first_item :
                  self.send ("else")
               first_item = False
               self.put_if ()
               self.send (self.string_item ("s", str (inx + base_inx)) + self.equal + "'" + c + "'")
               self.put_then ()
               self.printKeywordItem (dictionary[c], inx, name+c)

   def selectKeywords (self, grammar) :
       if self.split_outputs :
          # jako gram: keyword (jmeno) vraci symbol klicoveho slova, jinak NONE
          # (rucni translate () z comp.cc: symbol = keyword (tokenTxt))
          self.put_func ("keyword", type = "int", cls = self.currentClass ())
          self.put_param ("param", "string")
          self.put_func_body ()
          self.put_if ()
          self.send ("keyword_dict.contains (param)")
          self.put_then ()
          self.put_begin ()
          self.put_return ("keyword_dict.get (param)")
          self.put_end (semicolon = True)
          self.put_return ("NONE")
          self.put_func_end ()
          return
       self.put_func ("lookupKeyword", cls = self.currentClass ())
       self.put_func_body ()

       if self.rust :
          # the character-tree lookup needs byte based comparisons and
          # substring slicing; a plain if-chain is simpler and just as good
          # for a few hundred keywords
          self.put_local ("string", "s", self.nested + "tokenTxt.clone ()")
          for name in sorted (grammar.keyword_dict) :
             self.put_if ()
             self.send (self.string_compare ("s", self.quote (name)))
             self.put_then ()
             self.put_begin ()
             self.put_assign (self.access + self.token_name, self.symbolItem ("KEYWORD_" + name))
             self.put_end ()
          self.put_func_end ()
          return

       if self.cpp and len (grammar.keyword_dict) > 0 :
          # klícová slova pres Dictionary (nenulove jen pri shode); pri nenalezeni
          # zustava token == IDENT, jak ho nastavil translate ()
          self.putLn ("if (keyword_dict.contains (tokenTxt))")
          self.putLn ("   " + self.access + self.token_name + self.assign + "keyword_dict.get (tokenTxt);")
          self.put_func_end ()
          return

       self.put_local ("string", "s", self.nested + "tokenTxt")
       self.put_local ("int", "n", self.string_length ("s"))

       lim = 0
       for name in grammar.keyword_dict :
           n = len (name)
           if n > lim :
              lim = n

       size = 1
       first_item = True
       while size <= lim :
          tree = { }
          for name in grammar.keyword_dict :
              if len (name) == size :
                 self.addToDictionary (tree, name)
          if len (tree) != 0 :
             if not first_item :
                self.send ("else")
             first_item = False
             self.put_if ()
             self.send ("n" + self.equal + str (size))
             self.put_then ()
             self.put_begin ()
             self.printKeywordDictionary (tree, 0, "")
             self.put_end ()
          size = size + 1

       self.put_func_end ()

   # -----------------------------------------------------------------------

   def printDictionary (self, dictionary) :
       for c in sorted (dictionary.keys ()) :
           self.putLn ("'" + c + "'" + " :")
           self.incIndent ()
           if len (dictionary[c]) == 0 :
              self.putLn ("//")
           else :
              printDictionary (dictionary[c])
           self.decIndent ()

   # -----------------------------------------------------------------------

   def selectBranch (self, grammar, dictionary, level, prefix) :
       for c in sorted (dictionary.keys ()) :
           self.put_if ()
           if level == 1 :
              self.send (self.string_compare (self.nested + "tokenTxt", self.quote (c)))
           else :
              self.send (self.nested + "inpCh" + self.equal + "'" + c + "'")
           self.put_then ()
           self.put_begin ()
           name = prefix + c
           if name in grammar.separator_dict :
              self.put_assign (self.access + self.token_name, self.symbolItem (grammar.separator_dict[name].ident))
           if level > 1 :
              if self.rust :
                 self.putLn (self.nested + "tokenTxt.push (" + self.nested + "inpCh);")
              elif self.vala :
                 # string + char is not allowed in Vala
                 self.put_assign (self.nested + "tokenTxt", self.nested + "tokenTxt + " + self.nested + "inpCh.to_string ()")
              else :
                 self.put_assign (self.nested + "tokenTxt", self.nested + "tokenTxt + " + self.nested + "inpCh")
              self.putLn (self.nested + "nextCh" + self.call + ";")
           if len (dictionary[c]) != 0 :
              self.selectBranch (grammar, dictionary[c], level+1, prefix+c)
           self.put_end ()

   def selectSeparators (self, grammar) :
       if self.split_outputs :
          # jako gram: delimiter () vraci symbol separátoru - rucni translate ()
          # z comp.cc ho vola (symbol = delimiter ()); neznamy vrati NONE
          self.put_func ("delimiter", type = "int", cls = self.currentClass ())
          self.put_func_body ()
          # default pro neznamy separátor (konec vrati NONE)
          self.putLn (self.access + self.token_name + " = " + self.nested + "separator;")
       else :
          self.put_func ("processSeparator", cls = self.currentClass ())
          self.put_func_body ()

       # A replayed token may already contain a composed multi-character
       # separator (C++ mark/rewind replays the translated token): map the
       # full text back to the symbol without consuming inpCh again.
       for name in grammar.separator_dict :
           if len (name) > 1 :
              self.put_if ()
              self.send (self.string_compare (self.nested + "tokenTxt",
                                              self.quote (name)))
              self.put_then ()
              self.put_begin ()
              self.put_assign (self.access + self.token_name,
                               self.symbolItem (grammar.separator_dict [name].ident))
              self.put_end ()

       tree = { }
       for name in grammar.separator_dict :
           self.addToDictionary (tree, name)

       self.selectBranch (grammar, tree, 1, "")

       if self.split_outputs :
          # neznamy separátor: NONE (translate () z comp.cc hlasi chybu)
          self.put_if ()
          self.send (self.nested + self.token_name + self.equal + self.nested + "separator")
          self.put_then ()
          self.put_begin ()
          self.put_return ("NONE")
          self.put_end (semicolon = True)
          self.put_return (self.nested + self.token_name)
       else :
          self.put_if ()
          if self.rust or self.csharp or self.java :
             # "separator" is a grammar symbol (the parser's token), not a
             # field of the scanner
             self.send (self.access + self.token_name + self.equal + self.symbolItem ("separator"))
          else :
             self.send (self.nested + self.token_name + self.equal + self.nested + "separator")
          self.put_then ()
          self.put_begin ()
          self.putLn (self.access + "stop (" + self.quote ("Unknown separator") + self.string_suffix + ");")
          self.put_end (semicolon = True)

       self.put_func_end ()

   # -----------------------------------------------------------------------

   def composeStructures (self, grammar) :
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

       if self.rust :
          # The composition loses the runtime type (all structures are one
          # record), but the product's <select> needs it when the grammar
          # declares no tags (pas.g). Give the composed root a numeric type
          # tag: the parser stores the id of the rule's type, the product
          # compares it (paramIsType). Ids must match cproduct.rustTypeId.
          self.rust_type_ids = { }
          for inx, type in enumerate (grammar.struct_list) :
              self.rust_type_ids [type.type_name] = inx + 1
          for type in grammar.struct_list :
              if type.super_type == None and "type_tag" not in type.fields :
                 field = Field ()
                 field.field_name = "type_tag"
                 field.field_type = "int"
                 field.composed_name = "type_tag"
                 field.is_int = True
                 field.hidden = True
                 type.fields ["type_tag"] = field
                 type.field_list.append (field)

   def rustTypeId (self, grammar, type_name) :
       if not hasattr (self, "rust_type_ids") :
          self.rust_type_ids = { }
          for inx, type in enumerate (grammar.struct_list) :
              self.rust_type_ids [type.type_name] = inx + 1
       return self.rust_type_ids.get (type_name, 0)

   # -----------------------------------------------------------------------

   def declareEnumTypes (self, grammar) :
       for enum in grammar.enum_list :
           if (self.vala or self.rust) and len (enum.values) == 0 :
              # an empty enum is illegal in Vala and uninhabited in Rust:
              # emit a placeholder value
              self.put_enum (enum.enum_name)
              self.put_enum_item ("none")
              self.put_enum_end ()
              # konvertor i tak - properties () na nej odkazuje
              self.declareEnumToString (grammar, enum)
              continue
           self.put_enum (enum.enum_name)
           for value in enum.values :
               self.put_enum_item (value)
           self.put_enum_end ()
           self.declareEnumToString (grammar, enum)
       for type in grammar.struct_list :
           self.declareEnum (grammar, type)

   def enumConvName (self, grammar, enum_name) :
       # jmeno konvertoru enum -> text; z options { conv_func_prefix,
       # conv_func_remove } (gram: to + jmeno bez "Cmm" -> toBasic_kind),
       # bez voleb "to" + plne jmeno (toCmmBasicKind);
       # --gram-compat: remove "Cmm" i bez options (jako gram)
       prefix = "to"
       remove = ""
       if grammar != None :
          prefix = grammar.option_dict.get ("conv_func_prefix", "to")
          if prefix == "" :
             prefix = "to"
          remove = grammar.option_dict.get ("conv_func_remove", "")
          if remove == "" and getattr (self, "gram_compat", False) :
             remove = "Cmm"
       if remove != "" and enum_name.startswith (remove) :
          enum_name = enum_name [len (remove):]
       return prefix + enum_name

   def declareEnumToString (self, grammar, enum) :
       # preklad enumeratoru na text (stary gram: toBasic_kind)
       # i pro globalni enumy: properties () je pouziva pro libovolne pole
       conv = self.enumConvName (grammar, enum.enum_name)
       if self.vala :
          # vala vyzaduje vyprosteny switch (default) a globalni funkci
          self.putLn ("public string " + conv + " (" + enum.enum_name + " value)")
          self.putLn ("{")
          self.putLn ("   switch (value)")
          self.putLn ("   {")
          for value in enum.values :
             self.putLn ("      case " + value + ": return \"" + value + "\";")
          self.putLn ("      default: return \"\";")
          self.putLn ("   }")
          self.putLn ("}")
          self.putLn ()
          return
       if not self.cpp :
          return
       if self.split_outputs :
          # rozdeleny vystup (jako gram): v hlavicku jen deklarace, definice
          # jde do .cpp (enumToStringDefinitions)
          self.putLn ("string " + conv + " (" + enum.enum_name + " value);")
          self.declareTagRanges (grammar, enum)
          return
       self.putLn ("inline string " + conv + " (" + enum.enum_name + " value)")
       self.putLn ("{")
       self.putLn ("   switch (value)")
       self.putLn ("   {")
       for value in enum.values :
          self.putLn ("      case " + value + ": return \"" + value + "\";")
       self.putLn ("   }")
       self.putLn ("   return \"\";")
       self.putLn ("}")
       self.putLn ()
       self.declareTagRanges (grammar, enum)

   def enumToStringDefinitions (self, grammar) :
       "definice konvertoru enum -> text (do .cpp pri rozdelenem vystupu)"
       if not self.cpp :
          return
       for enum in grammar.enum_list :
          self.enumToStringDefinition (grammar, enum)
       for type in grammar.struct_list :
          for enum_name in type.enums :
             self.enumToStringDefinition (grammar, type.enums [enum_name])

   def enumToStringDefinition (self, grammar, enum) :
       conv = self.enumConvName (grammar, enum.enum_name)
       self.putLn ("string " + conv + " (" + enum.enum_name + " value)")
       self.putLn ("{")
       self.putLn ("   switch (value)")
       self.putLn ("   {")
       for value in enum.values :
          self.putLn ("      case " + value + ": return \"" + value + "\";")
       self.putLn ("   }")
       self.putLn ("   return \"\";")
       self.putLn ("}")
       self.putLn ()

   def declareEnum (self, grammar, type) :
       for enum_name in type.enums :
           enum = type.enums [enum_name]
           if (self.vala or self.rust) and len (enum.values) == 0 :
              self.put_enum (enum.enum_name)
              self.put_enum_item ("none")
              self.put_enum_end ()
              # konvertor i tak - properties () na nej odkazuje
              self.declareEnumToString (grammar, enum)
              continue
           self.put_enum (enum.enum_name)
           for value in enum.values :
               self.put_enum_item (value)
           self.put_enum_end ()
           self.declareEnumToString (grammar, enum)

   def declareTagRanges (self, grammar, enum) :
       # <Trida>_min_tag, <Trida>_max_tag: rozsah hodnot tagu podstromu tridy
       # (stary gram: cmm_data.hpp; c2cpp.cc: stat->kind >= CmmArtificialStat_min_tag)
       # vynecha tridy, jejichz podstrom nema tagy z tohoto enumu (napr. enum pristupu)
       # (priknejsi varianta /abc/grm; compare ji zamerne ma volnejsi, protoze
       # c2cpp.cc/c2c.cc v cmm-grm potrebuji i jednoclenne rozsahy
       # _min_tag/_max_tag - takove konzumenty v tomto projektu nejsou)
       if not self.cpp :
          return
       index = { }
       for inx in range (len (enum.values)) :
          index [enum.values [inx]] = inx

       def tag_enum_of (type) :
          # typ pole s tagem - i zdedeneho z baze (kind je deklarovane v CmmBasic,
          # odvozene tridy ho v fields nemaji); prechazi se retezu bazi
          # (super_type je struktura, nebo jmeno)
          t = type
          while t != None :
             if t.tag_name != "" and getattr (t, "fields", None) and t.tag_name in t.fields :
                return t.fields [t.tag_name].field_type
             sup = t.super_type
             if sup is None or sup == "" :
                return ""
             t = sup if not isinstance (sup, str) else grammar.struct_dict.get (sup)
          return ""

       def subtree_tags (type) :
          # jen tagy, jejichz pole je tohoto enumu: kazda trida muze mit
          # vlastni enum tagu (CmmDeclaratorKind), hodnoty se mohou jmenovat
          # stejne v ruznych enumech; trida muze mit vic tag hodnot
          # (CmmBinaryExpr: binaryExpr, mulExpr, ... z <set kind=...>)
          tags = [ ]
          if tag_enum_of (type) == enum.enum_name :
             for value in getattr (type, "tag_values", [ ]) :
                if value in index :
                   tags.append (value)
          for sub in type.sub_types :
             tags.extend (subtree_tags (sub))
          return tags

       for type in grammar.struct_list :
          tags = subtree_tags (type)
          if len (tags) == 0 :
             continue
          if not hasattr (self, "emitted_tag_ranges") :
             self.emitted_tag_ranges = set ()
          if type.type_name in self.emitted_tag_ranges :
             # trida jiz dostala min/max z jineho enumu tagu (podstromy
             # ruznych per-class enumu se prekryvaji az ke koreni) -
             # druha deklarace by kolidovala
             continue
          self.emitted_tag_ranges.add (type.type_name)
          inxs = sorted (index [tag] for tag in tags)
          first = inxs [0]
          last = inxs [-1]
          if len (inxs) == 1 :
             # jedina hodnota v podstromu: zadne konstanty (jako gram,
             # ktery emituje min/max jen pro rozsah >= 2; jinak by stejne
             # jmeno <Trida>_min_tag kolidovalo mezi vic enumy)
             continue
          if last - first + 1 != len (set (inxs)) :
             self.putLn ("/* " + type.type_name + ": podstrom nema souvisly rozsah tagu */")
             continue
          self.putLn ("const " + enum.enum_name + " " + type.type_name + "_min_tag = " + enum.values [first] + ";")
          self.putLn ("const " + enum.enum_name + " " + type.type_name + "_max_tag = " + enum.values [last] + ";")
       self.putLn ()

   def basicClass (self) :
       self.put_class (self.base_name)
       self.put_class_end ()

   def add_conv (self, grammar, type) :
       if type.super_type != None :
          target = type
          while target.super_type != None :
             target = target.super_type
          target.conv_list.append (type.type_name)

   # -- intruzivni seznamy (kompatibilita se starym gramem) --

   def collectNonterminals (self, expr, result) :
       for alt in expr.alternatives :
           for item in alt.items :
              if isinstance (item, Ebnf) :
                 self.collectNonterminals (item.expr, result)
              elif isinstance (item, Nonterminal) :
                 result.append (item)

   def ensureLists (self, grammar) :
       # seznamy se pocitaji jednou; entry metody (parserHeader/parserCode/
       # productHeader/productCode) je potrebuji jiz pred parserFromRules
       if not hasattr (self, "list_pair_ok") :
          self.setupLists (grammar)

   def setupLists (self, grammar) :
       # <add> v pravidle => vlastnik seznamu (rule.rule_type) a prvek
       self.list_owner = { }    # vlastnik -> prvek (posledni)
       self.list_owners = { }   # prvek -> mnozina vlastniku (prvek muze byt ve vic seznamech)
       self.list_elems = { }    # vlastnik -> mnozina prvku
       for rule in grammar.rules :
          items = [ ]
          self.collectNonterminals (rule.expr, items)
          for item in items :
             if item.add and item.rule_ref != None :
                owner = rule.rule_type
                elem = item.rule_ref.rule_type
                if owner == "" or elem == "" :
                   continue
                self.list_owner [owner] = elem
                self.list_owners.setdefault (elem, set ()).add (owner)
                self.list_elems.setdefault (owner, set ()).add (elem)
       # intruzivni cleny maji smysl jen pro jednoznacne dvojice (vlastnik,
       # prvek): prvek ve vic seznamech nema jedine up, takovy par se vrati
       # k obycejnemu poli items (vector) jako pred zavedenim seznamu
       self.list_pair_ok = { }  # (vlastnik, prvek) -> bool
       for owner, elems in self.list_elems.items () :
          ok = all (len (self.list_owners.get (elem, set ())) == 1 for elem in elems)
          for elem in elems :
             self.list_pair_ok [(owner, elem)] = ok

   def listPairOk (self, owner, elem) :
       return self.list_pair_ok.get ((owner, elem), False)

   def listUpType (self, grammar, cls) :
       # typ up: jediny vlastnik seznamu, kde se cls vyskytuje
       owners = self.list_owners.get (cls, None)
       if owners == None or len (owners) != 1 :
          return ""
       owner = next (iter (owners))
       if not self.listPairOk (owner, cls) :
          return ""
       return owner

   def declareListMembers (self, grammar, type) :
       cls = type.type_name
       owner = ""
       if self.listPairOk (cls, self.list_owner.get (cls, "")) :
          owner = self.list_owner.get (cls, "")   # prvek seznamu (vlastnik)
       elem = self.listUpType (grammar, cls)       # vlastnik (prvek seznamu)
       cls = type.type_name

       if owner != "" :
          # trida je vlastnik seznamu: first/last + prace se seznamem
          self.putLn ("   " + owner + " * first = nullptr;")
          self.putLn ("   " + owner + " * last = nullptr;")
          self.putLn ("   void syncItems ();")
          self.putLn ("   void link_item (" + owner + " * item, " + owner + " * bef, " + owner + " * aft);")
          self.putLn ("   void insertFirst (" + owner + " * item);")
          self.putLn ("   void add (" + owner + " * item);")
          self.putLn ("   void removeItem (" + owner + " * item);")
          self.putLn ("   void removeAll ();")
          self.putLn ()

       if elem != "" :
          # trida je prvek seznamu: prev/next/up + vlozeni/vyjmuti
          self.putLn ("   " + elem + " * up = nullptr;")
          self.putLn ("   " + cls + " * prev = nullptr;")
          self.putLn ("   " + cls + " * next = nullptr;")
          self.putLn ("   void insertBefore (" + cls + " * item);")
          self.putLn ("   void insertAfter (" + cls + " * item);")
          self.putLn ("   void remove ();")
          self.putLn ()

   def implementListMethods (self, grammar) :
       # definice se generuji az za vsemi tridami (uplne typy)
       for type in grammar.struct_list :
          cls = type.type_name
          owner = ""
          if self.listPairOk (cls, self.list_owner.get (cls, "")) :
             owner = self.list_owner.get (cls, "")   # prvek
          elem = self.listUpType (grammar, cls)      # vlastnik

          if owner != "" :
             self.putLn ("void " + cls + "::syncItems ()")
             self.putLn ("{")
             self.putLn ("   items.clear ();")
             self.putLn ("   for (" + owner + " * p = first; p != nullptr; p = p->next) items.add (p);")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::link_item (" + owner + " * item, " + owner + " * bef, " + owner + " * aft)")
             self.putLn ("{")
             self.putLn ("   if (item == nullptr) return;")
             self.putLn ("   item->prev = bef;")
             self.putLn ("   item->next = aft;")
             self.putLn ("   item->up = this;")
             self.putLn ("   if (bef == nullptr) first = item;")
             self.putLn ("   else bef->next = item;")
             self.putLn ("   if (aft == nullptr) last = item;")
             self.putLn ("   else aft->prev = item;")
             self.putLn ("   syncItems ();")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::insertFirst (" + owner + " * item)")
             self.putLn ("{")
             self.putLn ("   link_item (item, nullptr, first);")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::add (" + owner + " * item)")
             self.putLn ("{")
             self.putLn ("   if (item == nullptr) return;")
             self.putLn ("   item->prev = last;")
             self.putLn ("   item->next = nullptr;")
             self.putLn ("   item->up = this;")
             self.putLn ("   if (last == nullptr) first = item;")
             self.putLn ("   else last->next = item;")
             self.putLn ("   last = item;")
             self.putLn ("   items.add (item);")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::removeItem (" + owner + " * item)")
             self.putLn ("{")
             self.putLn ("   if (item == nullptr || item->up != this) return;")
             self.putLn ("   if (item->prev == nullptr) first = item->next;")
             self.putLn ("   else item->prev->next = item->next;")
             self.putLn ("   if (item->next == nullptr) last = item->prev;")
             self.putLn ("   else item->next->prev = item->prev;")
             self.putLn ("   item->prev = nullptr;")
             self.putLn ("   item->next = nullptr;")
             self.putLn ("   item->up = nullptr;")
             self.putLn ("   syncItems ();")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::removeAll ()")
             self.putLn ("{")
             self.putLn ("   " + owner + " * p = first;")
             self.putLn ("   while (p != nullptr)")
             self.putLn ("   {")
             self.putLn ("      " + owner + " * t = p;")
             self.putLn ("      p = p->next;")
             self.putLn ("      t->prev = nullptr;")
             self.putLn ("      t->next = nullptr;")
             self.putLn ("      t->up = nullptr;")
             self.putLn ("      delete t;")
             self.putLn ("   }")
             self.putLn ("   first = nullptr;")
             self.putLn ("   last = nullptr;")
             self.putLn ("   items.clear ();")
             self.putLn ("}")
             self.putLn ()

          if elem != "" :
             self.putLn ("void " + cls + "::insertBefore (" + cls + " * item)")
             self.putLn ("{")
             self.putLn ("   if (up != nullptr) up->link_item (item, prev, this);")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::insertAfter (" + cls + " * item)")
             self.putLn ("{")
             self.putLn ("   if (up != nullptr) up->link_item (item, this, next);")
             self.putLn ("}")
             self.putLn ()
             self.putLn ("void " + cls + "::remove ()")
             self.putLn ("{")
             self.putLn ("   if (up != nullptr) up->removeItem (this);")
             self.putLn ("}")
             self.putLn ()

   def auxMethodsVala (self, grammar, type) :
       # properties/subitems/type_name inline ve tride (vala nema .h/.cpp);
       # prochazeni AST pro stromy ve vala-view
       cls = type.type_name
       super_name = type.super_type.type_name if type.super_type != None else ""
       virtual = super_name == ""
       override = super_name != ""

       self.put_func ("properties", cls = cls, virtual = virtual, override = override)
       self.put_param ("prop", "PropertyIfc")
       self.put_func_body ()
       if override :
          self.putLn ("base.properties (prop);")
       for field in type.field_list :
          name = field.field_name
          if field.is_list and name == "items" :
             continue   # seznam se vypisuje v subitems
          if field.is_bool :
             self.putLn ("prop.add_bool (" + self.quote (name) + ", this." + name + ");")
          elif field.is_enum :
             self.putLn ("prop.add_string (" + self.quote (name) + ", " + self.enumConvName (grammar, field.field_type) +
                         " (this." + name + "));")
          elif field.is_short or field.is_ushort :
             self.putLn ("prop.add_unsigned_short (" + self.quote (name) + ", this." + name + ");")
          elif field.is_tiny or field.is_utiny :
             self.putLn ("prop.add_unsigned_char (" + self.quote (name) + ", this." + name + ");")
          elif field.is_long or field.is_ulong :
             self.putLn ("prop.add_long_long (" + self.quote (name) + ", this." + name + ");")
          elif field.is_str :
             self.putLn ("prop.add_string (" + self.quote (name) + ", this." + name + ");")
          elif field.is_int :
             self.putLn ("prop.add_int (" + self.quote (name) + ", this." + name + ");")
          elif field.is_list :
             # vala: pole je [] - properties ukazi pocet prvku
             self.putLn ("prop.add_int (" + self.quote (name) + ", this." + name + ".length);")
          elif field.field_type in grammar.struct_dict :
             self.putLn ("prop.add_pointer (" + self.quote (name) + ", this." + name + ");")
          else :
             self.putLn ("prop.add_unknown (" + self.quote (name) + ");")
       self.put_func_end ()

       self.put_func ("subitems", cls = cls, virtual = virtual, override = override)
       self.put_param ("tree", "TreeIfc")
       self.put_func_body ()
       if override :
          self.putLn ("base.subitems (tree);")
       # poduzly z gramatiky (jako v implementAuxMethods): ukazatele na
       # struktury, ktere naplni pravidla; pole z bloku < struct ... { } >
       # (hidden) jsou zpetne odkazy - walkery by se zacyklily
       for field in type.field_list :
          if field.hidden or field.is_list :
             continue
          if field.field_type in grammar.struct_dict :
             name = field.field_name
             self.putLn ("if (this." + name + " != null)")
             self.putLn ("   tree.add (" + self.quote (name) + ", this." + name + ");")
       # prvky seznamu: pole items (intruzivni cleny first/next se pro
       # vala negeneruji, pole items ma kazdy vlastnik seznamu)
       for field in type.field_list :
          if field.is_list and field.field_name == "items" :
             elem = self.subst (grammar, field.field_type)
             self.putLn ("foreach (weak " + elem + " subitem in this.items)")
             self.putLn ("   tree.add (\"item\", subitem);")
             break
       self.put_func_end ()

       self.put_func ("type_name", type = "string", cls = cls, virtual = virtual, override = override)
       self.put_func_body ()
       self.put_return (self.quote (cls))
       self.put_func_end ()
       self.empty_line ()

   def auxMethodsPascal (self, grammar, type) :
       # properties/subitems/type_name pro stromy AST (lang/pascal/view), jako auxMethodsVala
       cls = type.type_name
       super_name = type.super_type.type_name if type.super_type != None else ""
       virtual = super_name == ""
       override = super_name != ""

       self.put_func ("properties", cls = cls, virtual = virtual, override = override)
       self.put_param ("prop", "PropertyIfc")
       self.put_func_body ()
       if override :
          self.putLn ("inherited properties (prop);")
       for field in type.field_list :
          name = field.field_name
          q = self.quote (name)
          if field.is_list and name == "items" :
             continue   # seznam se vypisuje v subitems
          if field.is_bool :
             self.putLn ("prop.add_bool (" + q + ", self." + name + ");")
          elif field.is_enum :
             self.putLn ("prop.add_string (" + q + ", GetEnumName (TypeInfo (" + field.field_type +
                         "), ord (self." + name + ")));")
          elif field.is_str :
             self.putLn ("prop.add_string (" + q + ", self." + name + ");")
          elif field.is_int or field.is_short or field.is_ushort or field.is_tiny or field.is_utiny or \
               field.is_long or field.is_ulong or field.is_uint :
             self.putLn ("prop.add_int (" + q + ", self." + name + ");")
          elif field.is_list :
             self.putLn ("prop.add_int (" + q + ", length (self." + name + "));")
          elif field.field_type in grammar.struct_dict :
             self.putLn ("prop.add_pointer (" + q + ", self." + name + ");")
          else :
             self.putLn ("prop.add_unknown (" + q + ");")
       self.put_func_end ()

       self.put_func ("subitems", cls = cls, virtual = virtual, override = override)
       self.put_param ("tree", "TreeIfc")
       has_items = False
       for field in type.field_list :
          if field.is_list and field.field_name == "items" :
             has_items = True
       if has_items :
          self.put_local ("int", "i")
       self.put_func_body ()
       if override :
          self.putLn ("inherited subitems (tree);")
       # poduzly: ukazatele na struktury (ne skryte zpetne odkazy), prvky seznamu items
       for field in type.field_list :
          if field.hidden or field.is_list :
             continue
          if field.field_type in grammar.struct_dict :
             name = field.field_name
             self.putLn ("if self." + name + " <> nil then tree.add (" + self.quote (name) + ", self." + name + ");")
       if has_items :
          self.putLn ("for i := 0 to high (self.items) do tree.add ('item', self.items [i]);")
       self.put_func_end ()

       self.put_func ("type_name", type = "string", cls = cls, virtual = virtual, override = override)
       self.put_func_body ()
       self.putLn ("result := " + self.quote (cls) + ";")
       self.put_func_end ()
       self.empty_line ()

   def declareAuxInterfacesPascal (self, grammar) :
       "TreeIfc/PropertyIfc pro Pascal (abstraktni tridy)"
       self.putLn ("TreeIfc = class")
       self.putLn ("public")
       self.putLn ("   procedure add (name: string; value: " + self.base_name + "); virtual; abstract;")
       self.putLn ("end;")
       self.putLn ()
       self.putLn ("PropertyIfc = class")
       self.putLn ("public")
       self.putLn ("   procedure add_int (name: string; value: int64); virtual; abstract;")
       self.putLn ("   procedure add_bool (name: string; value: boolean); virtual; abstract;")
       self.putLn ("   procedure add_string (name: string; value: string); virtual; abstract;")
       self.putLn ("   procedure add_pointer (name: string; value: " + self.base_name + "); virtual; abstract;")
       self.putLn ("   procedure add_unknown (name: string); virtual; abstract;")
       self.putLn ("end;")
       self.putLn ()

   def implementAuxMethods (self, grammar) :
       # properties/subitems/type_name jako ve starem cmm_data.cpp
       for type in grammar.struct_list :
          cls = type.type_name
          super_name = type.super_type.type_name if type.super_type != None else ""
          self.putLn ("void " + cls + "::properties (PropertyIfc * prop)")
          self.putLn ("{")
          if super_name != "" :
             self.putLn ("   " + super_name + "::properties (prop);")
          for field in type.field_list :
             name = field.field_name
             if field.is_list and name == "items" :
                continue   # seznam se vypisuje v subitems
             if field.is_bool :
                self.putLn ("   prop->add_bool (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_enum :
                self.putLn ("   prop->add_string (" + self.quote (name) + ", " + self.enumConvName (grammar, field.field_type) +
                            " (this->" + name + "));")
             elif field.is_short or field.is_ushort :
                self.putLn ("   prop->add_unsigned_short (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_tiny or field.is_utiny :
                self.putLn ("   prop->add_unsigned_char (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_long or field.is_ulong :
                self.putLn ("   prop->add_long_long (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_str :
                self.putLn ("   prop->add_string (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_int :
                self.putLn ("   prop->add_int (" + self.quote (name) + ", this->" + name + ");")
             elif field.is_list :
                self.putLn ("   prop->add_unknown (" + self.quote (name) + ");")
             elif field.field_type in grammar.struct_dict :
                self.putLn ("   prop->add_pointer (" + self.quote (name) + ", this->" + name + ");")
             else :
                self.putLn ("   prop->add_unknown (" + self.quote (name) + ");")
          self.putLn ("}")
          self.putLn ()
          self.putLn ("void " + cls + "::subitems (TreeIfc * tree)")
          self.putLn ("{")
          if super_name != "" :
             self.putLn ("   " + super_name + "::subitems (tree);")
          # poduzly z gramatiky (jako gram): ukazatele na struktury, ktere naplni pravidla;
          # pole jen z bloku < struct ... { } > (hidden: item_decl, item_type, ...) jsou
          # zpetne odkazy a pomocne udaje - walkery (comp.cc, cmm-classes.cc) by se zacyklily
          for field in type.field_list :
             if field.hidden or field.is_list :
                continue
             if field.field_type in grammar.struct_dict :
                name = field.field_name
                self.putLn ("   if (" + name + " != nullptr)")
                self.putLn ("      tree->add (" + self.quote (name) + ", " + name + ");")
          # prvky seznamu: pole items (Sequence <T *>, vzdy vyplnene
          # parserem); intruzivni first/next nejsou u prvku ve vice
          # seznamech (listPairOk) a potom by deti chybelo
          # gram (old_lists): the elements by first / next - the passes of the compiler (comp.cc,
          # lowering) link and unlink the elements there, the field items is then not up to date
          # (a statement moved by a pass was visited at its old place too, and walkers looped)
          list_elem = ""
          if self.old_lists and self.cpp and self.listPairOk (cls, self.list_owner.get (cls, "")) :
             list_elem = self.list_owner.get (cls, "")
          for field in type.field_list :
             if field.is_list and field.field_name == "items" and list_elem != "" :
                self.putLn ("   for (" + list_elem + " * subitem = this->first; subitem != nullptr; subitem = subitem->next)")
                self.putLn ("      tree->add (\"item\", subitem);")
                break
             if field.is_list and field.field_name == "items" :
                self.putLn ("   for (int subitem_inx = 0; subitem_inx < this->" +
                            field.field_name + ".size (); subitem_inx++)")
                self.putLn ("      tree->add (\"item\", this->" + field.field_name +
                            ".get (subitem_inx));")
                break
          self.putLn ("}")
          self.putLn ()
          self.putLn ("string " + cls + "::type_name ()")
          self.putLn ("{")
          self.putLn ("   return \"" + cls + "\";")
          self.putLn ("}")
          self.putLn ()

   def declareStructures (self, grammar) :
       self.setupLists (grammar)
       for type in grammar.struct_list :
           self.add_conv (grammar, type)
       if self.rust :
          self.composeStructures (grammar)
       for type in grammar.struct_list :
           if not type.skip_decl : # skip Rust composed types
              self.declareStruct (grammar, type)
              continue
           # preskocena trida (substitovana): jeji enumy se preceji maji
           # prevest na text - properties () jinych trid je pouziva
           for enum_name in type.enums :
              self.declareEnumToString (grammar, type.enums [enum_name])
       for t in grammar.typedef_list :
           if t.old_name != "" :
              self.put_typedef (t.old_name, t.new_name)
           else :
              self.put_class_forw (t.new_name)
       self.empty_line ()

   def implementStructures (self, grammar) :
       for type in grammar.struct_list :
           self.put_method_implementations (type.type_name)

   def declareStruct (self, grammar, type) :
       if type.super_type != None :
          super_name = type.super_type.type_name
       elif type.type_name != self.base_name:
          super_name = self.base_name
       else :
          super_name = ""

       if self.rust :
          # Option <Box <...>> field tests (param.body != None) compare
          # the composed record; Clone is handy for by-value helpers
          self.putLn ("#[derive(Clone, PartialEq)]")

       self.put_class (type.type_name, above = super_name)
       self.put_public ()

       "field declaration"
       for field in type.field_list :
          field_type = ""
          if getattr (field, 'is_raw', False) :
             # nezname pole (napr. Memory mem) - typ se emituje beze zmeny
             field_type = field.field_type
          elif field.is_bool :
             field_type = "bool"
          elif field.is_enum :
             field_type = field.field_type
          elif field.is_utiny :
             field_type = "unsigned char"
          elif field.is_tiny :
             field_type = "signed char"
          elif field.is_ushort :
             field_type = "unsigned short"
          elif field.is_short :
             field_type = "short"
          elif field.is_uint :
             field_type = "unsigned int"
          elif field.is_int :
             field_type = "int"
          elif field.is_ulong :
             field_type = "unsigned long long"
          elif field.is_long :
             field_type = "long long"
          elif field.is_str :
             field_type = "string"
          elif field.is_ptr :
             field_type = self.pointer_permanent (self.subst (grammar, field.field_type))
          elif field.is_list :
             if self.sequence_lists and self.cpp :
                field_type = "Sequence < " + self.pointer (self.subst (grammar, field.field_type)) + " >"
             else :
                field_type = self.vector (self.pointer (self.subst (grammar, field.field_type)))
          else :
             # Reference-like field. An untyped pointer ('ptr' / the bare
             # '*') substitutes to nothing or to 'ptr'/'void' — use the
             # base class so e.g. Java does not get an illegal
             # 'public void field;'. C++ keeps void * (boef: cmm addr).
             elem = self.subst (grammar, field.field_type)
             if elem in ("", "ptr", "void") and not self.cpp :
                elem = self.base_name
             if elem == "ptr" :
                # cmm.g: pole typu ptr je neurcity ukazatel (cmm addr),
                # samostatny typ ptr zadny runtime nedefinuje
                elem = "void"
             field_type = self.pointer_permanent (elem)

          name = field.field_name
          if field.composed_name != "" :
             name = field.composed_name
          name = self.identifier (name)

          self.put_member (field_type, name)
       self.empty_line ()

       # rucne psane cleny tridy (metody, Dictionary <...>): --gram-compat je
       # cte z tela struct v gramatice (type.raw_members), jinak soubor <Class>.inc
       if self.gram_compat :
          for text in getattr (type, "raw_members", [ ]) :
             self.putLn (text)
          if len (getattr (type, "raw_members", [ ])) > 0 :
             self.empty_line ()
       elif self.members_dir != "" :
          inc_file = os.path.join (self.members_dir, type.type_name + ".inc")
          if os.path.isfile (inc_file) :
             self.putLn ("#include " + self.quote (self.members_include + "/" + type.type_name + ".inc"))
             self.empty_line ()

       # intruzivni seznamy (first/last/prev/next/up) jako ve starem gramu
       if self.old_lists and self.cpp :
          self.declareListMembers (grammar, type)

       if self.old_aux and self.cpp :
          self.putLn ("   virtual void properties (PropertyIfc * prop);")
          self.putLn ("   virtual void subitems (TreeIfc * tree);")
          self.putLn ("   virtual string type_name ();")
          self.putLn ()

       "constructor"
       # self.put_public ()
       cls = type.type_name
       self.put_func (type.type_name, constructor = True, cls = cls, inline = True)
       for field in type.field_list :
           if getattr (field, 'is_raw', False) and not (self.rust and field.is_enum) :
              continue # ma vlastni konstruktor (napr. Memory)
           # the type's own tag is set below; every other field is listed
           # in the constructor. A Rust struct literal must name all
           # fields, so the tags are initialized there too.
           if field.field_name != type.tag_name or self.rust :
              if field.is_bool :
                 value = "false"
              elif field.is_enum :
                 value = field.field_type + " (0)"
                 if len (field.enum_type.values) != 0 :
                    if self.csharp or self.java or self.vala :
                       value = field.field_type + "." + field.enum_type.values[0]
                    elif self.rust :
                       value = field.field_type + "::" + field.enum_type.values[0]
                 elif self.vala :
                    # empty enum got a placeholder 'none' value for Vala
                    value = field.field_type + ".none"
                 elif self.rust :
                    # ... and for Rust
                    value = field.field_type + "::none"
                 if self.js :
                    # JS enums are plain global integers, not callable
                    value = "0"
              elif field.is_utiny :
                 value = "0"
              elif field.is_tiny :
                 value = "0"
              elif field.is_ushort :
                 value = "0"
              elif field.is_short :
                 value = "0"
              elif field.is_uint :
                 value = "0"
              elif field.is_int :
                 value = "0"
              elif field.is_ulong :
                 value = "0"
              elif field.is_long :
                 value = "0"
              elif field.is_str :
                 value = self.quote ("") + self.string_suffix
              elif field.is_ptr :
                 value = self.null
              elif field.is_list :
                 if self.vala :
                    # plain array: new T [] { }
                    value = "new " + self.vector (self.pointer (field.field_type)) + " { }"
                 elif self.csharp or self.java :
                    value = "new " + self.vector (self.pointer (field.field_type)) + " ()"
                 elif self.rust :
                    value = "Vec::<Box<" + self.subst (grammar, field.field_type) + ">>::new()"
                 elif self.js :
                    value = "[]"
                 elif self.pascal :
                    value = "nil" # empty dynamic array
                 else :
                    value = "" # C/C++: default-initialized member
              else :
                 # reference-like field (ptr / struct reference): default
                 # is the language's null — an empty value would emit the
                 # invalid "field =;" outside C/C++ initializer lists.
                 value = self.null
              self.put_init (self.identifier (field.composed_name), value)
       "constructor body"
       self.put_func_body ()
       if type.tag_name != "" :
          self.put_assign (self.access + type.tag_name, self.enumItem (grammar, type.tag_value))
       self.put_func_end ()

       "conversion"
       if not self.rust :
          for c in type.conv_list :
             self.put_func ("conv_"  + c, self.pointer (c), virtual=True, cls = cls, inline = True)
             self.put_func_body ()
             self.put_return (self.null)
             self.put_func_end ()
             # stare jmeno z gramu: toSimpleDecl misto conv_CmmSimpleDecl
             if self.old_conv and self.cpp :
                self.put_func (self.old_conv_name (c), self.pointer (c), virtual=True, cls = cls, inline = True)
                self.put_func_body ()
                self.put_return (self.null)
                self.put_func_end ()

          if type.super_type != "" :
             c = type.type_name

             over = False
             # the conv_ declaration lives on the ROOT of the hierarchy
             # (add_conv walks up), so "override" must be decided against
             # every ancestor, not just the direct superclass — otherwise
             # C#/Vala/Pascal emit "virtual" and the method HIDES the base
             # version instead of overriding it (conv_ then returns null)
             s = type.super_type
             while s != None and s != "" :
                if c in s.conv_list :
                   over = True
                s = s.super_type

             self.put_func ("conv_" + c, self.pointer (c), override = over, virtual = not over, cls = cls, inline = True)
             self.put_func_body ()
             self.put_return (self.this)
             self.put_func_end ()

             if self.old_conv and self.cpp :
                self.put_func (self.old_conv_name (c), self.pointer (c), override = over, virtual = not over, cls = cls, inline = True)
                self.put_func_body ()
                self.put_return (self.this)
                self.put_func_end ()

       if self.rust :
          self.put_class_end ()
          self.send ("impl")
          self.send (type.type_name)
          self.new_line ()
          self.put_begin ()

       # properties/subitems/type_name inline ve tride (vala) - pred
       # put_method_declarations, ktere pro vala funkce z tridy vypisuje
       if self.vala and self.old_aux :
          self.auxMethodsVala (grammar, type)
       if self.pascal and self.old_aux :
          self.auxMethodsPascal (grammar, type)

       self.put_method_declarations (type.type_name)

       "end of class"
       self.put_class_end ()

   # -----------------------------------------------------------------------

   def executeMethod (self, grammar, func_dict, rule_name, no_param = False) :
       if rule_name in func_dict :
          method_name = func_dict [rule_name]
          if no_param :
             self.putLn (self.access + method_name + self.call + ";")
          elif self.rust :
             # the custom methods take the record by reference
             self.putLn (self.access + method_name + " (& result);")
          else :
             self.putLn (self.access + method_name + " (result);")

   def declareAuxInterfaces (self, grammar) :
       "TreeIfc/PropertyIfc pro vala (C++ je bere z runtime hlavicky)"
       self.putLn ("public interface TreeIfc")
       self.putLn ("{")
       self.putLn ("   public abstract void add (string name, " + self.base_name + " value);")
       self.putLn ("}")
       self.putLn ()
       self.putLn ("public interface PropertyIfc")
       self.putLn ("{")
       self.putLn ("   public abstract void add_int (string name, int value);")
       self.putLn ("   public abstract void add_long_long (string name, int64 value);")
       self.putLn ("   public abstract void add_unsigned_short (string name, ushort value);")
       self.putLn ("   public abstract void add_unsigned_char (string name, uchar value);")
       self.putLn ("   public abstract void add_bool (string name, bool value);")
       self.putLn ("   public abstract void add_string (string name, string value);")
       self.putLn ("   public abstract void add_pointer (string name, " + self.base_name + " value);")
       self.putLn ("   public abstract void add_unknown (string name);")
       self.putLn ("}")
       self.putLn ()

   def declareStack (self, grammar) :
       # zasobnik vytvorenych uzlu (with_stack): uzel se pushuje tesne za
       # storeLocation a popuje pri ulozeni do nadrazeneho uzlu; po chybe
       # na zasobniku zbydou uzly mimo strom (uvolneni pameti, zobrazeni
       # AST stavu pred chybou)
       self.putLn ("   // code")
       self.putLn ("   public:")
       self.putLn ("      Sequence < " + self.base_name + " * > stack;")
       self.putLn ("      void stack_push (CmmBasic * data) { stack.push (data); }")
       self.putLn ("      void stack_pop () { stack.pop (); }")
       self.putLn ()

   def declareCustomMethods (self, grammar) :
       for m in grammar.method_list :
          type = ""
          if m.is_bool :
             type = "bool"
          self.put_func (m.method_name, type = type, virtual = True, cls = self.class_name)
          # metoda bez parametru ({ m () }?, { m }?) se deklaruje bez item -
          # stejne ji vola condition () a stejne ji definuje cmm_comp.py
          # (is_signal_slot (self) bez parametru)
          if not m.no_param and m.param_type != "" :
             if self.rust :
                # semantic predicates only inspect the record
                self.put_param ("item", "& " + self.pointer (self.subst (grammar, m.param_type)))
             elif getattr (m, "reference", False) :
                # gram execute_on_new: parametr je reference (CmmExpr * & item) -
                # hook muze uzel nahradit (parser_operator_expr)
                self.put_param ("item", self.pointer (self.subst (grammar, m.param_type)), ref = True)
             else :
                self.put_param ("item", self.pointer (self.subst (grammar, m.param_type)))
          self.put_func_body ()
          if m.is_bool :
             self.put_return ("false")
          self.put_func_end ()

   # -----------------------------------------------------------------------

   def tokenToText (self) :
       "jmeno konverze symbol -> text (split: conv jako v gramu)"
       return "conv" if self.split_outputs else "tokenToString"

   def currentClass (self) :
       "trida, do ktere se zrovna registruji metody (parser, pri rozdelenem vystupu i lexer)"
       return self.owner_class if self.owner_class != "" else self.class_name

   def declareSymbols (self, grammar) :
       if self.cpp :
          # symboly jako v gram: static const CmmSymbol IDENT = 1; uvnitr tridy
          # (konstanty musi byt ve tride, aby prekryly MixedInput::IDENT atd.)
          self.putLn ("typedef int " + self.symbol_name + ";")
          return
       self.put_enum (self.symbol_name)
       for symbol in grammar.symbols :
           self.put_enum_item (symbol.ident)
       self.put_enum_end ()

   # -----------------------------------------------------------------------

   def convertTerminals (self, grammar) :
       self.put_func (self.tokenToText (), cls = self.currentClass (), type = "string")
       self.put_param ("value", self.symbol_name)
       self.put_func_body ()

       for symbol in grammar.symbols :
           self.put_if ()
           self.send ("ord (value)" if self.pascal else "value")
           self.send (self.equal)
           if self.csharp or self.java :
              self.send (self.symbol_name + "." + grammar.symbols [symbol.inx].ident)
           elif self.rust :
              self.send (self.symbolItem (symbol.ident))
           else :
              self.send (str (symbol.inx))
           self.put_then ()
           self.put_begin (only_one = True)
           if self.rust :
              self.put_return (self.quote (symbol.alias) + self.string_suffix)
           else :
              self.put_return (self.quote (symbol.alias))
           self.put_end (only_one = True)

       if self.rust :
          self.put_return (self.quote ("<unknown symbol>") + self.string_suffix)
       else :
          self.put_return (self.quote ("<unknown symbol>"))
       self.put_func_end ()

   # --------------------------------------------------------------------------

   def tokenKindField (self) :
       # Rust parser does not inherit the scanner: the token kind lives in
       # the inner Lexer, the grammar symbol in the parser itself
       if self.rust :
          return self.nested + "tokenKind"
       return self.access + "tokenKind"

   def tokenKindValue (self, name) :
       if self.rust :
          return "TokenKind::" + name
       return self.nested + name

   def declareTranslate (self) :
       # Vala: Lexer.nextToken () calls the virtual translate ();
       # the generated parser overrides it
       self.put_func ("translate", cls = self.currentClass (), override = self.vala or self.pascal or self.csharp)   # Lexer.translate is virtual
       self.put_func_body ()

       self.put_if ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("nameToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("IDENT"))
       self.putLn (self.access + "lookupKeyword" + self.call + ";")
       self.put_end ()

       self.send ("else")
       self.put_if ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("numberToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("NUMBER"))
       self.put_end ()

       # realna cisla (2.5, 1e6, 0.1f) - bez tohoto vetve by byla separator
       self.send ("else")
       self.put_if ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("realToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("REAL_NUMBER"))
       self.put_end ()

       self.send ("else")
       self.put_if  ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("charToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("CHAR_LITERAL"))
       self.put_end ()

       self.send ("else")
       self.put_if ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("stringToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("STRING_LITERAL"))
       self.put_end ()

       self.send ("else")
       self.put_if ()
       self.send (self.tokenKindField () + self.equal + self.tokenKindValue ("eofToken"))
       self.put_then ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("NONE"))
       self.put_end ()

       self.putLn ("else")
       self.new_line ()
       self.put_begin ()
       self.put_assign (self.access + self.token_name, self.symbolItem ("separator"))
       self.putLn (self.access + "processSeparator" + self.call + ";")
       self.put_end ()

       self.put_func_end ()

   # --------------------------------------------------------------------------

   def declareIsSymbol (self, grammar) :
       self.put_func ("isSymbol", type = "bool", cls = self.class_name, inline = True)
       self.put_param ("sym", self.symbol_name)
       self.put_func_body ()
       self.put_return (self.access + self.token_name + self.equal +"sym")
       self.put_func_end ()

       self.put_func ("checkSymbol", cls = self.class_name, inline = True)
       self.put_param ("sym", self.symbol_name)
       self.put_func_body ()
       self.put_if ()
       self.send (self.access + self.token_name + self.unequal +"sym")
       self.put_then ()
       self.put_begin ()
       if self.rust :
          # String + String is not defined; tokenToString already returns
          # a String, the literal is &str. The message goes through a local
          # so that stop () borrows self only once.
          self.putLn ("let msg = " + self.access + self.tokenToText () + " (sym) + " + self.quote (" expected") + ";")
          self.putLn (self.access + "stop (msg);")
       else :
          self.putLn (self.access + "stop (" + self.access + self.tokenToText () + " (sym)" + self.string_suffix + " + " + self.quote (" expected") + self.string_suffix + ");")
       self.put_end (semicolon = True)
       if self.rust :
          self.putLn (self.access + "nextToken" + self.call + ";")
       elif self.cpp and self.token_inherited :
          # parser dedi lexerovou bazi (EnvInput z utils/textio): token se cte
          # pres frontu (mark/rewind) - advance () jako gram; nextToken () cte
          # primo z lexeru a odlozene parsovani (deferred body) by ztratilo tokeny
          self.putLn (self.nested + "advance" + self.call + ";")
       else :
          self.putLn (self.nested + "nextToken" + self.call + ";")
       self.put_func_end ()

       self.put_func ("testSymbols", type = "bool", cls = self.class_name, inline = True)
       # The parameter type must match how condition () emits the set_N
       # tables in this language (short[] in Java/C#, array of byte in
       # Pascal, const unsigned char in C/C++).
       if self.rust :
          cnt = int ((grammar.symbol_cnt + 7) / 8)
          self.put_param ("table", "[u8;" + str (cnt) + "]")
       elif self.vala :
          self.put_param ("table", "uchar", array = True)
       elif self.java :
          self.put_param ("table", "short", array = True)
       elif self.csharp :
          self.put_param ("table", "byte", array = True)
       elif self.pascal :
          self.put_param ("table", "array of byte")
       else :
          self.put_param ("table", "const unsigned char", array = True)
       self.put_func_body ()
       # token is an enum in the typed targets; arithmetic needs the
       # underlying integer (Java/C#/Vala cast, Pascal ord, Rust as-cast).
       if self.java :
          tok = self.nested + "token.ordinal ()"
       elif self.csharp or self.vala :
          tok = "(int) " + self.nested + "token"
       elif self.rust :
          # the grammar symbol is the parser's own "token" (the scanner's
          # token kind is a different enum); Vec/array indices are usize
          tok = self.access + "token as i32"
       elif self.pascal :
          tok = "ord (" + self.nested + "token)"
       else :
          tok = self.nested + self.token_name
       if self.js :
          # JavaScript "/" is float division (table [10.375] is undefined):
          # the byte index and the bit come from bit operations instead
          self.put_local ("int", "pos", "((" + tok + ") >> 3)")
          self.put_local ("int", "bit", "((" + tok + ") & 7)")
       else :
          self.put_local ("int", "pos", tok + self.div + "8")
          self.put_local ("int", "bit", tok + self.mod + "8")
       if self.rust :
          bit_test = "(table [(pos) as usize] & (1u8 " + self.shl + "(bit as u32)))" + self.unequal + "0"
       else :
          bit_test = "table [pos] " + self.bit_and + " (1" + self.shl + "bit)"
          if self.java or self.csharp or self.vala or self.pascal :
             bit_test = "(" + bit_test + ")" + self.unequal + "0"
       self.put_return (bit_test)
       self.put_func_end ()

       if not self.split_outputs :
          # pri rozdelenem vystupu je stop () v lexeru (declareStop)
          self.declareStop (grammar)

   # --------------------------------------------------------------------------

   def declareStop (self, grammar) :
       # hlaseni chyby (Unexpected ...) - v lexeru, ze ktereho ho dedi i parser
       self.put_func ("stop", cls = self.currentClass (), inline = True)
       self.put_param ("msg", "string")
       self.put_func_body ()
       self.putLn (self.access + "error (msg);")
       self.put_func_end ()

       self.put_func ("stop", cls = self.currentClass (), inline = True, alt_name = "stop_str")
       self.put_func_body ()
       if self.rust :
          self.putLn ("let msg = " + self.quote ("Unexpected ") + self.string_suffix + " + & " + self.access + self.tokenToText () + " (" + self.access + self.token_name + ");")
          self.putLn (self.access + "stop (msg);")
       else :
          self.putLn (self.access + "stop (" + self.quote ("Unexpected ") + self.string_suffix + " + " + self.access + self.tokenToText () + " (" + self.access + self.token_name + "));")
       self.put_func_end ()

   def declareStoreLocation (self, grammar) :
       self.put_func ("storeLocation", cls = self.currentClass ())
       # the Rust scanner fields are written in place: &mut base record
       self.put_param ("item", self.pointer (self.base_name), ref = self.rust)
       self.put_func_body ()
       self.put_assign ("item" + self.arrow + "src_file", self.nested + "getTokenFileInx" + self.call)
       self.put_assign ("item" + self.arrow + "src_line", self.nested + "getTokenLine" + self.call)
       self.put_assign ("item" + self.arrow + "src_col", self.nested + "getTokenCol" + self.call)
       self.put_func_end ()

   # --------------------------------------------------------------------------

   """
   def declareCollections (self, grammar) :
       num = 0
       for data in grammar.collections :
           cnt = int ((grammar.symbol_cnt + 7) / 8)
           self.put_set_decl ("set_" + str (num), cnt)
   """

   def implementCollections (self, grammar) :
       num = 0
       for data in grammar.collections :

           cnt = int ((grammar.symbol_cnt + 7) / 8)
           self.put_set ("set_" + str (num), cnt)
           sum = 0
           mask = 1
           for inx in range (grammar.symbol_cnt) :
               if data & 1 << inx :
                  sum += mask
               mask = mask << 1

               if mask >= 256 :
                  self.put_set_item (sum)
                  sum = 0
                  mask = 1
           if mask > 1 :
              self.put_set_item (sum)
           self.put_set_end ()

           self.put ("// set_" + str (num) + " : ")
           for inx in range (grammar.symbol_cnt) :
               if data & 1 << inx :
                  self.put (" ")
                  symbol = grammar.symbols [inx]
                  if symbol.text != "" :
                     self.put (symbol.text)
                  else :
                     self.put (self.enumItem (grammar, symbol.ident))
           self.putEol ()
           self.putLn ()
           num = num + 1

   # --------------------------------------------------------------------------

   def findCollection (self, grammar, collection) :
       "collection is set of (at least four) symbols"
       if collection not in grammar.collections :
          error ("Unknown (not registered) collections")
       return grammar.collections.index (collection)

   def condition (self, grammar, ent_result, collection, predicate = None, semantic_predicate = None, test = False) :
       cnt = 0
       for inx in range (grammar.symbol_cnt) :
           if collection & 1 << inx :
              cnt = cnt + 1

       complex = False
       if cnt == 0 :
          # grammar.error ("Empty set")
          # return "nothing"
          code = "" # !?
       elif cnt <= 3 :
          if cnt > 1 :
             complex = True
          code = ""
          start = True
          for inx in range (grammar.symbol_cnt) :
              if collection & 1 << inx :
                 if not start :
                    code = code + self.log_or
                 start = False
                 symbol = grammar.symbols[inx]
                 if symbol.ident != "" and not (self.use_strings and symbol.text != "") :
                    # code = code + "token ==" + symbol.ident
                    code = code + self.access + "isSymbol (" + self.symbolItem (symbol.ident) + ")"
                 else :
                    # tokenTxt is a scanner field
                    text_ref = self.nested if self.rust else self.access
                    code = code + text_ref + "tokenTxt" + self.equal + self.quote (symbol.text)
       else :
          num = self.findCollection (grammar, collection)
          # code = "set_" + str (num) + " [token / 8] & 1 << token % 8"
          code = self.access + "testSymbols (set_" + str (num) + ")"

       if predicate != None :
          if not self.simpleExpression (predicate) :
             if cnt == 0 :
                code =  ""
             elif complex :
                code = "(" + code + ")" + self.log_and
                complex = False
             else :
                code = code + self.log_and
             inx = self.registerPredicateExpression (grammar, predicate)
             code = code + self.access + "test_" + str (inx) + " ()"

       if semantic_predicate != None and not test:
          if code == "" :
             code = ""
          else :
             if complex :
                code = "(" + code + ")"
             code = code + self.log_and
          # metoda deklarovana bez parametru ({ m () }?, { m }?) se vola
          # bez argumentu (jako v toparser.py) - predani result by v vala
          # zpusobilo assertion item != NULL (result je jeste null)
          method = grammar.method_dict.get (semantic_predicate, None)
          if method != None and method.param_type == "" :
             code = code + self.access + semantic_predicate + self.call
          elif self.rust :
             # a method call needs "self." and the record is borrowed
             # (result is still used by the following parser code)
             code = code + self.access + semantic_predicate + " (& " + ent_result + ")"
          elif self.js :
             # JavaScript method calls need the explicit "this."
             code = code + self.access + semantic_predicate + " (" + ent_result + ")"
          else :
             code = code + semantic_predicate + " (" + ent_result + ")"

       return code

   def conditionFromAlternative (self, grammar, ent_result, alt, test = False) :
       code = ""
       done = False
       if alt.continue_alt :
          # semantic predicates inside choose
          for item in alt.items :
              if not done and isinstance (item, Ebnf) :
                 ebnf = item
                 code = self.conditionFromExpression (grammar, ent_result, ebnf.expr, test)
                 done = True
       if not done :
          code = self.condition (grammar, ent_result, alt.first, alt.predicate, alt.semantic_predicate, test)
       return code

   def conditionFromExpression (self, grammar, ent_result, expr, test = False) :
       code = ""
       for alt in expr.alternatives :
           if code != "" :
              code = code + self.log_or
           code = code + self.conditionFromAlternative (grammar, ent_result, alt, test)
       return code

   # -----------------------------------------------------------------------

   def registerPredicateExpression (self, grammar, expr) :
       if expr in grammar.predicates :
          return grammar.predicates.index (expr) + 1
       else :
          grammar.predicates.append (expr)
          return len (grammar.predicates)

   def registerPredicateNonterminal (self, grammar, item) :
       rule = item.rule_ref
       if rule not in grammar.test_dict :
          grammar.test_dict [rule] = True
          grammar.test_list.append (rule)

   def declarePredicates (self, grammar) :
       inx = 1
       for expr in grammar.predicates :
           self.put_func ("test_" + str (inx), type = "bool", cls = self.class_name)
           self.put_func_body ()
           self.put_local ("bool", "result", "true")
           if self.rust :
              self.put_local (self.mark_type, "position", self.access + "mark" + self.call)
           elif self.js :
              # JavaScript method calls need the explicit "this."
              self.put_local (self.mark_type, "position", self.access + "mark" + self.call)
           else :
              self.put_local (self.mark_type, "position", "mark" + self.call)
           self.checkFromExpression (grammar, expr)
           self.putLn (self.access + "rewind (position);")
           self.put_return ("result")
           self.put_func_end ()
           inx = inx + 1

       for rule in grammar.test_list :
           self.testFromRule (grammar, rule)

# --------------------------------------------------------------------------

   def checkFromExpression (self, grammar, expr, reduced = False) :
       cnt = len (expr.alternatives)
       start = True
       stop = False
       for alt in expr.alternatives :
           if cnt > 1 :
              if stop :
                 gram.warning ("Cannot construct alternative condition")
              cond = self.conditionFromAlternative (grammar, alt, test = True)
              if cond == "True" or cond == "" :
                 stop = True
              if stop:
                 self.send ("else")
                 self.new_line ()
              else :
                 if not start :
                    self.send ("else")
                 self.put_if ()
                 self.send (cond)
                 self.put_then ()
              start = False
              self.put_begin ()
           self.checkFromAlternative (grammar, alt, cnt > 1 or reduced)
           if cnt > 1 :
              self.put_end ()
       if cnt > 1 and not stop :
          self.send ("else")
          self.new_line ()
          self.put_begin ()
          self.put_assign ("result", "false")
          self.put_end ()

   def checkFromAlternative (self, grammar, alt, reduced) :
       inx = 1
       for item in alt.items :
           if isinstance (item, Terminal) :
              self.checkFromTerminal (grammar, item, inx == 1 and reduced)
           elif isinstance (item, Nonterminal) :
              self.checkFromNonterminal (grammar, item)
           elif isinstance (item, Ebnf) :
              self.checkFromEbnf (grammar, item)
           inx = inx + 1

   def put_cmp (self, text) :
       "comparison in a condition (Pascal: in parentheses, 'and' binds tighter than '<>')"
       if self.pascal :
          self.send ("(" + text.rstrip (";") + ")")
       else :
          self.put (text)

   def checkFromEbnf (self, grammar, ebnf) :
       if ebnf.mark == '?' :
          self.put_if ()
       elif ebnf.mark == '*' :
          self.put_while ()
       elif ebnf.mark == '+' :
          self.put_while ()

       if ebnf.mark != "" :
          self.put ("result" + self.log_and + "(")
          cond = self.conditionFromExpression (grammar, ebnf.expr, test = True)
          self.send (cond)
          self.put_then ()
          if ebnf.mark == '?' :
             self.put_then ()
          elif ebnf.mark == '*' :
             self.put_do ()
          elif ebnf.mark == '+' :
             self.put_do ()
          self.put_begin ()

       self.checkFromExpression (grammar, ebnf.expr, ebnf.mark != "")

       if ebnf.mark != "" :
          self.put_end (semicolon = True)

   def checkFromNonterminal (self, grammar, item) :
       self.registerPredicateNonterminal (grammar, item)
       self.put_if ()
       self.send ("result")
       self.put_then ()
       self.put_begin ()
       self.put_if ()
       self.send (self.log_not + self.access + "test_" + item.rule_name + self.call)
       self.put_then ()
       self.put_begin ()
       self.put_assign ("result", "false")
       self.put_end ()
       self.put_end (semicolon = True)

   def checkFromTerminal (self, grammar, item, reduced) :
       if not reduced :
          symbol = item.symbol_ref
          self.put_if ()
          self.send ("result" + self.log_and)
          token_ref = self.access if self.rust or self.js else ""
          text_ref = self.nested if self.rust or self.js else ""
          if symbol.ident != "" and (symbol.multiterminal or not self.use_strings or symbol.text == "") :
             self.put_cmp (token_ref + self.token_name + self.unequal + self.symbolItem (symbol.ident))
          elif symbol.text != "" :
             self.put_cmp (text_ref + "tokenTxt" + self.unequal + self.quote (symbol.text))
          else :
             self.put_cmp (self.access + "check (" + str (symbol.inx) + ");")
          self.put_then ()
          self.put_begin ()
          self.put_assign ("result", "false")
          self.put_end (semicolon = True)

       self.put_if ()
       self.send ("result")
       self.put_then ()
       self.put_begin ()
       if self.rust :
          # must go through the parser wrapper, which also updates the
          # grammar symbol from the re-read token kind
          self.putLn (self.access + "nextToken" + self.call + ";")
       else :
          self.putLn (self.nested + "nextToken" + self.call + ";")
       self.put_end (semicolon = True)

   # -----------------------------------------------------------------------

   def testFromRule (self, grammar, rule) :
       self.put_func ("test_" + rule.name, type = "bool", cls = self.class_name)
       self.put_func_body ()
       self.testFromExpression (grammar, rule.expr)
       self.put_return ("true")
       self.put_func_end ()

   def testFromExpression (self, grammar, expr, reduced = False) :
       cnt = len (expr.alternatives)
       start = True
       default = False
       for alt in expr.alternatives :
           if cnt > 1 :
              cond = self.conditionFromAlternative (grammar, alt.entry_result, alt, test = True)
              if not start :
                 self.send ("else")
              if cond == "" :
                 # alternative without tokens (only <set ...>): the default
                 # branch, the following alternatives are never tested
                 default = True
              else :
                 self.put_if ()
                 self.send (cond )
                 self.put_then ()
              start = False
              self.put_begin ()
           self.testFromAlternative (grammar, alt, cnt > 1 or reduced)
           if cnt > 1 :
              self.put_end (semicolon = default)
           if default :
              break
       if cnt > 1 and not default :
          self.send ("else")
          self.put_begin ()
          self.put_return ("false")
          self.put_end (semicolon = True)

   def testFromAlternative (self, grammar, alt, reduced) :
       inx = 1
       for item in alt.items :
           if isinstance (item, Terminal) :
              self.testFromTerminal (grammar, item, inx == 1 and reduced)
           elif isinstance (item, Nonterminal) :
              self.testFromNonterminal (grammar, item)
           elif isinstance (item, Ebnf) :
              self.testFromEbnf (grammar, item)
           inx = inx + 1

   def testFromEbnf (self, grammar, ebnf) :
       if ebnf.mark == '?' :
          self.put_if ()
       elif ebnf.mark == '*' :
          self.put_while ()
       elif ebnf.mark == '+' :
          self.put_while ()

       if ebnf.mark != "" :
          cond = self.conditionFromExpression (grammar, ebnf.current_result, ebnf.expr, test = True)
          self.send (cond)
          if ebnf.mark == '?' :
             self.put_then ()
          elif ebnf.mark == '*' :
             self.put_do ()
          elif ebnf.mark == '+' :
             self.put_do ()
          self.put_begin ()

       self.testFromExpression (grammar, ebnf.expr, ebnf.mark != "")

       if ebnf.mark != "" :
          self.put_end (semicolon = True)

   def testFromNonterminal (self, grammar, item) :
       self.registerPredicateNonterminal (grammar, item)
       self.put_if ()
       self.send(self.log_not + self.access + "test_" + item.rule_name + " ()")
       self.put_then ()
       self.put_begin ()
       self.put_return ("false")
       self.put_end (semicolon = True)

   def testFromTerminal (self, grammar, item, reduced) :
       if not reduced :
          symbol = item.symbol_ref
          self.put_if ()
          if symbol.ident != "" and (symbol.multiterminal or not self.use_strings or symbol.text == "") :
             self.put_cmp (self.access + self.token_name + self.unequal + self.symbolItem (symbol.ident))
          elif symbol.text != "" :
             self.put_cmp (self.access + "tokenTxt" + self.unequal + self.quote (symbol.text))
          else :
             self.put_cmp (self.access + "check (" + str (symbol.inx) + ")")
          self.put_then ()
          self.put_begin ()
          self.put_return ("false")
          self.put_end (semicolon = True)

       self.putLn (self.nested + "nextToken" + self.call + ";")

   # -----------------------------------------------------------------------

   def parserFromRules (self, grammar) :
       for rule in grammar.rules :
           self.parserFromRule (grammar, rule)

   def headerFromRule (self, grammar, rule, only_header = False, cls = "") :
       params = ""

       self.put_func ("parse_" + rule.name, self.pointer (self.subst (grammar, rule.rule_type)), cls,
                      virtual = self.virtual_parse)

       if rule.rule_mode == "modify" :
          # Pascal: "result" is the implicit function result - parameter "item" (parserFromRule)
          self.put_param ("item" if self.pascal else "result", self.pointer (self.subst (grammar, rule.rule_type)))
       if rule.store_name != "" :
          self.put_param ("store", self.pointer (self.subst (grammar, rule.store_type)))

       if only_header :
          self.put_func_decl ()

   def parserFromRule (self, grammar, rule) :
       grammar.updatePosition (rule)
       self.headerFromRule (grammar, rule, cls = self.class_name)

       self.put_func_body ()

       if rule.rule_mode == "modify" :
          if self.pascal :
             self.put_assign ("result", "item")
          if grammar.show_tree :
             self.put_monitor (self.access + "reopenObject", "result")

       if rule.rule_mode != "new" and rule.rule_mode != "modify" :
          if self.rust :
             # Rust has no null for the value type: a dummy record keeps
             # the binding initialized on every path (the rule assigns it
             # in all branches, but the compiler cannot see through stop ())
             self.put_local (self.pointer (self.subst (grammar, rule.rule_type)),
                             "result", self.newItem (grammar, rule.rule_type))
          else :
             self.put_local (self.pointer (self.subst (grammar, rule.rule_type)), "result", self.null)
       if rule.rule_mode == "new" :
          self.put_local (self.pointer (self.subst (grammar, rule.rule_type)), "result" , self.newItem (grammar, rule.rule_type))
          if rule.tag_name != "" :
             self.put_assign ("result" + self.arrow + self.fieldItem (grammar, rule.rule_type, rule.tag_name), self.enumItem (grammar, rule.tag_value))
             type = grammar.struct_dict [rule.rule_type]
             if rule.tag_name != type.tag_name or rule.tag_value != type.tag_value :
                grammar.error ("Internal tag mismatch")
          if self.rust :
             # runtime type for <select> without grammar tags (see
             # composeStructures)
             self.put_assign ("result" + self.arrow + "type_tag",
                              str (self.rustTypeId (grammar, rule.rule_type)))

          self.storeLoc (grammar, "result", rule.rule_type)
          if self.with_stack and rule.store_name == "" :
             # novy uzel je na zasobniku, dokud ho neulozi nadrazeny uzel
             self.putLn ("stack_push (result);")
          if grammar.show_tree :
             self.put_monitor (self.access + "openObject", "result")

       if rule.store_name != "" :
          self.put_assign ("result" + self.arrow + self.fieldItem (grammar, rule.rule_type, rule.store_name), self.store_pointer ("store"))
          if self.with_stack and rule.rule_mode == "new" :
             # predany uzel (store) se ulozi do noveho a opousti zasobnik,
             # novy uzel na nej vstupuje (jako gram: parse_index_expr)
             self.putLn ("stack_pop ();")
             self.putLn ("stack_push (result);")

       self.executeMethod (grammar, grammar.execute_on_begin, rule.name)
       self.executeMethod (grammar, grammar.execute_on_begin_no_param, rule.name, no_param = True)

       self.parserFromExpression (grammar, rule, rule.expr)

       self.executeMethod (grammar, grammar.execute_on_end, rule.name)

       if rule.rule_mode == "new" or rule.rule_mode == "modify" :
          if grammar.show_tree :
             self.put_monitor ("closeObject")

       self.put_return ("result")
       self.put_func_end ()
       self.empty_line ()

   def parserFromExpression (self, grammar, rule, expr, mark = "") :
       # Nullable alternatives go last (same as toparser.py): a nullable
       # alternative has no condition of its own and becomes the final
       # "else" branch. Without the reorder a nullable alternative in the
       # middle would be emitted as "else" and the alternatives after it
       # as another "else" — "else { } else { }" is invalid in every
       # brace language.
       reordered = [ ]
       reordered_end = [ ]
       # (a nullable alternative with a semantic predicate - { is_deferred_body (...) }? <set ...> -
       # has the predicate as its condition: it keeps its place, it is tested before the
       # alternatives after it, as in gram)
       for alt in expr.alternatives :
           if alt.nullable and alt.semantic_predicate == None :
               reordered_end.append (alt)
           else :
               reordered.append (alt)
       reordered += reordered_end

       cnt = len (reordered)
       start = True
       stop = False
       for alt in reordered :
           tail = False
           if cnt > 1 :
              if stop :
                 grammar.warning ("Cannot construct alternative condition")
              cond = self.conditionFromAlternative (grammar, alt.entry_result, alt)
              # posledni alternativa, ktera muze byt prazdna (napr. continue_declarator
              # s prazdnym declaratorem u neprojmenovanych parametru): bez testu, jako else
              if getattr (alt, "nullable", False) and alt is expr.alternatives [-1] :
                 cond = "True"
              if cond == "True" or cond == "" :
                 stop = True
              if stop:
                 self.send ("else")
                 self.new_line ()
              else :
                 if not start :
                    self.send ("else")
                 self.put_if ()
                 self.send (cond)
                 self.put_then ()
              start = False
              self.put_begin ()
           else :
              # jedina alternativa bloku (bez '?'): gram ji bere jako tail
              # (bez podminky) - za ni vola execute_on_choose
              # Rust: jen hook za cyklem (expr.continue_expr) - v tele <new>
              # alternativy je result presunuty do store, & result by neproslo
              tail = mark != "?" and not self.rust
           self.parserFromAlternative (grammar, rule, alt, choose_hook = tail or expr.continue_expr)
           if cnt > 1 :
              self.put_end ()
       # gram: else stop ("Unexpected token") jen kdyz zadna alternativa neni
       # prazdna (nullable) - prazdna alternativa znamena, ze blok muze zustat
       # nespárovan (napr. telo konstruktoru chybi u lazy instance sablony)
       if cnt > 1 and not stop and not any (getattr (alt, "nullable", False) for alt in expr.alternatives) :
          self.send ("else")
          self.put_begin ()
          self.putLn (self.access + "stop (" +  self.quote ("Unexpected token") + self.string_suffix + ");")
          self.put_end (semicolon = True)

   def parserFromAlternative (self, grammar, rule, alt, choose_hook = False) :
       opened_branch = False
       opened_if = False
       new_result = None   # Rust: <new> object composed into `result` at the end
       produced_new = False   # gram execute_on_new: alternativa vytvorila novy uzel
       for item in alt.items :
           if isinstance (item, Terminal) :
              self.parserFromTerminal (grammar, rule, item)
           elif isinstance (item, Nonterminal) :
              if item.continue_item :
                 produced_new = True   # cyklicka pokracovani retezce (binarni vyrazy)
              self.parserFromNonterminal (grammar, rule, item)
           elif isinstance (item, Ebnf) :
              if alt.select_alt :
                 if rule.name in grammar.predicate_on_choose :
                    func_name = grammar.predicate_on_choose [rule.name]
                    self.put_if ()
                    if self.rust :
                       self.send (self.access + func_name + " (& result)")
                    else :
                       self.send (self.access + func_name + " (result)")
                    self.put_then ()
                    self.put_begin ()
                    opened_if = True
              self.parserFromEbnf (grammar, rule, item)
           elif isinstance (item, Assign) :
              value = item.value
              if value == "True" :
                 value = "true"
              elif value == "False" :
                 value = "false"
              else :
                 value = self.enumItem (grammar, value)
              self.put_assign (item.current_result + self.arrow + self.fieldItem (grammar, rule.rule_type, item.variable), value)
           elif isinstance (item, Execute) :
              if item.no_param :
                 self.putLn (self.access + item.name + self.call + ";")
              elif self.rust :
                 self.putLn (self.access + item.name + " (& " + item.current_result + ");")
              else :
                 self.putLn (self.access + item.name + " (" + item.current_result + ");")
           elif isinstance (item, New) :
              self.put_local (self.pointer (self.subst (grammar, rule.rule_type)), "store", "result")
              self.put_local (self.pointer (self.subst (grammar, item.new_type)), item.current_result, self.newItem (grammar, item.new_type))
              if self.rust :
                 # runtime type for <select> without grammar tags
                 self.put_assign (item.current_result + self.arrow + "type_tag",
                                  str (self.rustTypeId (grammar, item.new_type)))
              self.storeLoc (grammar, item.current_result, item.new_type)
              self.put_assign (item.current_result + self.arrow + self.fieldItem (grammar, rule.rule_type, item.store_name), self.store_pointer ("store"))
              if self.with_stack :
                 # stary uzel (store) se vlozi do noveho a opousti zasobnik,
                 # novy uzel na nej vstupuje (jako gram: retezce vyrazu)
                 self.putLn ("stack_pop ();")
                 self.putLn ("stack_push (" + item.current_result + ");")
              if self.rust :
                 # The following items still fill result0 (tag, fields):
                 # Rust would have moved it, so copy it into `result` only
                 # after they run (cloning now would keep the empty record).
                 new_result = item.current_result
              else :
                 self.put_assign ("result", item.current_result)
              produced_new = True   # <new>: novy uzel (cast_expr, binarni retezce)
              if grammar.show_tree :
                 self.put_monitor ("openObject", item.current_result)
                 opened_branch = True
           elif isinstance (item, Style) :
              pass
           else :
              grammar.error ("Unknown alternative item: " + item.__class__.__name__)
       if new_result != None :
          self.put_assign ("result", new_result + ".clone ()")
       if choose_hook :
          # gram execute_on_choose: za alternativou cyklu (jako on_binary_expr),
          # jeste pred execute_on_new - poradi hooku je dulezite (typ uzlu)
          self.executeMethod (grammar, grammar.execute_on_choose, rule.name)
       if produced_new and rule.name in grammar.execute_on_new :
          # gram execute_on_new: konec alternativy, ktera vytvorila novy uzel -
          # az po vsech polozkach (on_binary_expr, ...) a s promennou vysledku
          self.putLn (grammar.execute_on_new [rule.name] + " (result);")
       if opened_branch :
          self.put_monitor ("closeObject")
       if opened_if :
           self.put_end (semicolon = True)

   def parserFromEbnf (self, grammar, rule, ebnf) :
       if ebnf.mark == '?' :
          self.put_if ()
       elif ebnf.mark == '*' :
          self.put_while ()
       elif ebnf.mark == '+' :
          self.put_while ()

       if ebnf.mark != "" :
          cond = self.conditionFromExpression (grammar, ebnf.current_result, ebnf.expr)
          self.send (cond )
          if ebnf.mark == '?' :
             self.put_then ()
          elif ebnf.mark == '*' :
             self.put_do ()
          elif ebnf.mark == '+' :
             self.put_do ()
          self.put_begin ()

       self.parserFromExpression (grammar, rule, ebnf.expr, mark = ebnf.mark)

       if ebnf.mark != "" :
          self.put_end (semicolon = True)

   def parserFromNonterminal (self, grammar, rule, item) :
       if item.select_item :
          self.executeMethod (grammar, grammar.execute_on_entry_no_param, rule.name, no_param = True)

       if item.select_item :
          "declare result0 variable for select item"
          if item.item_link.select_independent :
             self.put_local_start (self.pointer (self.subst (grammar, item.current_type)), item.current_result) # declare new result0 variable

       if item.add :
          if self.old_lists and self.cpp and item.rule_ref != None \
                and self.listPairOk (rule.rule_type, item.rule_ref.rule_type) :
             # vlastnik seznamu: add udrzuje first/last/prev/next/up i items
             self.put (item.current_result + self.arrow + "add (")
          else :
             if self.cpp and self.sequence_lists :
                # pole items je Sequence < T * >: metoda add, ne push_back
                self.put (item.current_result + self.arrow +
                          self.fieldItem (grammar, rule.rule_type, "items") + ".add (")
             else :
                self.put_vector_add (item.current_result + self.arrow + self.fieldItem (grammar, rule.rule_type, "items"))
       if item.select_item or item.continue_item or item.return_item :
          self.put (item.current_result + self.assign)
       if item.variable != ""  :
          self.put (item.current_result + self.arrow +
                    self.fieldItem (grammar, rule.rule_type, item.variable) + self.assign)

       if item.variable != "" :
          self.put_store_pointer ()
       if item.add :
          self.put_store_box ()

       if self.rust and not (item.select_item or item.continue_item or item.return_item) \
             and (item.modify or (item.rule_ref != None and item.rule_ref.rule_mode == "modify")) :
          # a modify rule returns the record it filled: Rust needs it
          # assigned back (other targets mutate it in place)
          self.put (item.current_result + self.assign)
       self.put (self.access + "parse_" + item.rule_name)

       params = ""
       if item.modify or item.rule_ref.rule_mode == "modify" :
          params = item.current_result
       if item.rule_ref.store_name != "" :
          "set params before result0 is reverted to result"
          if item.store_result != "" :
             params = item.store_result
          else :
             params = item.current_result

       self.put (" (")
       if params != "" :
          self.put (params)
       self.put (")")

       if item.variable != "" :
          self.put_store_pointer_end ()
       if item.add :
          self.put_store_box_end ()
       if item.add :
          if self.old_lists and self.cpp and item.rule_ref != None \
                and self.listPairOk (rule.rule_type, item.rule_ref.rule_type) :
             self.put (")")
          else :
             if self.cpp and self.sequence_lists :
                self.put (")")
             else :
                self.put_vector_add_end () # close append parameters
       self.putLn (";")

       # gram execute_on_new: select polozka volajici pravidlo v "new" rezimu
       # prave vytvorila novy uzel - hook hned za volanim (unarni vyrazy);
       # continue polozky a <new> hookuji na konci alternativy (parserFromAlternative)
       if item.select_item and not item.add and item.variable == "" \
             and item.rule_ref != None and item.rule_ref.rule_mode == "new" \
             and rule.name in grammar.execute_on_new :
          self.putLn (grammar.execute_on_new [rule.name] + " (" + item.current_result + ");")

       if self.with_stack and (item.add or (item.variable != "" and item.rule_ref != None              and item.rule_ref.rule_mode in ("new", "select", "return"))) :
          # ulozeny uzel opousti zasobnik (push udelala tvorici pravidlo;
          # primitivy a modify pravidla uzly nevytvareji)
          self.putLn ("stack_pop ();")

       if item.select_item :
          self.executeMethod (grammar, grammar.execute_on_fork_no_param, rule.name, no_param = True)

   def parserFromTerminal (self, grammar, rule, item) :
       symbol = item.symbol_ref
       if symbol.multiterminal :
          if item.variable != "" :
             self.put (item.current_result + self.arrow + self.fieldItem (grammar, rule.rule_type, item.variable) + self.assign)

          name = item.multiterminal_name # rule name (identifier, number, ...), not IDENT
          if name == "identifier" :
             func = "readIdent"
          elif name == "number" :
             func = "readNumber"
          elif name == "real_number" :
             func = "readReal"
          elif name == "character_literal" :
             # s uvozovkami (jako cecko): C-- ulozi '\n' cely, ne jen znak
             func = "readQuotedCharAsString"
          elif name == "string_literal" :
             func = "readQuotedString"
          else :
             func = "unknown"

          if self.rust :
             # the parser wrapper advances the scanner and re-translates
             self.putLn (self.access + func + self.call + ";")
          else :
             self.putLn (self.nested + func + self.call + ";")
       else :
          if symbol.ident != "" and not (self.use_strings and symbol.text != "") :
             self.putLn (self.access + "checkSymbol (" +self.symbolItem (symbol.ident) + ");")
          else :
             self.putLn (self.access + "check (" + self.quote (symbol.text) + ");")

   # -----------------------------------------------------------------------

   def __init__ (self) :
       super (CParser, self).__init__ ()
       self.lexer_header = "lexer.h"
       self.parser_header = "parser.h"
       self.lexer_name = "Lexer"
       self.symbol_name = "CmmSymbol"
       self.base_name = "CmmBasic"
       self.mark_type = "int" # type of mark () / rewind () parameter
       self.class_name = "Parser"
       # projektove volby (prikazova radka)
       self.members_dir = ""      # adresar s <Class>.inc (rucne psane cleny)
       self.members_include = ""  # cesta do #include (od adresare hlavicky)
       self.ns_open = ""          # napr. OPEN_NAMESPACE
       self.ns_close = ""         # napr. CLOSE_NAMESPACE
       self.old_conv = True       # emitovat i stare nazvy konverzi toXxx (gram)
       self.old_lists = True      # intruzivni seznamy first/last/prev/next/up (gram)
       self.old_aux = True        # properties/subitems/type_name (gram)
       self.sequence_lists = True # list pole jako Sequence <T *> (projekt), jinak vector
       self.parser_members = ""          # soubor s rucne psanymi cleny tridy parseru
       self.lexer_alias = ""             # stare jmeno tridy (CmmLexer = CmmParser)
       self.parser_members_include = ""  # cesta do #include (od adresare hlavicky)
       self.gram_compat = False          # cleny trid z gramatiky (raw_members, class_members_dict)
       self.token_inherited = False      # C++ s lexer-bazi (EnvInput): symbol je zdedeny clen (TextInput)
       self.token_name = "token"         # jmeno clenu s aktualnim symbolem

       # rozdeleni vystupu podle options (jako gram): cmm_data.hpp/cpp,
       # cmm_lexer.hpp/cpp, cmm_description.tpp; owner_class = trida, do ktere
       # se zrovna registruji metody (parser nebo lexer)
       self.split_outputs = False        # --gram-compat + options common_header/lexer_name
       self.data_header = ""             # jmeno vygenerovane hlavicky struktur
       self.data_code = ""               # jmeno vygenerovaneho zdroje struktur
       self.lexer_class_name = ""        # trida generovaneho lexeru (CmmLexer)
       self.lexer_file = ""              # prefix souboru lexeru (cmm_lexer)
       self.description_file = ""        # vystupni soubor popisu gramatiky (.tpp)
       self.owner_class = ""             # trida pro put_func (default: class_name)
       self.with_stack = False           # zasobnik vytvorenych uzlu (options with_stack)
       self.virtual_parse = False        # virtual u parse_* metod (options virtual_parse, jako gram)

   def old_conv_name (self, type_name) :
       # CmmSimpleDecl -> toSimpleDecl (nazvy z generovaneho cmm_data.hpp)
       if type_name.startswith ("Cmm") :
          return "to" + type_name [3:]
       return "to" + type_name

   # -----------------------------------------------------------------------

   def declareParser (self, grammar) :

       if not self.c :
          # pri rozdelenem vystupu dedi parser generovany lexer (CmmLexer),
          # jinak rovnou lexerovou bazi (EnvInput)
          self.put_class (self.class_name,
                          above = self.lexer_class_name if self.split_outputs else self.lexer_name)
          self.put_public ()

       if self.with_stack :
          self.declareStack (grammar)

       if self.cpp and not self.split_outputs :
          # symbolove konstanty a keyword_dict patri lexeru (lexerHeader)
          for symbol in grammar.symbols :
             if symbol.ident != "" :
                self.putLn ("static const " + self.symbol_name + " " + symbol.ident + " = " + str (symbol.inx) + ";")
          self.empty_line ()

       if not self.token_inherited :
          # vlastni clen token (Python/Pascal/standalone C++); u C++ parseru nad
          # EnvInput se pouziva zdedeny clen symbol (jako stary gram)
          self.put_member (self.symbol_name, self.token_name)
       if self.cpp and len (grammar.keyword_dict) > 0 and not self.split_outputs :
          # klícová slova pres dictionary (jako gram), ne rozepsana kaskada if
          self.put_member ("Dictionary <string, " + self.symbol_name + ">", "keyword_dict")
       self.empty_line ()

       if not self.split_outputs :
          self.put_proc (self.class_name, constructor = True)

       self.parserFromRules (grammar)
       self.declarePredicates (grammar)

       self.declareIsSymbol (grammar)

       if not self.split_outputs :
          # metody lexerove role jsou pri rozdelenem vystupu v lexeru
          self.selectKeywords (grammar)
          self.selectSeparators (grammar)
          self.convertTerminals (grammar)

          self.declareTranslate ()
          self.declareStoreLocation (grammar)

       self.declareCustomMethods (grammar)

       if self.csharp or self.java or self.vala :
          self.implementCollections (grammar)

       # constructor (pri rozdelenem vystupu ho ma lexer - naplni keyword_dict)
       if self.split_outputs :
          self.put_method_declarations (self.class_name)
          # rucne psane cleny tridy parseru ...
          if self.gram_compat :
             for text2 in grammar.class_members_dict.get (self.class_name, [ ]) :
                self.putLn (text2)
             if len (grammar.class_members_dict.get (self.class_name, [ ])) > 0 :
                self.empty_line ()
          elif self.parser_members != "" and os.path.isfile (self.parser_members) :
             self.putLn ("#include " + self.quote (self.parser_members_include))
             self.empty_line ()
          if not self.c :
             self.put_class_end ()
          return

       self.put_func (self.class_name, cls = self.class_name, constructor = True)
       if self.rust :
          # struct fields have no defaults in Rust; "token" is not part of
          # the scanner struct, so initialize it explicitly
          self.put_init ("token", self.symbolItem ("NONE"))
       self.put_func_body ()
       if self.cpp and len (grammar.keyword_dict) > 0 :
          for name in sorted (grammar.keyword_dict) :
             self.putLn ("keyword_dict.store (" + self.quote (name) + ", KEYWORD_" + name + ");")
       # if grammar.show_tree :
       #    self.putLn ("monitor = NULL")
       self.put_func_end ()

       if self.rust :
          self.put_class_end ()
          self.send ("impl")
          self.send (self.class_name)
          self.new_line ()
          self.put_begin ()

          # The Rust parser does not inherit the scanner, so the scanner
          # entry points the other targets inherit are forwarded here.
          # nextToken/rewind must re-run translate (): the grammar symbol
          # is derived from the token kind, it is not scanner state.
          self.putLn ("")
          self.putLn ("pub fn openFile (& mut self, path : & str) { self.inner.openFile (path); }")
          self.putLn ("pub fn openString (& mut self, text : & str) { self.inner.openString (text); }")
          self.putLn ("pub fn nextToken (& mut self) { self.inner.nextToken (); self.translate (); }")
          self.putLn ("pub fn mark (& mut self) -> i32 { self.inner.mark () }")
          self.putLn ("pub fn rewind (& mut self, pos : i32) { self.inner.rewind (pos); self.translate (); }")
          self.putLn ("pub fn error (& mut self, msg : String) { self.inner.error (& msg); }")
          # readX () advances the scanner: translate () must follow, else the
          # grammar symbol would still describe the consumed literal
          for fn_name in ["readIdent", "readNumber", "readReal", "readString",
                          "readCharAsString", "readQuotedString",
                          "readQuotedCharAsString"] :
             self.putLn ("pub fn " + fn_name + " (& mut self) -> String { let r = self.inner." +
                         fn_name + " (); self.translate (); r }")
          self.putLn ("")

       self.put_method_declarations (self.class_name)

       # rucne psane cleny tridy parseru (kompatibilita se starym gramem) az za
       # deklaracemi generovanych metod: jejich tela jsou uvnitr tridy a cmm
       # vyhodnocuje telo metody hned - volani generovane metody, ktera by teprve
       # az nasledovala, by se nenavazalo (cmm z nej prepoklada volani volne
       # funkce; g++ bere tela jako "complete-class context" a poradí nevadi)
       if self.gram_compat :
          for text in grammar.class_members_dict.get (self.class_name, [ ]) :
             self.putLn (text)
          if len (grammar.class_members_dict.get (self.class_name, [ ])) > 0 :
             self.empty_line ()
       elif self.parser_members != "" and os.path.isfile (self.parser_members) :
          self.putLn ("#include " + self.quote (self.parser_members_include))
          self.empty_line ()

       if not self.c :
          self.put_class_end ()

   def implementParser (self, grammar) :
       self.put_method_implementations (self.class_name)

   # -----------------------------------------------------------------------

   def parserCSharp (self, grammar, ns) :

       self.putLn ("using System.Collections.Generic;")
       self.empty_line ()

       self.send ("namespace")
       self.send (ns)
       self.putEol ()
       self.put_begin ()

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       self.declareParser (grammar)

       # self.basicClass ()
       self.declareStructures (grammar)

       self.empty_line ()
       self.put_end () # end of namespace

   # -----------------------------------------------------------------------

   def parserJava (self, grammar, ns) :

       self.send ("package")
       self.send (ns)
       self.send (";")
       self.putEol ()
       self.empty_line ()

       self.putLn ("import java.util.ArrayList;")
       self.empty_line ()

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       self.declareParser (grammar)

       # self.basicClass ()
       self.declareStructures (grammar)

   # -----------------------------------------------------------------------

   def parserPascal (self, grammar, ns) :

       self.putLn ("unit " + ns + ";")
       self.empty_line ()

       self.putLn ("interface")
       self.empty_line ()

       self.putLn ("uses LexerUnit, TypInfo;   { TypInfo: GetEnumName (properties) }")
       self.empty_line ()

       self.putLn ("type")
       self.indent ()

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       # self.putLn (self.base_name + " = class;")
       for type in grammar.struct_list :
           self.putLn (type.type_name + " = class;")
       self.putLn ()

       # TreeIfc/PropertyIfc pro stromy AST (lang/pascal/view)
       if self.old_aux :
          self.declareAuxInterfacesPascal (grammar)

       # self.basicClass ()
       self.declareParser (grammar)
       self.declareStructures (grammar)

       self.unindent () # end of type section

       self.empty_line ()
       self.putLn ("implementation")
       self.empty_line ()

       self.implementCollections (grammar)
       self.implementParser (grammar)
       self.implementStructures (grammar)

       self.empty_line ()
       self.putLn ("end.")

   # -----------------------------------------------------------------------

   def parserVala (self, grammar, ns) :

       if ns != "" :
          self.send ("namespace")
          self.send (ns)
          self.putEol ()
          self.put_begin ()

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       # TreeIfc/PropertyIfc pro stromy AST (C++ je bere z runtime hlavicky)
       if self.old_aux :
          self.declareAuxInterfaces (grammar)

       self.declareParser (grammar)

       # self.basicClass ()
       self.declareStructures (grammar)

       if ns != "" :
          self.empty_line ()
          self.put_end () # end of namespace

   # -----------------------------------------------------------------------

   def parserJavaScript (self, grammar, ns = "") :
       # ns parameter is important for buildAnotherParser in env.py

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       # self.basicClass ()
       self.declareStructures (grammar)

       self.declareParser (grammar)
       self.implementParser (grammar)
       self.implementCollections (grammar)

   # -----------------------------------------------------------------------

   def parserRust (self, grammar, ns = "") :
       # ns parameter is important for buildAnotherParser in env.py

       self.putLn ()
       self.putLn ("#![allow(warnings, unused)]")
       self.putLn ()

       # the parser is a module of the crate: the scanner is declared once
       # by the crate root (mod lexer;) and imported from there
       self.putLn ("use crate::lexer::*;")
       if self.base_name not in grammar.struct_dict :
          # the grammar does not declare its structure base (pas.g): it is
          # provided by the crate root, like the Vala BASIC_STUB
          self.putLn ("use crate::" + self.base_name + ";")
       self.putLn ()

       initSymbols (grammar)
       self.declareSymbols (grammar)
       self.declareEnumTypes (grammar)

       # self.basicClass ()
       self.declareStructures (grammar)

       self.declareParser (grammar)

       self.implementParser (grammar)
       self.implementCollections (grammar)

   # -----------------------------------------------------------------------

   # --------------------------------------------------------------------------
   # rozdeleny vystup (gram-compat): cmm_data, cmm_lexer, description (jako gram)

   def dataHeader (self, grammar) :
       "struktury, enumy, konvertory (deklarace), tag-rozsahy - jako cmm_data.hpp"
       header_name = self.data_header
       header_symbol = self.get_header_symbol (header_name)
       self.put_header_ifdef (header_symbol)

       self.ensureLists (grammar)
       initSymbols (grammar)   # keyword_dict/symboly pro lexer i parser (idempotentni)

       if not self.c :
          self.putLn ("#include <string>")
          self.putLn ("#include <vector>")
          self.putLn ("using std::string;")
          self.putLn ("using std::vector;")
       for name in grammar.header_list :       # common_include (napr. cmm_decl.h)
          self.putLn ("#include " + quoteString (name))
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       for type in grammar.struct_list :
           self.put_class_forw (type.type_name)
       self.putLn ()

       if self.cpp and self.old_aux :
          # PropertyIfc/TreeIfc jako gram (browser_code): metody properties/subitems
          # CmmBasic je potrebuji, implementuje je dump.cc (DumpProps)
          self.putLn ("class PropertyIfc;")
          self.putLn ("class TreeIfc;")
          self.putLn ()

       self.putLn ("typedef int " + self.symbol_name + ";")
       self.putLn ()

       self.declareEnumTypes (grammar)
       self.declareStructures (grammar)

       if self.cpp and self.old_aux :
          self.declareIfcClasses (grammar)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

       self.put_header_endif (header_name)

   def declareIfcClasses (self, grammar) :
      "PropertyIfc a TreeIfc jako gram: virtualni add_* metody, tela v dump.cc"
      self.putLn ("class PropertyIfc")
      self.putLn ("{")
      self.putLn ("   public:")
      for name, type in (("add_bool", "bool"), ("add_schar", "signed char"),
                         ("add_short", "short"), ("add_int", "int"),
                         ("add_long_long", "long long"),
                         ("add_unsigned_char", "unsigned char"),
                         ("add_unsigned_short", "unsigned short"),
                         ("add_unsigned_int", "unsigned int"),
                         ("add_unsigned_long_long", "unsigned long long"),
                         ("add_string", "string"), ("add_memory", "Memory")) :
          self.putLn ("      virtual void " + name + " (string name, " + type + " value) {  }")
      self.putLn ("      virtual void add_pointer (string name, " + self.base_name + " * value) {  }")
      self.putLn ("      virtual void add_unknown (string name) {  }")
      self.putLn ()
      self.putLn ("   public:")
      self.putLn ("      PropertyIfc ();")
      self.putLn ("};")
      self.putLn ()
      self.putLn ("class TreeIfc")
      self.putLn ("{")
      self.putLn ("   public:")
      self.putLn ("      virtual void add (string name, " + self.base_name + " * value) {  }")
      self.putLn ()
      self.putLn ("   public:")
      self.putLn ("      TreeIfc ();")
      self.putLn ("};")
      self.putLn ()

   def dataCode (self, grammar) :
       "konvertory enumu, konstruktory, conv_/to*, properties, listy - jako cmm_data.cpp"
       self.putLn ("#include " + quoteString (self.data_header))
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       self.enumToStringDefinitions (grammar)
       self.implementStructures (grammar)
       if self.cpp and self.old_aux :
          self.implementAuxMethods (grammar)
          # konstruktory rozhrani (jako gram)
          self.putLn ("/* PropertyIfc */")
          self.putLn ()
          self.putLn ("PropertyIfc::PropertyIfc ()")
          self.putLn ("{ }")
          self.putLn ()
          self.putLn ("/* TreeIfc */")
          self.putLn ()
          self.putLn ("TreeIfc::TreeIfc ()")
          self.putLn ("{ }")
          self.putLn ()
       if self.cpp and self.old_lists :
          self.implementListMethods (grammar)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

   def lexerHeader (self, grammar) :
       "trida <lexer_class> : <lexer_super> se symboly a metodami lexerove role"
       file_name = self.lexer_file + ".hpp"
       header_symbol = self.get_header_symbol (file_name)
       self.put_header_ifdef (header_symbol)

       # baze lexeru (lexer_include -> envio.h) a struktury (storeLocation)
       self.putLn ("#include " + quoteString (self.lexer_header))
       self.putLn ("#include " + quoteString (self.data_header))
       if self.cpp and len (grammar.keyword_dict) > 0 :
          self.putLn ("#include \"dictionary.h\"")
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       self.owner_class = self.lexer_class_name
       self.put_class (self.lexer_class_name, above = self.lexer_name)
       self.put_public ()

       if self.cpp :
          for symbol in grammar.symbols :
             if symbol.ident != "" :
                self.putLn ("static const " + self.symbol_name + " " + symbol.ident + " = " + str (symbol.inx) + ";")
          self.empty_line ()

       if self.cpp and len (grammar.keyword_dict) > 0 :
          self.put_member ("Dictionary <string, " + self.symbol_name + ">", "keyword_dict")
       self.empty_line ()

       # translate () a storeLocation () dodava comp.cc (spolecny blok pro
       # obe varianty, jako u gramu) - generator jen deklaruje
       self.putLn ("   virtual void translate ();")
       self.putLn ("   void storeLocation (CmmBasic * loc);")
       self.putLn ()

       self.convertTerminals (grammar)
       self.selectSeparators (grammar)
       self.selectKeywords (grammar)
       self.declareStop (grammar)

       # konstruktor naplni keyword_dict (jako gram: posledni)
       self.put_func (self.lexer_class_name, cls = self.lexer_class_name, constructor = True)
       self.put_func_body ()
       if self.cpp and len (grammar.keyword_dict) > 0 :
          for name in sorted (grammar.keyword_dict) :
             self.putLn ("keyword_dict.store (" + self.quote (name) + ", KEYWORD_" + name + ");")
       self.put_func_end ()

       self.put_method_declarations (self.lexer_class_name)

       self.put_class_end ()
       self.owner_class = ""

       if self.ns_close != "" :
          self.putLn (self.ns_close)

       self.put_header_endif (file_name)

   def lexerCode (self, grammar) :
       "implementace metod lexeru (put_method_implementations) - jako cmm_lexer.cpp"
       self.putLn ("#include " + quoteString (self.lexer_file + ".hpp"))
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       self.put_method_implementations (self.lexer_class_name)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

   def descriptionCode (self, grammar) :
       "popis gramatiky: enumy, tridy s poly, pravidla - jako cmm_description.tpp"
       for enum in grammar.enum_list :
          self.putLn ("enum " + enum.enum_name)
          self.putLn ("{")
          for inx, value in enumerate (enum.values) :
             self.putLn ("   " + value + ("," if inx < len (enum.values) - 1 else ""))
          self.putLn ("};")
          self.putLn ()
       for type in grammar.struct_list :
          for enum_name in type.enums :
             enum = type.enums [enum_name]
             self.putLn ("enum " + enum.enum_name)
             self.putLn ("{")
             for inx, value in enumerate (enum.values) :
                self.putLn ("   " + value + ("," if inx < len (enum.values) - 1 else ""))
             self.putLn ("};")
             self.putLn ()
       for type in grammar.struct_list :
          super_name = type.super_type.type_name if type.super_type != None else ""
          self.putLn ("class " + type.type_name + ((" : public " + super_name) if super_name != "" else ""))
          self.putLn ("{")
          for field in type.field_list :
             if getattr (field, 'is_raw', False) :
                field_type = field.field_type
             elif field.is_bool : field_type = "bool"
             elif field.is_enum : field_type = field.field_type
             elif field.is_utiny : field_type = "unsigned char"
             elif field.is_tiny : field_type = "signed char"
             elif field.is_ushort : field_type = "unsigned short"
             elif field.is_short : field_type = "short"
             elif field.is_uint : field_type = "unsigned int"
             elif field.is_int : field_type = "int"
             elif field.is_ulong : field_type = "unsigned long long"
             elif field.is_long : field_type = "long long"
             elif field.is_str : field_type = "string"
             elif field.is_ptr : field_type = self.pointer_permanent (self.subst (grammar, field.field_type))
             elif field.is_list : field_type = "Sequence < " + self.subst (grammar, field.field_type) + " * >"
             else : field_type = field.field_type
             self.putLn ("   " + field_type + " " + field.field_name + ";")
          self.putLn ("};")
          self.putLn ()
       for rule in grammar.rules :
          self.putLn (rule.name + " :")
          self.descriptionExpression (grammar, rule.expr, "   ")
          self.putLn ("   ;")
          self.putLn ()

   def descriptionExpression (self, grammar, expr, indent) :
       cnt = len (expr.alternatives)
       for alt in expr.alternatives :
          items = [ ]
          for item in alt.items :
             if isinstance (item, Terminal) :
                items.append (self.quote (item.text) if item.text != "" else item.multiterminal_name)
             elif isinstance (item, Nonterminal) :
                items.append (item.rule_name)
             elif isinstance (item, Ebnf) :
                items.append (self.descriptionEbnf (grammar, item, indent + "   "))
             # Assign/Set/Execute/Directive/Style/New - strukturalni akce, v popisu nejsou
          if len (items) > 0 :
             prefix = indent if cnt == 1 else indent + "| "
             text = prefix + " ".join (items)
             self.putLn (text)

   def descriptionEbnf (self, grammar, ebnf, indent) :
       # jednoduchy zapis skupiny na jeden radek (popisna forma)
       parts = [ ]
       for alt in ebnf.expr.alternatives :
          for item in alt.items :
             if isinstance (item, Terminal) :
                parts.append (self.quote (item.text) if item.text != "" else item.multiterminal_name)
             elif isinstance (item, Nonterminal) :
                parts.append (item.rule_name)
       return "(" + " ".join (parts) + ")" + ebnf.mark

   def parserHeader (self, grammar, header_name = "") :
       # header_name = the header file being written (the CLI passes its
       # --header value; library users pass their target name). It only
       # feeds the include-guard symbol.
       if header_name == "" :
          header_name = self.parser_header
       header_symbol = self.get_header_symbol (header_name)
       self.put_header_ifdef (header_symbol)

       self.ensureLists (grammar)
       initSymbols (grammar)

       if self.split_outputs :
          # parser includuje generovany lexer (ten struktury pres cmm_data)
          self.putLn ("#include " + quoteString (self.lexer_file + ".hpp"))
       else :
          self.putLn ("#include " + quoteString (self.lexer_header))
          for name in grammar.header_list :
             self.putLn ("#include " + quoteString (name))
          if not self.c :
             self.putLn ("#include <string>")
             self.putLn ("#include <vector>")
             self.putLn ("using std::string;")
             self.putLn ("using std::vector;")
          if self.cpp and len (grammar.keyword_dict) > 0 :
             self.putLn ("#include \"dictionary.h\"") # keyword_dict
       self.putLn ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.putLn ()

       if not self.split_outputs :
          # self.putLn ("class " + self.base_name + ";")
          for type in grammar.struct_list :
              self.put_class_forw (type.type_name)
          self.putLn ()

          self.declareSymbols (grammar)
          self.declareEnumTypes (grammar)
       # self.basicClass ()
       self.declareParser (grammar)
       if self.lexer_alias != "" and not self.split_outputs :
          # pri rozdelenem vystupu je CmmLexer skutecna trida, ne alias
          self.putLn ("typedef " + self.class_name + " " + self.lexer_alias + ";")
          self.putLn ()
       if not self.split_outputs :
          self.declareStructures (grammar)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

       self.put_header_endif (header_symbol)

   def parserCode (self, grammar) :
       "call parserCode after parserHeader"

       self.ensureLists (grammar)
       "parser generation"
       self.putLn ("#include " + quoteString (self.parser_header))
       self.empty_line ()

       if self.ns_open != "" :
          self.putLn (self.ns_open)
          self.empty_line ()

       self.implementCollections (grammar)
       self.implementParser (grammar)
       if not self.split_outputs :
          # struktury a jejich metody jsou pri rozdelenem vystupu v cmm_data.cpp
          self.implementStructures (grammar)
          if self.cpp and self.old_aux :
             self.implementAuxMethods (grammar)
          if self.cpp and self.old_lists :
             self.implementListMethods (grammar)

       if self.ns_close != "" :
          self.putLn (self.ns_close)

# --------------------------------------------------------------------------

if __name__ == "__main__" :

   import optparse

   options = optparse.OptionParser (usage = "usage: %prog [options] input_grammar_file")

   options.add_option ("--code",   dest="code",   default = "",    action="store",      help="Output file name")
   options.add_option ("--header", dest="header", default = "",    action="store",      help="Output header file name")

   options.add_option ("--cpp",    dest="cpp",    default = False, action="store_true", help="C++")
   options.add_option ("--c",      dest="c",      default = False, action="store_true", help="C")
   options.add_option ("--csharp", dest="csharp", default = False, action="store_true", help="C#")
   options.add_option ("--java",   dest="java",   default = False, action="store_true", help="Java")
   options.add_option ("--pascal", dest="pascal", default = False, action="store_true", help="Pascal")
   options.add_option ("--vala",   dest="vala",   default = False, action="store_true", help="Vala")
   options.add_option ("--js",     dest="js",     default = False, action="store_true", help="Java Script")
   options.add_option ("--rust",   dest="rust",   default = False, action="store_true", help="Rust")

   options.add_option ("--ns", "--namespace", "--package", "--unit", dest="ns", default = "", action="store", help="C# namespace, Java package, Pascal unit")
   options.add_option ("--lexer",  dest="lexer", default = "", action="store", help="lexer header name")
   options.add_option ("--class",  dest="class_name", default = "", action="store", help="Parser class name")
   options.add_option ("--lexer-class", dest="lexer_name", default = "", action="store", help="Base class of the parser (lexer)")
   options.add_option ("--base",   dest="base_name", default = "", action="store", help="Base class of the generated structures")
   options.add_option ("--symbol", dest="symbol_name", default = "", action="store", help="Name of the symbol enumeration")
   options.add_option ("--token-name", dest="token_name", default = "", action="store", help="Name of the member with the current symbol (default token; symbol uses the inherited lexer member)")
   options.add_option ("--gram-compat", dest="gram_compat", default = False, action="store_true", help="Read options { ... } from the grammar (gram format): class and output file names")
   options.add_option ("--mark-type", dest="mark_type", default = "", action="store", help="Type of mark () / rewind () (default int)")

   # projektove volby (boef: trida CmmParser nad EnvInput, rucne psane cleny)
   options.add_option ("--members", dest="members_dir", default = "", action="store", help="Directory with per-class <Class>.inc members")
   options.add_option ("--parser-members", dest="parser_members", default = "", action="store", help="File with hand-written parser class members")
   options.add_option ("--lexer-alias", dest="lexer_alias", default = "", action="store", help="Typedef of parser class (old lexer name)")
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

   product = CParser ()

   if opts.class_name != "" :
      product.class_name = opts.class_name
   lexer_base_given = opts.lexer_name != ""
   if opts.lexer_name != "" :
      product.lexer_name = opts.lexer_name
   if opts.base_name != "" :
      product.base_name = opts.base_name
   if opts.symbol_name != "" :
      product.symbol_name = opts.symbol_name
   if opts.mark_type != "" :
      product.mark_type = opts.mark_type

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
      product.parser_header = os.path.basename (headerFileName)

   if opts.lexer != "" :
      product.lexer_header = opts.lexer

   if opts.class_name != "" :
      product.class_name = opts.class_name
   if opts.lexer_name != "" :
      product.lexer_name = opts.lexer_name
   if opts.base_name != "" :
      product.base_name = opts.base_name
   product.ns_open = opts.ns_open
   product.ns_close = opts.ns_close

   if opts.members_dir != "" :
      product.members_dir = opts.members_dir
      # #include relativne k adresari generovane hlavicky
      if headerFileName != "" :
         header_dir = os.path.dirname (os.path.abspath (headerFileName))
      else :
         header_dir = os.getcwd ()
      product.members_include = os.path.relpath (
         os.path.abspath (opts.members_dir), header_dir).replace (os.sep, "/")

   if opts.lexer_alias != "" :
      product.lexer_alias = opts.lexer_alias

   # C++ parser nad lexer-bazi s clenem symbol (EnvInput/TextInput) pouziva
   # zdedeny clen symbol (jako stary gram) - vlastni clen token se negeneruje
   # a alias v parser-members neni potreba; --token-name to umozni prebit
   if opts.token_name != "" :
      product.token_name = opts.token_name

   if opts.parser_members != "" :
      product.parser_members = opts.parser_members
      if headerFileName != "" :
         header_dir = os.path.dirname (os.path.abspath (headerFileName))
      else :
         header_dir = os.getcwd ()
      product.parser_members_include = os.path.relpath (
         os.path.abspath (opts.parser_members), header_dir).replace (os.sep, "/")

   grammar = Grammar ()
   grammar.gram_compat = opts.gram_compat   # jmena enumu a konvertoru jako gram (CmmBasic_kind, toBasic_kind)
   grammar.openFile (inputFileName)
   grammar.parseRules ()
   grammar.close ()
   grammar.addTags ()   # tag hodnoty trid bez vlastni hodnoty (jako gram add_tags)

   if opts.gram_compat :
      product.gram_compat = True
      # gram: volby z options { ... } v gramatice (CLI ma prednost);
      # jmena, ktera grm resi jinak (common_header, automatic_namespace,
      # store_first_location, rule_prefix, tag_*), ignoruje - odpovidaji
      # grm vestavenym hodnotam
      o = grammar.option_dict
      if opts.class_name == "" and "parser_class" in o :
         product.class_name = o ["parser_class"]
      if opts.lexer_name == "" and "lexer_super_class" in o :
         product.lexer_name = o ["lexer_super_class"]
         lexer_base_given = True
      if opts.lexer_alias == "" and "lexer_class" in o :
         product.lexer_alias = o ["lexer_class"]
      if opts.base_name == "" and "basic_type" in o :
         product.base_name = o ["basic_type"]
      if opts.symbol_name == "" and "symbol_type" in o :
         product.symbol_name = o ["symbol_type"]
      if headerFileName == "" and o.get ("parser_name", "") != "" :
         headerFileName = o ["parser_name"] + ".hpp"
         codeFileName = o ["parser_name"] + ".cpp"
         product.parser_header = os.path.basename (headerFileName)
      # extension { ... }: lexer_include -> lexer_header (jako --lexer),
      # common_include -> dalsi #include (jako < header "..." >)
      ext = grammar.extension_dict
      if opts.lexer == "" and len (ext.get ("lexer_include", [ ])) > 0 :
         product.lexer_header = ext ["lexer_include"] [0]
      for name in ext.get ("common_include", [ ]) :
         grammar.header_list.append (name)

   # C++ parser nad lexer-bazi s clenem symbol (EnvInput/TextInput) pouziva
   # zdedeny clen symbol (jako stary gram) - vlastni clen token se negeneruje
   # a alias v parser-members neni potreba; --token-name to umozni prebit
   if opts.token_name != "" :
      product.token_name = opts.token_name
   elif product.cpp and lexer_base_given :
      product.token_inherited = True
      product.token_name = "symbol"

   if product.csharp :
      product.open (codeFileName)
      product.parserCSharp (grammar, opts.ns)
      product.close ()
   elif product.java :
      product.open (codeFileName)
      product.parserJava (grammar, opts.ns)
      product.close ()
   elif product.pascal :
      product.open (codeFileName)
      product.parserPascal (grammar, opts.ns)
      product.close ()
      pascal_fixup (codeFileName)
   elif product.vala :
      product.open (codeFileName)
      product.parserVala (grammar, opts.ns)
      product.close ()
   elif product.js :
      product.open (codeFileName)
      product.parserJavaScript (grammar)
      product.close ()
   elif product.rust :
      product.open (codeFileName)
      product.parserRust (grammar)
      product.close ()
   else :
      if product.gram_compat :
         # rozdeleny vystup podle options (jako gram): common_header/lexer_name/
         # description_output; bez nich zuzane vse v cmm_parser.hpp/cpp
         data_name = grammar.option_dict.get ("common_header", "")
         if data_name == "" :
            data_name = grammar.option_dict.get ("common_name", "")
         lexer_file_name = grammar.option_dict.get ("lexer_name", "")
         if data_name != "" and lexer_file_name != "" :
            product.split_outputs = True
            product.data_header = data_name + ".hpp"
            product.data_code = data_name + ".cpp"
            product.lexer_file = lexer_file_name
            product.lexer_class_name = grammar.option_dict.get ("lexer_class", "Lexer")
            product.description_file = grammar.option_dict.get ("description_output", "")
            # zasobnik vytvorenych uzlu (jako gram with_stack; gram ma
            # default true - gram/grammar.h setup, proto i --gram-compat)
            product.with_stack = grammar.option_dict.get ("with_stack", True if product.gram_compat else False) == True
            # virtual u parse_* metod (jako gram virtual_parse; CmmCompiler
            # prekryva parse_declaration / parse_member_item - library headers)
            product.virtual_parse = grammar.option_dict.get ("virtual_parse", False) == True

      if product.split_outputs :
         # soubory z options prijdou vedle parseru (jmena v includes jsou holá)
         out_dir = os.path.dirname (os.path.abspath (headerFileName))
         def path (name) :
            return name if os.path.isabs (name) else os.path.join (out_dir, name)
         product.open (path (product.data_header))
         product.dataHeader (grammar)
         product.close ()
         product.open (path (product.data_code))
         product.dataCode (grammar)
         product.close ()
         product.open (path (product.lexer_file + ".hpp"))
         product.lexerHeader (grammar)
         product.close ()
         product.open (path (product.lexer_file + ".cpp"))
         product.lexerCode (grammar)
         product.close ()

      product.open (headerFileName)
      product.parserHeader (grammar, headerFileName)
      product.close ()

      product.open (codeFileName)
      product.parserCode (grammar)
      product.close ()

      if product.description_file != "" :
         product.open (path (product.description_file))
         product.descriptionCode (grammar)
         product.close ()

# --------------------------------------------------------------------------

# kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
