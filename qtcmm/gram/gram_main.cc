
/* gram_main.cc */

#include "grammar.h"

#include "inf.h"
#include "str.h"


OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

// global variables
static string gram_name = ""; // input grammar

static string inp_dir = "";
static string out_dir = "";

/* ---------------------------------------------------------------------- */

static void usage ()
{
   err_putln ("Usage: " + get_prog_name () + " [options]... input-file");
   err_putln ("");
   err_putln ("A program for translation of .g files to .gpp, .hpp, .cpp, ...");
   err_putln ("");
   err_putln ("Options:");
   err_putln ("  input_dir=DIR              input directory");
   err_putln ("  output_dir=DIR             output directory");
   err_putln ("");
}

/* ---------------------------------------------------------------------- */

void compile_gram_options (int argc, char * argv [])
{
   // command line parameters

   for (int i = 1; i < argc; i++)
   {
      string txt = argv [i];

      if (hasPrefix (txt, "input_dir=")) // option compatible with java
      {
         if (inp_dir != "")
            gram_error ("Input directory name already defined " + inp_dir);
         inp_dir = removePrefix (txt, "input_dir=");
      }

      else if (hasPrefix (txt, "output_dir="))
      {
         if (out_dir != "")
            gram_error ("Output directory name already defined");
         out_dir = removePrefix (txt, "output_dir=");
      }

      else if (txt == "--help")
      {
         usage ();
      }

      else if (txt[0] == '-')
      {
         usage ();
         gram_error ("Unknown option: " + txt);
      }

      else
      {
         if (gram_name != "")
            gram_error ("Input file name already defined");
         gram_name = txt;
      }
   }

   if (gram_name == "") gram_error ("Missing input file name");
}

/* ---------------------------------------------------------------------- */

void compile_gram_body ()
{
   info (gram_name);

   GramEnv * env = new GramEnv;

   env->inp_name = gram_name;
   env->inp_dir = inp_dir;
   env->out_dir = out_dir;

   env->process_grammar ();
}

/* ---------------------------------------------------------------------- */

extern "C" int main (int argc, char * argv [])
{
   set_prog_name ("gram");

   set_error_handlers ();
   
   enable_debug_messages ();
   enable_warnings ();

   enable_error_trace ();
   enable_abort_trace ();

   int err_code = 0;

   // misto try / catch: chyba (raise_error v inf.cc) skoci sem pres longjmp
   error_jump_ready = true;
   if (setjmp (error_jump) == 0)
   {
      compile_gram_options (argc, argv);
      compile_gram_body ();
   }
   else
   {
      if (! last_error_shown)
         show_error (last_error_msg, last_error_file_name, last_error_line, last_error_column);
      err_code = 1;
   }
   error_jump_ready = false;

   if (err_code == 0)
   {
      show_info ("O.K.");
   }

   return err_code;
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
