// a class of a library with a constructor and a destructor that count their calls (as QBrush
// counts the uses of its data)
class Counted
{
public:
    Counted ();
    Counted (const Counted & other);
    ~Counted ();
    Counted & operator= (const Counted & other);
    int value;
    static int made, gone, copied, assigned;
};
