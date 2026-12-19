// an inline function of a header read on demand calls a static inline function of the header
// (operator== of QSizeF calls qFuzzyCompare of qglobal.h)
static inline bool near_same (double a, double b) { return a - b < 0.001 && b - a < 0.001; }
struct Size2 { double w, h; };
inline bool operator== (const Size2 & a, const Size2 & b) { return near_same (a.w, b.w) && near_same (a.h, b.h); }
