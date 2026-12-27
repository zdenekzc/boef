#!/usr/bin/env python3
# compare-funcs.py OLD NEW - compare two outputs of cmm by their parts, not by their order
# (docs/single-pass.md S0, for the steps that change the order of the functions):
#   x.c          the blocks of the top level (a line at the column 0 with the indented lines and
#                the braces after it: a function, a structure, a prototype, a table)
#   x.asm.nolab  the blocks that start with a label of a function or of data (pasm text)
#   x.ll         the definitions and declarations of LLVM IR (a line at the column 0 with what follows)
# Left out: the numbers of the hidden variables of the lowering (cm_t12 => cm_tN), of the labels
# (L12 => L) and of the names of pasm (N25_sum => N_sum, X3_printf => X_printf), of LLVM values
# (%12 => %N). Prints the blocks that are only in one of the two; exit code 1 when any.
import re, sys

def norm (line):
   line = re.sub (r'\bcm_([a-z]*)[0-9]+\b', r'cm_\1N', line)
   line = re.sub (r'\bL[0-9]+\b', 'L', line)
   line = re.sub (r'\bEHL[0-9]+\b', 'EHL', line)
   line = re.sub (r'\b([NXD])[0-9]+_', r'\1_', line)
   line = re.sub (r'%[0-9]+\b', '%N', line)
   return line

def blocks (path):
   try:
      text = open (path, encoding = "utf-8", errors = "replace").read ()
   except OSError:
      return None
   result = {}
   cur = []
   def flush ():
      if cur:
         key = "\n".join (cur)
         result [key] = result.get (key, 0) + 1
   asm = path.endswith (".nolab") or path.endswith (".asm")
   for line in text.split ("\n"):
      line = norm (line.rstrip ())
      if asm:
         # a new block at a label at the column 0 (code or data), not at the local labels L
         start = re.match (r'^[A-Za-z_][A-Za-z0-9_$.]*:', line) is not None and not re.match (r'^(L|EHL):', line)
      else:
         start = line != "" and not line [0].isspace () and line [0] not in "{}" and not line.startswith ("};")
      if start:
         flush ()
         cur = [line]
      elif line.strip () != "":
         cur.append (line)
   flush ()
   return result

def main ():
   if len (sys.argv) != 3:
      print ("usage: compare-funcs.py OLD NEW"); return 2
   a = blocks (sys.argv [1]); b = blocks (sys.argv [2])
   if a is None or b is None:
      print ("  missing: " + (sys.argv [1] if a is None else sys.argv [2])); return 1
   only_a = [k for k in a if b.get (k, 0) < a [k]]
   only_b = [k for k in b if a.get (k, 0) < b [k]]
   for k in only_a [:3]: print ("  only in the old: " + k.split ("\n") [0] [:110])
   for k in only_b [:3]: print ("  only in the new: " + k.split ("\n") [0] [:110])
   if only_a or only_b:
      print ("  %d blocks only in the old, %d only in the new" % (len (only_a), len (only_b)))
      return 1
   return 0

if __name__ == "__main__":
   sys.exit (main ())
