// source compiled by cmm --lib-headers (only compiled, not linked): std::vector, streams and
// std::getline from the replacement headers of include/cxx, getline of stdio.h
#include <stdio.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
using namespace std;
typedef std::vector <string> string_list;

string join (string_list list)
{
   string txt = "";
   int cnt = list.size ();
   for (int inx = 0; inx < cnt; inx++)
   {
      if (inx != 0) txt += " ";
      txt += list [inx];
   }
   return txt;
}

string_list lines (string name)
{
   string_list result;
   ifstream f (name.c_str ());
   if (f.good ())
   {
      string line;
      while (std::getline (f, line)) result.push_back (line);
      f.close ();
   }
   return result;
}

string whole (string name)
{
   string result = "";
   ifstream f (name.c_str ());
   if (f.is_open ())
   {
      stringstream buffer;
      buffer << f.rdbuf ();
      result = buffer.str ();
   }
   return result;
}

long first_line (FILE * f)
{
   char * buf = NULL;
   size_t size = 0;
   return getline (&buf, &size, f);
}
