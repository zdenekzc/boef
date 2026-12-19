// a static variable of a header with a value in braces, used by a static inline function of the
// header (qt_be_inf_bytes of qnumeric_p.h): its data are in the unit that uses it
static const union { unsigned char c [8]; double d; } two_bytes = { { 0, 0, 0, 0, 0, 0, 0, 0x40 } };
struct Pair2 { int a, b; };
static const Pair2 pair_value = { 3, 4 };
static inline double two_value () { return two_bytes.d; }
