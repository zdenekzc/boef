// QCss::StyleSelector of qcssparser_p.h: a nested union of a class of a header, passed by value to
// its methods and to its virtual methods, which a class of the source overrides
#include <QString>
class USelector
{
public:
    virtual ~USelector ();
    union NodePtr {
        void * ptr;
        int id;
    };
    int rulesForNode (NodePtr node);
    virtual bool nodeNameEquals (NodePtr node, const QString & nodeName) const = 0;
    virtual bool isNullNode (NodePtr node) const = 0;
    virtual NodePtr parentNode (NodePtr node) const = 0;
private:
    bool selectorMatches (const QString & name, NodePtr node);
    bool basicMatches (const QString & name, NodePtr node);
};
