// a class with inline methods declared in the body of a method (struct RowAdHocData of
// QGridLayoutEngine::ensureColumnAndRowData in qgridlayoutengine.cpp)
#include <QString>
#include <stdio.h>
class Engine
{
public:
    int run (int n);
};
int Engine::run (int n)
{
    struct RowData {
        int q_row;
        unsigned int q_buttons : 8;
        inline RowData () : q_row (-1), q_buttons (0) { }
        inline void init (int row) { q_row = row; q_buttons = 1; }
        inline bool only_buttons () const { return q_buttons != 0 && q_row >= 0; }
    };
    RowData last, next;
    last.init (n);
    return (last.only_buttons () ? 10 : 0) + (next.only_buttons () ? 1 : 0) + last.q_row;
}
int main ()
{
    Engine e;
    printf ("%d\n", e.run (5));
    return 0;
}
