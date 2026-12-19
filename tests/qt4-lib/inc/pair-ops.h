// the operators of QPair of Qt 4.4.3 (qpair.h) in a header of its own: free operator templates,
// used by qMapLessThanKey <QPair <int, int> > and by the operator == of a vector of pairs
template <class T1, class T2>
struct MPair
{
    MPair () : first (T1 ()), second (T2 ()) { }
    MPair (const T1 & t1, const T2 & t2) : first (t1), second (t2) { }
    T1 first;
    T2 second;
};
template <class T1, class T2> inline bool operator== (const MPair <T1, T2> & p1, const MPair <T1, T2> & p2)
{ return p1.first == p2.first && p1.second == p2.second; }
template <class T1, class T2> inline bool operator!= (const MPair <T1, T2> & p1, const MPair <T1, T2> & p2)
{ return ! (p1 == p2); }
template <class T1, class T2> inline bool operator< (const MPair <T1, T2> & p1, const MPair <T1, T2> & p2)
{ return p1.first < p2.first || (! (p2.first < p1.first) && p1.second < p2.second); }
template <class Key> inline bool mLessThanKey (const Key & key1, const Key & key2) { return key1 < key2; }
template <typename T> class mPairLess { public: inline bool operator() (const T & t1, const T & t2) const { return (t1 < t2); } };
template <typename T> struct MVec
{
    T items [3];
    int n;
    MVec () : n (0) { }
    void append (const T & t) { items [n ++] = t; }
    bool operator== (const MVec <T> & v) const;
};
template <typename T> bool MVec <T>::operator== (const MVec <T> & v) const
{
    if (n != v.n) return false;
    for (int i = 0; i < n; i ++)
        if (! (items [i] == v.items [i])) return false;
    return true;
}
