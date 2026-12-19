// a class of a header with two operators == (QFileInfo, QGradient of Qt 4.4.3: the one that is
// not const calls the const one)
struct EInfo
{
    int a;
    mutable int const_calls;
    EInfo (int x) : a (x), const_calls (0) { }
    bool operator== (const EInfo & o);
    bool operator== (const EInfo & o) const;
    bool operator!= (const EInfo & o) const;
    EInfo & operator+= (int n);
};
