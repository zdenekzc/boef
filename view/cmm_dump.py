"""Trees for the Classes and Tree tabs from the cmm.bin dump.

cmm.bin --dump-decl --dump-ast --dump-out FILE (cmm/dump.cc) writes text in
C++ style, one node per line, 1 space of indentation per level:

   [role: ]Type [name] [@file:line:column] { prop=value; flag; unknown?; }
   [role: ]Type [name] [@file:line:column] { prop=value; ...         (children follow)
   }

Deeper than 40 levels the indentation stays at 40 and the line starts with
"[depth] ".  The declaration tree (--dump-decl) comes first, the AST
(--dump-ast) is the top-level node "Ast { ... }".

Each tree item gets src_file / src_line / src_column (double click opens
the editor, tree.py treeItemSource) and obj = DumpNode (click shows its
properties, prop.py showClass via _only_properties_).
"""

import os, re

from PyQt5.QtGui import QColor
from PyQt5.QtWidgets import QTreeWidget

from tree import TreeItem

# --------------------------------------------------------------------------

class DumpNode (object) :
   "One node of the dump; dump properties are readable as attributes."

   def __init__ (self) :
       self.fields = { }        # ordered: what the Properties tab shows
       self.children = [ ]
       self.item_name = ""
       self.node_class = ""     # CmmSimpleDecl, CmmClass, ...
       self.role = ""           # AST: name of the field in the parent node
       self.src_file = None
       self.src_line = None
       self.src_column = None

   @property
   def _only_properties_ (self) :
       return list (self.fields.keys ())

   def __getattr__ (self, name) :
       # only called for names that are not normal attributes
       fields = self.__dict__.get ("fields")
       if fields is not None and name in fields :
          return fields [name]
       raise AttributeError (name)

   def prop (self, name, default = None) :
       return self.fields.get (name, default)

class DumpRef (object) :
   """Reference to another node: value Name@file:line:column (dump_ref in
   cmm/dump.cc), e.g. item_decl, item_type, item_context.  Properties shows
   it as a link, a click selects the declaration (win.showDumpRef)."""

   def __init__ (self, text, fileName, line, column) :
       self.text = text
       self.src_file = fileName
       self.src_line = line
       self.src_column = column

   def __str__ (self) :
       return self.text

   def name (self) :
       "Name of the declaration: last part of N::C::name@file:line:column."
       qual = self.text [: self.text.rfind ("@")]
       return qual.split ("::") [-1]

# --------------------------------------------------------------------------

_ref_pattern = re.compile (r"^(.*)@(\S+):(\d+):(\d+)$")

def _value (text, root_dir) :
   if text.startswith ('"') and text.endswith ('"') and len (text) >= 2 :
      return _unquote (text)
   m = _ref_pattern.match (text)
   if m != None :
      fileName = m.group (2)
      if not os.path.isabs (fileName) :
         fileName = os.path.normpath (os.path.join (root_dir, fileName))
      return DumpRef (text, fileName, int (m.group (3)), int (m.group (4)))
   return text

_head_pattern = re.compile (
   r"^(?:(\w+): )?"                       # role
   r"(\S+)"                               # node class
   r"(?: ([^@ ][^@]*?))?"                 # name (never starts with @)
   r"(?: @(\S+):(\d+):(\d+))?"            # position
   r" \{(.*)$")                           # properties

_depth_pattern = re.compile (r"^\[\d+\] ")

def _unquote (text) :
   result = ""
   inx = 1
   while inx < len (text) - 1 :
      c = text [inx]
      if c == "\\" and inx + 1 < len (text) - 1 :
         inx = inx + 1
         c = { "n" : "\n", "t" : "\t", "r" : "\r" }.get (text [inx], text [inx])
      result = result + c
      inx = inx + 1
   return result

def _split_props (text) :
   "Split 'a=1; b; c=\"x; y\"; }' into tokens; returns (tokens, closed)."
   tokens = [ ]
   current = ""
   in_quote = False
   inx = 0
   while inx < len (text) :
      c = text [inx]
      if in_quote :
         current = current + c
         if c == "\\" and inx + 1 < len (text) :
            inx = inx + 1
            current = current + text [inx]
         elif c == '"' :
            in_quote = False
      elif c == '"' :
         in_quote = True
         current = current + c
      elif c == ";" :
         tokens.append (current.strip ())
         current = ""
      else :
         current = current + c
      inx = inx + 1
   rest = current.strip ()
   closed = rest == "}"
   if rest != "" and not closed :
      tokens.append (rest)
   return [ t for t in tokens if t != "" ], closed

_node_types = { }

