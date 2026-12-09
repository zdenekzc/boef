/* dump-filter.inc - filtr vypisu AST (--dump-ast), vklada ho dump.cc

   Vraci pro kazdy uzel AST (depth = hloubka od deklarace nejvyssi urovne):
      dumpAll     vypsat uzel i cely podstrom (filtr se v podstromu uz nevola)
      dumpSkip    vynechat uzel i podstrom
      dumpSearch  uzel nevypsat, hledat dal v jeho podrizenych; pred nalezem
                  se vypise radka kontextu "// v N::Trida::metoda @soubor:radek:sloupec"

   Pri ladeni ho Claude upravi pro konkretni problem a cmm se prelozi znovu
   (make cmm.bin), napr. jen volani:
      if (node->kind == callExpr) return dumpAll;
      return dumpSearch;
   Vychozi verze vypise vse. Filtr podle jmena (--dump-ast=jmeno) se uplatni pred nim. */

int dump_filter (CmmBasic * node, int depth)
{
   return dumpAll;
}
