/* basic-impl.h - helpers shared by the files split from basic.cc (included inside the
   namespace; docs/refactoring.md R7) */

#ifndef BASIC_IMPL_H
#define BASIC_IMPL_H

typedef CmmBasic_kind CmmKind;

char * cpp_operator_new (long size);   // basic-cpp.inc (basic-ffi.cc): operator new (objekt tridy C++)



/* double v value_t: 64bitovy obraz (jako instr-asm.cc); float = double zaokrouhleny */
static inline value_t d2v (double d)
{
   value_t v;
   memcpy (&v, &d, 8);
   return v;
}

static inline double v2d (value_t v)
{
   double d;
   memcpy (&d, &v, 8);
   return d;
}

static inline double to_double (value_t v, CmmType * type)
{
   if (is_real_type (type)) return v2d (v);
   if (is_unsigned_type (type)) return (double) (unsigned long long) v;
   return (double) v;
}

static inline int escape_char (const string & text, size_t & i)
{
   // text [i] je za zpetnym lomitkem
   char c = text [i ++];
   switch (c)
   {
      case 'n': return '\n';
      case 't': return '\t';
      case 'r': return '\r';
      case 'a': return '\a';
      case 'b': return '\b';
      case 'f': return '\f';
      case 'v': return '\v';
      case 'x':
      {
         int v = 0;
         while (i < text.length () && isxdigit ((unsigned char) text [i]))
         {
            char h = text [i ++];
            v = v * 16 + (isdigit ((unsigned char) h) ? h - '0' : (tolower (h) - 'a' + 10));
         }
         return v;
      }
      default:
         if (c >= '0' && c <= '7')
         {
            int v = c - '0';
            for (int k = 0; k < 2 && i < text.length () && text [i] >= '0' && text [i] <= '7'; k++)
               v = v * 8 + (text [i ++] - '0');
            return v;
         }
         return (unsigned char) c;
   }
}

/* "ab\n" => bajty (bez uvozovek) */
static inline string decode (string text)
{
   if (text.length () >= 2 && (text [0] == '"' || text [0] == '\''))
      text = text.substr (1, text.length () - 2);
   string result;
   for (size_t i = 0; i < text.length (); )
   {
      if (text [i] == '\\' && i + 1 < text.length ())
      {
         i ++;
         result += (char) escape_char (text, i);
      }
      else
         result += text [i ++];
   }
   return result;
}

/* text retezcoveho literalu vcetne pokracovani "ab" "cd" */
static inline string string_bytes (CmmStringValue * sv)
{
   string text = decode (sv->value);
   if (sv->cont != nullptr)
      for (CmmStringItem * it = sv->cont->first; it != nullptr; it = it->next)
         text += decode (it->value);
   return text;
}

static inline double real_value (string text)
{
   // 1.5, 1e3, 1.25f, 2.0L
   while (text.length () > 0 && strchr ("fFlL", text [text.length () - 1]) != nullptr)
      text = text.substr (0, text.length () - 1);
   return strtod (text.c_str (), nullptr);
}

#endif
