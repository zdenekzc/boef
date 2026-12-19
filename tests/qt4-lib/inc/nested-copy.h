// a nested class of a header whose copy constructor the source defines (QTextFrame::iterator)
struct NFrame
{
    class iterator
    {
        int a;
        friend struct NFrame;
    public:
        iterator ();
        iterator (const iterator & o);
        iterator & operator= (const iterator & o);
        int value () const { return a; }
    };
    iterator begin () const;
};
