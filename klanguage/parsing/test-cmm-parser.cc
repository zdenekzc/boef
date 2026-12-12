/* test-cmm-parser.cc - samostatny test parseru C-- (bez KDevelop).

   make -C klanguage test-parser
*/

#include "cmm_ide_parser.h"
#include "inf.h"

#include <csetjmp>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <sstream>

using namespace Easy;

/* --------------------------------------------------------------------- */

static bool parse_file (const char * name)
{
   std::ifstream f (name);
   if (! f)
   {
      printf ("%s: cannot read\n", name);
      return false;
   }

   std::stringstream ss;
   ss << f.rdbuf ();

   jmp_buf saved_jump;
   memcpy (saved_jump, error_jump, sizeof (jmp_buf));
   bool saved_ready = error_jump_ready;

   bool ok = false;
   error_jump_ready = true;

   if (setjmp (error_jump) == 0)
   {
      EasyCmmParser parser;
      parser.openString (ss.str ());
      parser.setFileName (name);
      parser.getToken ();
      CmmItemSect * list = parser.parse_declaration_list ();
      parser.checkEnd ();
      parser.close ();

      printf ("%s: OK (%d items)\n", name, list != nullptr ? list->items.size () : -1);
      ok = true;
   }
   else
   {
      printf ("%s: ERROR %s at %d:%d\n", name, last_error_msg.c_str (), last_error_line, last_error_column);
   }

   memcpy (error_jump, saved_jump, sizeof (jmp_buf));
   error_jump_ready = saved_ready;
   return ok;
}

int main (int argc, char ** argv)
{
   disable_error_messages ();
   disable_info_messages ();
   disable_warnings ();

   int ok = 0, bad = 0;
   for (int i = 1; i < argc; i ++)
   {
      if (parse_file (argv[i])) ok ++;
      else bad ++;
   }
   printf ("== %d OK, %d ERROR\n", ok, bad);
   return bad == 0 ? 0 : 1;
}
