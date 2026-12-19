#include <ns-func.h>
#include <stdio.h>
QByteArray NsPdf::generate (int n, PathFlags flags)
{
    QByteArray result;
    switch (flags)
    {
        case ClipPath: result = "clip"; break;
        case FillPath: result = "fill"; break;
        default: result = name (n); break;
    }
    Paper p = paper (flags);
    result += QByteArray::number (p.w + p.h);
    return result;
}
NsPdf::Paper NsPdf::paper (PathFlags flags)
{
    Paper p = { int (flags), 10 };
    return p;
}
const char * NsPdf::name (int n) { return n > 0 ? "plus" : "zero"; }
int main ()
{
    printf ("%s %s %s\n", NsPdf::generate (0, NsPdf::ClipPath).constData (), NsPdf::generate (1, NsPdf::FillPath).constData (),
            NsPdf::generate (1, NsPdf::StrokePath).constData ());
    return 0;
}
