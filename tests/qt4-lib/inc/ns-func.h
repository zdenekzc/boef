// functions of a namespace declared in a header and defined in the source (namespace QPdf of qpdf_p.h)
#include <QByteArray>
namespace NsPdf
{
    enum PathFlags { ClipPath, FillPath, StrokePath };
    struct Paper { int w, h; };
    QByteArray generate (int n, PathFlags flags);
    Paper paper (PathFlags flags);
    const char * name (int n);
}
