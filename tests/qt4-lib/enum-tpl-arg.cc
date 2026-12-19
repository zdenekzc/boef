// a class template of the source with the name of an item of an enum as an argument, operator ()
// of its instance (FixedColumnMatrix <QFormLayoutItem *, ColumnCount> of qformlayout.cpp)
#include <QVector>
#include <stdio.h>
template <class T, int NumColumns>
class Matrix
{
public:
    typedef QVector <T> Storage;
    Matrix () { }
    const T & operator () (int r, int c) const { return m_storage [r * NumColumns + c]; }
    T & operator () (int r, int c) { return m_storage [r * NumColumns + c]; }
    int rowCount () const { return m_storage.size () / NumColumns; }
    void addRow (const T & value);
private:
    Storage m_storage;
};
template <class T, int NumColumns>
void Matrix <T, NumColumns>::addRow (const T & value)
{
    for (int i = 0; i < NumColumns; ++ i) m_storage.append (value);
}
struct Item { int n; };
enum { ColumnCount = 2 };
class Priv
{
public:
    typedef Matrix <Item *, ColumnCount> ItemMatrix;
    ItemMatrix m_matrix;
    int sum ();
};
int Priv::sum ()
{
    int s = 0;
    int rr = m_matrix.rowCount ();
    for (int i = 0; i < rr; ++ i)
    {
        Item * label = m_matrix (i, 0);
        Item * field = m_matrix (i, 1);
        if (label) s += label->n;
        if (field) s += field->n;
    }
    return s;
}
int main ()
{
    Priv p;
    Item a; a.n = 3;
    p.m_matrix.addRow (& a);
    p.m_matrix.addRow (0);
    p.m_matrix (1, 1) = & a;
    printf ("%d %d\n", p.sum (), p.m_matrix.rowCount ());
    return 0;
}
