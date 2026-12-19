/* tpl-forms.c - function templates as Qt 4 uses them: an explicit specialization chosen by the
   types of the arguments (qt_memfill), a template named with explicit arguments behind an
   ordinary overload (qt_memconvert), a template as a value (qRegisterMetaType), mixed integer
   types in the deduction (qMin (len, qint64 (n) - i)) */
#include <stdio.h>
#include <string.h>
template <class T> void mfill (T * dest, T value, int count);
template<> inline void mfill (unsigned int * dest, unsigned int color, int count) { for (int i = 0; i < count; i ++) dest [i] = color + 1; }
template<> inline void mfill (unsigned char * dest, unsigned char color, int count) { memset (dest, color, count); }
template <class T> inline void mfill (T * dest, T value, int count) { for (int i = 0; i < count; i ++) dest [i] = value; }
template <class T> inline void rfill (T * dest, T value, int w) { char * d = reinterpret_cast<char*>(dest); mfill (reinterpret_cast<T*>(d), value, w); }
template <class DST, class SRC> inline void mconv (DST * dest, const SRC * src, int count)
{ for (int i = 0; i < count; i ++) dest [i] = (DST) src [i]; }
inline void mconv (char * dest, const char * src, int count) { for (int i = 0; i < count; i ++) dest [i] = src [i] + 1; }
template <class DST, class SRC> inline void rconv (DST * dest, const SRC * src, int w)
{
   char * d = (char *) dest; const char * s = (const char *) src;
   mconv<DST,SRC>((DST*)d, (const SRC*)s, w);
}
template <class T> void * make (const T * t) { static T copy; if (t != nullptr) copy = * t; return & copy; }
template <class T> int reg (const char * name, T * dummy = 0)
{
   typedef void * (* MakePtr) (const T *);
   MakePtr m = make <T>;
   int v = 42;
   int * p = (int *) m ((const T *) & v);
   printf ("%s %d\n", name, (int) * p);
   return sizeof (T);
}
typedef long long qint64;
template <typename T> inline const T & qMin (const T & a, const T & b) { if (a < b) return a; return b; }
struct B { int size () const { return 10; } };
struct D { B * buf; int ioIndex; };
qint64 rd (D * d, qint64 len)
{
   if ((len = qMin (len, qint64 (d->buf->size ()) - d->ioIndex)) <= 0)
      return qint64 (0);
   return len;
}
int main ()
{
   unsigned int a [2]; unsigned short b [2]; unsigned char c [2];
   rfill<unsigned int> (a, 5, 2); rfill (b, (unsigned short) 6, 2); rfill<unsigned char> (c, 7, 2);
   printf ("%d %d %d\n", a[1], b[1], c[1]);
   int x [2]; short y [2] = { 5, 6 }; rconv (x, y, 2); printf ("%d %d\n", x[0], x[1]);
   printf ("%d\n", reg <int> ("int")); printf ("%d\n", reg <short> ("short"));
   B bb; D d; d.buf = & bb; d.ioIndex = 4; printf ("%d %d\n", (int) rd (& d, 100), (int) rd (& d, 3));
   return 0;
}
