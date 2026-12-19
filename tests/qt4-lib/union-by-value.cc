// a nested union of a class of a header passed by value (QCss::StyleSelector::NodePtr of
// qcssparser_p.h): the methods of the class, compiled in one unit, and the virtual methods that a
// class of the source overrides in another one (QStyleSheetStyleSelector of qstylesheetstyle.cpp)
// pass it the same way - its 8 bytes in a register. (One side gave the value, the other one took
// it for the address of the union: a segmentation fault in qedit with a style sheet.)
#include <union-by-value.h>
#include <stdio.h>
struct UWidget { const char * name; UWidget * parent; };
USelector::~USelector () { }
int USelector::rulesForNode (NodePtr node)
{
    int n = 0;
    if (isNullNode (node)) return -1;
    if (selectorMatches (QString ("child"), node)) n += 1;
    if (selectorMatches (QString ("root"), node)) n += 10;
    NodePtr parent = parentNode (node);
    if (! isNullNode (parent) && basicMatches (QString ("root"), parent)) n += 100;
    return n;
}
bool USelector::selectorMatches (const QString & name, NodePtr node)
{
    return basicMatches (name, node);
}
bool USelector::basicMatches (const QString & name, NodePtr node)
{
    if (isNullNode (node)) return false;
    return nodeNameEquals (node, name);
}
#define WIDGET(x) (static_cast <const UWidget *> (x.ptr))
class WidgetSelector : public USelector
{
public:
    bool nodeNameEquals (NodePtr node, const QString & nodeName) const
    {
        if (isNullNode (node)) return false;
        return nodeName == QLatin1String (WIDGET (node)->name);
    }
    bool isNullNode (NodePtr node) const { return node.ptr == 0; }
    NodePtr parentNode (NodePtr node) const
    {
        NodePtr n;
        n.ptr = isNullNode (node) ? 0 : (void *) WIDGET (node)->parent;
        return n;
    }
};
int main ()
{
    UWidget root = { "root", 0 };
    UWidget child = { "child", & root };
    WidgetSelector sel;
    USelector::NodePtr n;
    n.ptr = (void *) & child;
    USelector::NodePtr r;
    r.ptr = (void *) & root;
    USelector::NodePtr none;
    none.ptr = 0;
    printf ("%d %d %d\n", sel.rulesForNode (n), sel.rulesForNode (r), sel.rulesForNode (none));
    return 0;
}
