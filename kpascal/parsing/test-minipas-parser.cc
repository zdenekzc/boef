#include "minipas_ide_parser.h"
#include "inf.h"

#include <csetjmp>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

OPEN_NAMESPACE

static int declarationCount (MiniPasModule * module)
{
   if (module == nullptr) return -1;
   int result = 0;
   if (module->interface_decl != nullptr) result += module->interface_decl->items.size ();
   if (module->implementation_decl != nullptr) result += module->implementation_decl->items.size ();
   return result;
}

static bool parseFile (const char * name)
{
   std::ifstream file (name);
   if (! file)
   {
      std::printf ("%s: cannot read\n", name);
      return false;
   }
   std::stringstream buffer;
   buffer << file.rdbuf ();

   jmp_buf savedJump;
   std::memcpy (savedJump, error_jump, sizeof (jmp_buf));
   const bool savedReady = error_jump_ready;
   bool ok = false;
   error_jump_ready = true;

   if (setjmp (error_jump) == 0)
   {
      MiniPasIdeParser parser;
      parser.opt.lowerCaseIdentifiers = false;
      parser.opt.pascalNumbers = true;
      parser.opt.pascalStrings = true;
      parser.opt.pascalComments = true;
      if (std::getenv ("MINIPAS_TOKENS") != nullptr)
      {
         enable_info_messages ();
         parser.opt.showTokens = true;
      }
      parser.openString (buffer.str ());
      parser.setFileName (name);
      parser.getToken ();
      MiniPasModule * module = parser.parse_module_decl ();
      parser.checkEnd ();
      parser.close ();

      if (module != nullptr && ! module->name.empty ())
      {
         std::printf ("%s: OK (%s, %d declaration sections)\n",
                      module->name.c_str (), name, declarationCount (module));
         ok = true;
      }
   }
   else
   {
      std::printf ("%s: ERROR %s at %d:%d\n", name, last_error_msg.c_str (),
                   last_error_line, last_error_column);
   }

   std::memcpy (error_jump, savedJump, sizeof (jmp_buf));
   error_jump_ready = savedReady;
   return ok;
}

CLOSE_NAMESPACE

int main (int argc, char ** argv)
{
   USING_NAMESPACE
   disable_error_messages ();
   disable_info_messages ();
   disable_warnings ();

   bool expectError = false;
   int first = 1;
   if (argc > 1 && std::strcmp (argv[1], "--expect-error") == 0)
   {
      expectError = true;
      first = 2;
   }
   if (first >= argc) return 2;

   int ok = 0;
   int bad = 0;
   for (int i = first; i < argc; ++ i)
   {
      const bool parsed = parseFile (argv[i]);
      if (parsed != expectError) ++ ok;
      else ++ bad;
   }
   std::printf ("== %d OK, %d ERROR\n", ok, bad);
   return bad == 0 ? 0 : 1;
}
