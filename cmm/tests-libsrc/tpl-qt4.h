typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char uchar;
inline void helper (const uchar * src, uchar * dest, int size) { for (int i = 0; i < size; i++) dest [i] = src [size - 1 - i]; }
struct B { int v; };
struct C { int v; };
struct Str { const char * s; Str (const char * t) : s (t) { } };
template <typename T> struct Lst { T * a; int n; const T & operator [] (int i) const { return a [i]; } T & operator [] (int i) { return a [i]; } };
struct Lst2 : public Lst <Str> { };
Lst2 * make_list ();
class D
{
public:
   D & operator << (long c);
   D & operator << (int i);
   D & operator << (unsigned long c);
   D & operator << (unsigned int i);
   D & operator << (const void * p);
   D & operator << (const char * str);
   D & operator << (const Str & str);
};

template <typename T> inline void swp (const T src, uchar * dest) { helper (reinterpret_cast <const uchar *> (&src), dest, sizeof (T)); }
template <typename T> T swp (T source);
template <> inline u32 swp <u32> (u32 s) { return ((s & 0xff) << 24) | ((s & 0xff00) << 8) | ((s & 0xff0000) >> 8) | ((s >> 24) & 0xff); }
template <typename T> inline T toBig (T source) { return swp <T> (source); }
template <typename T> inline void toBig (T src, uchar * dest) { swp <T> (src, dest); }

struct A { static int alpha (int x) { return x + 1; } };
template <class T> static inline u16 eff (u16 a, const T *) { return T::alpha (a & 0xff); }
template <> inline u16 eff (u16 a, const B *) { return a >> 3; }
template <> inline u16 eff (u16 a, const C *) { return a >> 4; }
template <class T> static inline u16 ieff (u16 a, const T *) { return 100 - T::alpha (a); }
template <> inline u16 ieff (u16 a, const B * d) { return 0x2020 - eff (a, d); }
template <> inline u16 ieff (u16 a, const C * d) { return 0x1010 - eff (a, d); }

