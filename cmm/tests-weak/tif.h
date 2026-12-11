/* tif.h: funkcni sablony pro soubor instanci .ti (docs/plan.md bod 7.20, test-ti.sh) */
template <class T> T tsq (T x) { return x * x; }
namespace ns
{
   template <class T> T tmax (T a, T b) { return a > b ? a : b; }
}
template <class T> T pick (T a) { return a; }          // pretizeny vzor: s --mangle=simple v jednotce
template <class T> T pick (T a, T b) { return b; }
class Conv { public: int k; template <class U> U add (U x) { return x + k; } };   // sablony metod (bod 7.29)
template <class T> class Holder { public: T v; template <class U> U mul (U x) { return x * v; } };
class Pl { public: int k; template <class U> U plus (U x); };   // sablony metod mimo tridu: v jednotce
template <class U> U Pl::plus (U x) { return x + k; }
template <class T> class Hold { public: T v; template <class U> U plus (U x); };
template <class T> template <class U> U Hold <T>::plus (U x) { return x + v; }
