// shapes.h - "library" header for test-lib-headers.sh (read with cmm.bin -isystem):
// C++ that plain C-- does not accept, bodies that are never read, one declaration that
// cannot be read at all (it must be skipped, the rest of the header must stay)

#ifndef SHAPES_H
#define SHAPES_H

namespace lib
{

class Point
{
public:
    constexpr Point () noexcept : xp (0), yp (0) { }
    Point (int x, int y) : xp (x), yp (y) { }
    [[nodiscard]] int x () const { return xp; }
    int y () const { return this->no_such_member + undeclared (1, 2, 3); }   // body is skipped
    friend constexpr bool operator== (const Point & a, const Point & b) { return a.xp == b.xp; }
    operator bool () const { return xp != 0; }
private:
    int xp;
    int yp;
};

template <class T, int N>
class Block
{
public:
    Block () { }
    template <class X> Block (const Block <X, N> & other);
    T & at (int inx);
    int size () const { return N; }
    int broken (int a ] ;   // cannot be read: skipped with a warning
    int after () const;
private:
    T data [N];
};

template <class T> class Block <T, 0> { public: Block (); int empty () const; };
template <> class Block <bool, 1> { public: Block (); };

template <class T> using Row = Block <T, 4>;

class Shape
{
public:
    explicit Shape (Shape * parent = nullptr);
    virtual ~Shape ();
    virtual double area () const = 0;
    void move (const Point & p, long unsigned int steps = 1);
    Block <Block <int, 2>, 3> grid () const;
    void each (void (Shape::* method) (int), int (* func) (int));
    template <typename ... Args> void emit_all (const Args & ... args);
    class Private;
private:
    Private * d;
};

class Shape::Private
{
public:
    int ref;
};

class Circle : public Shape
{
public:
    Circle (double r, Shape * parent = nullptr);
    ~Circle () override;
    double area () const override;
    Row <double> row () const;
};

inline int twice (int v) { return 2 * v + undeclared_function (v); }   // body is skipped

}

#endif
