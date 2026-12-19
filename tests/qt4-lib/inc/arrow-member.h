// an inline method of a header calls a method through the operator -> of a QPointer (isRowSelected
// of QHeaderViewPrivate: selectionModel->isRowSelected (row, root))
#include <QPointer>
#include <QObject>
#include <QString>
class Holder
{
public:
    QPointer <QObject> object;
    inline int name_length () const { return object ? object->objectName ().length () : -1; }
};
