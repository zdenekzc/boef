// qSwap of Qt 4.4.3 (qglobal.h, qalgorithms.h) in a header of its own: the general template, the
// explicit specialization of Q_DECLARE_SHARED (QVariant) and the calls with iterators
// (qSwap (* begin, * (begin + 1)) of qMerge, qSwap (* begin ++, * end --) of qReverse)
template <typename T> inline void mSwap (T & value1, T & value2) { T t = value1; value1 = value2; value2 = t; }
class MVar
{
public:
    MVar (int v) { d.data.i = v; d.type = 2; d.is_shared = 0; d.is_null = 0; }
    struct Private
    {
        union Data { int i; double dd; void * ptr; } data;
        unsigned type : 30;
        unsigned is_shared : 1;
        unsigned is_null : 1;
    };
    typedef Private DataPtr;
    inline DataPtr & data_ptr () { return d; }
    int value () const { return d.data.i; }
protected:
    Private d;
};
#define M_DECLARE_SHARED(TYPE) \
template <typename T> inline void mSwap(T &, T &); \
template <> inline void mSwap<TYPE>(TYPE &value1, TYPE &value2) \
{ \
    const TYPE::DataPtr t = value1.data_ptr(); \
    value1.data_ptr() = value2.data_ptr(); \
    value2.data_ptr() = t; \
}
M_DECLARE_SHARED(MVar)
template <typename T> struct MHolder { T a, b; void flip () { mSwap (a, b); } MHolder (T x, T y) : a (x), b (y) { } };
struct MIdx { int n; MIdx (int v = 0) : n (v) { } MIdx (const MIdx & o) : n (o.n) { } MIdx & operator= (const MIdx & o) { n = o.n; return * this; } };
template <typename T> struct MList
{
    T items [4];
    class iterator
    {
    public:
        T * i;
        inline iterator (T * p) : i (p) { }
        inline T & operator* () const { return * i; }
        inline iterator & operator++ () { ++ i; return * this; }
        inline iterator operator++ (int) { T * n = i; ++ i; return n; }
        inline iterator & operator-- () { i --; return * this; }
        inline iterator operator-- (int) { T * n = i; i --; return n; }
        inline bool operator< (const iterator & o) const { return i < o.i; }
        inline iterator operator+ (int j) const { return iterator (i + j); }
        inline int operator- (iterator j) const { return i - j.i; }
    };
    iterator begin () { return items; }
    iterator end () { return items + 4; }
};
template <typename BiIterator> inline void mReverse (BiIterator begin, BiIterator end)
{
    -- end;
    while (begin < end)
        mSwap (* begin ++, * end --);
}
template <typename BiIterator, typename T, typename LessThan> inline void mMerge (BiIterator begin, BiIterator pivot, BiIterator end, T & t, LessThan lessThan)
{
    const int len1 = pivot - begin;
    const int len2 = end - pivot;
    if (len1 == 0 || len2 == 0) return;
    if (len1 + len2 == 2) {
        if (lessThan (* (begin + 1), * (begin)))
            mSwap (* begin, * (begin + 1));
        return;
    }
}
template <typename T> class mLess { public: inline bool operator() (const T & t1, const T & t2) const { return (t1.n < t2.n); } };
