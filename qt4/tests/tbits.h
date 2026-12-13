enum Mode { M0, M1, M2, M3 };
struct B1
{
    char tag;
    unsigned int a : 3;
    unsigned int b : 5;
    int c : 6;
    bool d : 1;
    Mode e : 2;
    unsigned short f : 9;
    unsigned char g : 1;
    unsigned int h : 31;
    unsigned int i : 1;
    int tail;
    B1 ();
    int sum () const;
    void set (int x);
    void bump ();
};
