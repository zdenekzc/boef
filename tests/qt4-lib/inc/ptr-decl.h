// a method of a class template of a header with several declarators of T * (T *j, *i, *b; of
// QVector <T>::realloc of Qt 4.4.3), the argument a pointer: every declarator is T *
template <class T> class PtrBox
{
public:
    T items [4];
    int count;
    PtrBox () : count (0) { }
    void add (T v) { items [count ++] = v; }
    T pick ()
    {
        T *j, *i, *b;
        b = items;
        i = items + count;
        j = i - 1;
        return * j != * b ? * b : * (i - 2);
    }
};
