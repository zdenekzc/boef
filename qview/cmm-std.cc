/* cmm-std.cc - support of qview compiled by cmm (build-cmm.sh), compiled by g++ with the old
   ABI of std::string (-D_GLIBCXX_USE_CXX11_ABI=0: one pointer, the layout cmm uses).

   1. The standard library of C++ under the names that the objects of cmm call: cmm has its own
      declaration of std::string (cmm/lib/cmm-string-rc.h: find (char, long), operator [] (int),
      string (const char *, int), cm_str_cat) and replacement headers for std::vector and the
      streams (cminirt/include/cxx). The functions here have these symbols (asm labels) and work
      with the real objects of libstdc++ - the layouts are the same (string: a pointer, vector:
      three pointers; the streams fit into the sizes of the replacement headers).
   2. Members of classes of Qt that g++ makes only where they are used (implicit operator =,
      copy constructor, instances of templates): used here, so that their code exists. The file
      is compiled with -fkeep-inline-functions: also the inline functions of the included
      headers of Qt that g++ never calls (constexpr QRectF (), QString::trimmed () &&,
      QMetaTypeId2 <QColor>::qt_metatype_id ()). */

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <new>
#include <cstdlib>
#include <cstring>

#include <QStringList>
#include <QTextCharFormat>
#include <QByteArray>
#include <QVector>
#include <QPointF>
#include <QRectF>
#include <QColor>
#include <QVariant>
#include "edit.h"   // Bookmark

using std::string;
typedef std::vector <string> string_list;

#define CM_SYM(text) __asm__ (text)

/* ---- assert (cmm: a function of include/assert.h) ---- */

#undef assert
extern "C" void assert (bool cond)
{
   if (! cond)
   {
      fprintf (stderr, "Assertion failed\n");
      abort ();
   }
}

/* ---- std::string ---- */

void cm_string_ctor_chars (string * self, const char * s) CM_SYM ("_ZNSsC1EPKc");
void cm_string_ctor_chars (string * self, const char * s) { new (self) string (s != nullptr ? s : ""); }

void cm_string_ctor_chars_n (string * self, const char * s, int n) CM_SYM ("_ZNSsC1EPKci");
void cm_string_ctor_chars_n (string * self, const char * s, int n) { new (self) string (s, (size_t) n); }

char & cm_string_index (string * self, int i) CM_SYM ("_ZNSsixEi");
char & cm_string_index (string * self, int i) { return (* self) [(size_t) i]; }

long cm_string_find_char (const string * self, char c, long pos) CM_SYM ("_ZNKSs4findEcl");
long cm_string_find_char (const string * self, char c, long pos) { return (long) self->find (c, (size_t) pos); }

long cm_string_find_chars (const string * self, const char * s, long pos) CM_SYM ("_ZNKSs4findEPKcl");
long cm_string_find_chars (const string * self, const char * s, long pos) { return (long) self->find (s, (size_t) pos); }

long cm_string_find_string (const string * self, const string & s, long pos) CM_SYM ("_ZNKSs4findERKSsl");
long cm_string_find_string (const string * self, const string & s, long pos) { return (long) self->find (s, (size_t) pos); }

string cm_string_substr (const string * self, long pos, long n) CM_SYM ("_ZNKSs6substrEll");
string cm_string_substr (const string * self, long pos, long n)
{
   if ((size_t) pos > self->length ()) return string ();
   return self->substr ((size_t) pos, n < 0 ? string::npos : (size_t) n);
}

string cm_str_cat_std (const char * a, int na, const char * b, int nb) CM_SYM ("_ZSt10cm_str_catPKciS0_i");
string cm_str_cat_std (const char * a, int na, const char * b, int nb)
{
   string r (a, (size_t) na);
   r.append (b, (size_t) nb);
   return r;
}

/* ---- std::vector <std::string> (the only instance qview uses: string_list of opt.h) ---- */

void cm_vector_ctor (string_list * self) CM_SYM ("_ZNSt6vectorISsEC1Ev");
void cm_vector_ctor (string_list * self) { new (self) string_list (); }

void cm_vector_copy (string_list * self, const string_list & other) CM_SYM ("_ZNSt6vectorISsEC1ERKS0_");
void cm_vector_copy (string_list * self, const string_list & other) { new (self) string_list (other); }

void cm_vector_dtor (string_list * self) CM_SYM ("_ZNSt6vectorISsED1Ev");
void cm_vector_dtor (string_list * self) { self->~string_list (); }