def _new_node (node_class) :
   "DumpNode subclass named after the cmm class: Properties shows it as (type)."
   cls = _node_types.get (node_class)
   if cls == None :
      name = node_class if node_class.isidentifier () else "DumpNode"
      cls = type (name, (DumpNode,), { })
      _node_types [node_class] = cls
   return cls ()

def _parse_head (text, root_dir) :
   m = _head_pattern.match (text)
   if m == None :
      return None, False
   node = _new_node (m.group (2))
   node.role = m.group (1) or ""
   node.node_class = m.group (2)
   node.item_name = m.group (3) or ""
   fileName = m.group (4)
   if fileName != None :
      if not os.path.isabs (fileName) :
         fileName = os.path.normpath (os.path.join (root_dir, fileName))
      node.src_file = fileName
      node.src_line = int (m.group (5))
      node.src_column = int (m.group (6))

   if node.role != "" :
      node.fields ["(role)"] = node.role
   if node.src_file != None :
      node.fields ["(position)"] = (m.group (4) + ":" + m.group (5) + ":" + m.group (6))

   tokens, closed = _split_props (m.group (7))
   for token in tokens :
      if "=" in token :
         key, value = token.split ("=", 1)
         node.fields [key] = _value (value, root_dir)
      elif token.endswith ("?") :
         node.fields [token [:-1]] = "(unknown type)"
      else :
         node.fields [token] = True
   return node, closed

def parseDump (fileName, root_dir) :
   "Returns (declarations, ast): lists of top-level DumpNode."
   top = [ ]
   stack = [ ]
   with open (fileName, encoding = "utf-8", errors = "replace") as f :
      for line in f :
         text = line.strip ()
         text = _depth_pattern.sub ("", text)
         if text == "" :
            continue
         if text == "}" :
            if len (stack) > 0 :
               stack.pop ()
            continue
         node, closed = _parse_head (text, root_dir)
         if node == None :
            continue
         if len (stack) > 0 :
            stack [-1].children.append (node)
         else :
            top.append (node)
         if not closed :
            stack.append (node)

   declarations = [ ]
   ast = [ ]
   for node in top :
      if node.node_class == "Ast" and node.item_name == "" and node.src_file == None :
         ast.extend (node.children)
      else :
         declarations.append (node)
   return declarations, ast

# --------------------------------------------------------------------------

def _decl_icon (node) :
   if node.node_class in ("CmmClass", "CmmTypedefDecl") :
      return "code-class"
   if node.node_class == "CmmNamespace" :
      return "code-context"
   if node.node_class == "CmmEnum" :
      return "code-typedef"
   if node.prop ("function") or "Constructor" in node.node_class or "Destructor" in node.node_class :
      return "code-function"
   return "code-variable"

def _add_item (parent, node, text, icon, ink = None) :
   item = TreeItem (parent, text)
   item.obj = node
   if node.src_file != None :
      item.src_file = node.src_file
      item.src_line = node.src_line
      item.src_column = node.src_column
   item.setToolTip (0, node.fields.get ("(position)", node.node_class))
   if icon != None :
      item.addIcon (icon)
   if ink != None :
      item.setForeground (0, QColor (ink))
   return item

def _fill_declarations (parent, nodes) :
   for node in nodes :
      text = node.item_name if node.item_name != "" else node.node_class
      type_text = node.prop ("type")
      if type_text not in (None, True) and not node.children :
         text = text + " : " + type_text
      item = _add_item (parent, node, text, _decl_icon (node))
      _fill_declarations (item, node.children)

def _ast_text (node) :
   text = node.node_class
   if node.item_name != "" :
      text = text + " " + node.item_name
   if node.role != "" :
      text = node.role + ": " + text
   return text

def _fill_ast (parent, nodes) :
   # iterative (deep expressions), children in source order
   work = [ (parent, nodes) ]
   while work :
      above, items = work.pop ()
      for node in items :
         ink = "#00316e" if node.prop ("kind", "").endswith ("Decl") or node.node_class == "CmmClass" else None
         item = _add_item (above, node, _ast_text (node), None, ink)
         if node.children :
            work.append ((item, node.children))

def showDump (win, fileName, root_dir) :
   "Fill win.classes (declarations) and win.tree (AST) from a dump file."
   declarations, ast = parseDump (fileName, root_dir)

   win.classes.clear ()
   _fill_declarations (win.classes, declarations)
   for inx in range (win.classes.topLevelItemCount ()) :
      win.classes.topLevelItem (inx).setExpanded (True)

   win.tree.clear ()
   _fill_ast (win.tree, ast)

   return len (declarations), len (ast)

# kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
