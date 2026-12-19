// a struct of the source with an anonymous union whose members are structs (struct Operator
// { ...; union { LinearGradientValues linear; RadialGradientValues radial; }; }; of
// qdrawhelper.cpp): the union has its place in the object - the size of the struct was that of
// the members before it, a write to op.linear changed the variables after the local object
// (a segmentation fault in getOperator when a widget was painted)
#include <QString>
#include <stdio.h>
struct LinearValues { double dx; double dy; double l; double off; };
struct RadialValues { double dx; double dy; double a; };
typedef int (* Proc) (int);
struct Oper
{
    int mode;
    Proc fetch;
    Proc store;
    union {
        LinearValues linear;
        RadialValues radial;
    };
};
struct Small
{
    char tag;
    union { int i; double d; char text [12]; };
    short tail;
};
static int twice (int x) { return 2 * x; }
static void setLinear (LinearValues * v, double k) { v->dx = k; v->dy = k + 1; v->l = k + 2; v->off = k + 3; }
static Oper getOper (const int * data, int count)
{
    Oper op;
    op.mode = count;
    op.fetch = twice;
    setLinear (& op.linear, 0.5);
    op.store = twice;
    op.mode += * data;   // (data and count are after the local object)
    return op;
}
int main ()
{
    int value = 40;
    Oper op = getOper (& value, 2);
    Small s;
    s.tag = 'x'; s.tail = 7; s.d = 1.5;
    printf ("%d %d %d %.1f %.1f %.1f %d\n", (int) sizeof (Oper), (int) sizeof (Small), op.mode, op.linear.dx, op.radial.a, op.linear.off, op.fetch (op.store (3)));
    printf ("%c %d %.1f\n", s.tag, s.tail, s.d);
    return 0;
}