string_list & cm_vector_assign (string_list * self, const string_list & other) CM_SYM ("_ZNSt6vectorISsEaSERKS0_");
string_list & cm_vector_assign (string_list * self, const string_list & other) { * self = other; return * self; }

unsigned long cm_vector_size (const string_list * self) CM_SYM ("_ZNKSt6vectorISsE4sizeEv");
unsigned long cm_vector_size (const string_list * self) { return self->size (); }

void cm_vector_push_back (string_list * self, const string & value) CM_SYM ("_ZNSt6vectorISsE9push_backERKSs");
void cm_vector_push_back (string_list * self, const string & value) { self->push_back (value); }

string & cm_vector_index (string_list * self, unsigned long inx) CM_SYM ("_ZNSt6vectorISsEixEm");
string & cm_vector_index (string_list * self, unsigned long inx) { return (* self) [inx]; }

/* add_list of opt.h (inline: g++ names it with the real std::vector) */
void cm_add_list (string_list & target, string_list list) CM_SYM ("_Z8add_listRSt6vectorISsES0_");
void cm_add_list (string_list & target, string_list list) { target.insert (target.end (), list.begin (), list.end ()); }

/* ---- streams: std::ifstream, std::stringstream (read_file, read_compile_options of opt.cc) ---- */

void cm_ifstream_ctor (std::ifstream * self, const char * name) CM_SYM ("_ZNSt8ifstreamC1EPKc");
void cm_ifstream_ctor (std::ifstream * self, const char * name) { new (self) std::ifstream (name); }

void cm_ifstream_dtor (std::ifstream * self) CM_SYM ("_ZNSt8ifstreamD1Ev");
void cm_ifstream_dtor (std::ifstream * self) { self->~basic_ifstream (); }

void cm_ifstream_close (std::ifstream * self) CM_SYM ("_ZNSt8ifstream5closeEv");
void cm_ifstream_close (std::ifstream * self) { self->close (); }

bool cm_ifstream_is_open (const std::ifstream * self) CM_SYM ("_ZNKSt8ifstream7is_openEv");
bool cm_ifstream_is_open (const std::ifstream * self) { return self->is_open (); }

/* (the object of a call through std::istream is a std::ifstream in qview: the same address) */
bool cm_istream_good (const std::ifstream * self) CM_SYM ("_ZNKSt7istream4goodEv");
bool cm_istream_good (const std::ifstream * self) { return self->good (); }

bool cm_istream_bool (const std::ifstream * self) CM_SYM ("_ZNKSt7istreamcvbEv");
bool cm_istream_bool (const std::ifstream * self) { return ! self->fail (); }

std::streambuf * cm_istream_rdbuf (const std::ifstream * self) CM_SYM ("_ZNKSt7istream5rdbufEv");
std::streambuf * cm_istream_rdbuf (const std::ifstream * self) { return self->rdbuf (); }

void cm_stringstream_ctor (std::stringstream * self) CM_SYM ("_ZNSt12stringstreamC1Ev");
void cm_stringstream_ctor (std::stringstream * self) { new (self) std::stringstream (); }

void cm_stringstream_dtor (std::stringstream * self) CM_SYM ("_ZNSt12stringstreamD1Ev");
void cm_stringstream_dtor (std::stringstream * self) { self->~basic_stringstream (); }

string cm_stringstream_str (const std::stringstream * self) CM_SYM ("_ZNKSt12stringstream3strEv");
string cm_stringstream_str (const std::stringstream * self) { return self->str (); }

/* (buffer << f.rdbuf (): the object is a std::stringstream - in the replacement header it is
   derived from std::ostream at the same address) */
std::stringstream & cm_ostream_put_buf (std::stringstream * self, std::streambuf * sb) CM_SYM ("_ZNSt7ostreamlsEPSt9streambuf");
std::stringstream & cm_ostream_put_buf (std::stringstream * self, std::streambuf * sb) { (* self) << sb; return * self; }

/* ---- members of classes of Qt made by g++ where they are used ---- */

void cm_qt_members ()
{
   QStringList sa, sb;
   sa = sb;
   QTextCharFormat fa, fb;
   fa = fb;
   QList <QByteArray> ba, bb;
   ba = bb;
   QList <Bookmark> ka;
   QList <Bookmark> kb (ka);
   QVector <QPointF> pv;
   QPointF pt (0, 0);
   pv << pt;
   QList <int> li;   // (qedit)
   if (li.count () > 0) li [0] = 1;
}
